// HorseLoot for Red Dead Redemption (PC), normal game and Undead Nightmare. Hands-free looting and picking from horseback.
// 1) riding past: the game is asked to use the body or plant without leaving the saddle. If it always refuses, this stops trying.
// 2) horse standing still next to it, no weapon drawn, no fight: hop off, use it, hop back on.
// The game itself hands out the loot. Everything it tries goes to HorseLoot.log. Needs RedHook.
#include "common.h"
#include <algorithm>
#include <map>

static bool g_On = true, g_Hop = true; static float g_Range = 4.5f;
static int g_SaddleOk = 0, g_SaddleFail = 0, g_Probe = 0, g_HopFail = 0;
static Actor g_Horse = 0; static uint64_t g_MountUntil = 0; static Vector3 g_MountFrom;      // a horse still to get back on
struct Try { uint64_t at = 0, next = 0; int saddle = 0; bool plant = false, hopped = false, done = false, allowed = false; };
static std::map<int, Try> g_Tried;
struct Target { int obj = 0, gringo = 0; bool plant = false; float d = 999; Vector3 pos; std::string name; };

static float Dist(const Vector3& a, const Vector3& b) { return std::hypot(a.x - b.x, a.z - b.z); }
static bool Fresh(int obj, uint64_t now) {
    auto i = g_Tried.find(obj); if (i == g_Tried.end()) return true;
    if (now - i->second.at > (i->second.plant ? 3000000u : 600000u)) { g_Tried.erase(i); return true; }   // plants grow back after a day in the game, numbers get reused
    return !i->second.done && now >= i->second.next;
}
// Called directly because the SDK declares these text arguments as int, which would cut the pointer in half.
static int Child(int obj, const char* name) { return Invoke<0x070F9693, int>(obj, name); }                                     // FIND_OBJECT_IN_OBJECT
static bool CanUse(int gringo, const char* how, Actor a) { return (Invoke<0xFA37C0FA, int>(gringo, how, a) & 0xFF) != 0; }     // GRINGO_ACTOR_CAN_USE

// Plants use "UseCase", as in the game's scripts. Bodies are asked for both names.
static const char* How(const Target& t, Actor me, bool& can) {
    if (t.plant) { can = CanUse(t.gringo, "UseCase", me); return "UseCase"; }
    if (CanUse(t.gringo, "UseCase1", me)) { can = true; return "UseCase1"; }
    can = CanUse(t.gringo, "UseCase", me); return can ? "UseCase" : "UseCase1";
}

static void Body(int obj, const Vector3& p, uint64_t now, Target& best) {
    if (!OBJECT::IS_OBJECT_VALID(obj)) return;
    Vector3 q = OBJECT::GET_OBJECT_POSITION(obj); float d = Dist(p, q);
    if (d > g_Range || d >= best.d || std::fabs(p.y - q.y) > 5 || !Fresh(obj, now)) return;
    int loot = Child(obj, "loot"); if (!OBJECT::IS_OBJECT_VALID(loot)) return;                  // nothing to take, or already taken
    int g = OBJECT::GET_GRINGO_FROM_OBJECT(loot); if (!CORE::IS_GRINGO_VALID(g)) return;
    best = Target(); best.obj = obj; best.gringo = g; best.d = d; best.pos = q; best.name = ObjName(obj);
}

static bool Find(Actor me, Actor horse, const Vector3& p, Target& best) {
    uint64_t now = GetTickCount64();
    Iterator it = OBJECT::CREATE_OBJECT_ITERATOR(OBJECT::GET_AMBIENT_LAYOUT());
    OBJECT::ITERATE_EVERYWHERE(it);                                                             // plants belong to region layouts
    OBJECT::ITERATE_ON_OBJECT_TYPE(it, OBJECT_TYPE_Gringo); Invoke<0x9624A938, void>(it, "player_herb");
    int o = OBJECT::START_OBJECT_ITERATOR(it), plants = 0;
    for (; plants < 4000 && OBJECT::IS_OBJECT_VALID(o); plants++, o = OBJECT::OBJECT_ITERATOR_NEXT(it)) {
        Vector3 q = OBJECT::GET_OBJECT_POSITION(o); float d = Dist(p, q);
        if (d > g_Range || d >= best.d || std::fabs(p.y - q.y) > 5 || !Fresh(o, now)) continue;
        int g = OBJECT::GET_GRINGO_FROM_OBJECT(o); if (!CORE::IS_GRINGO_VALID(g)) continue;
        best = Target(); best.obj = o; best.gringo = g; best.plant = true; best.d = d; best.pos = q; best.name = ObjName(o);
    }
    OBJECT::DESTROY_ITERATOR(it);

    int gc = OBJECT::GET_GC_LAYOUT(), corpses = 0;                                              // bodies the game has turned into corpse objects
    it = OBJECT::CREATE_OBJECT_ITERATOR(gc); OBJECT::ITERATE_IN_LAYOUT(it, gc);
    o = OBJECT::START_OBJECT_ITERATOR(it);
    for (int n = 0; n < 4000 && OBJECT::IS_OBJECT_VALID(o); n++, o = OBJECT::OBJECT_ITERATOR_NEXT(it))
        if ((int)OBJECT::GET_OBJECT_TYPE(o) == 29) { corpses++; Body(o, p, now, best); }
    OBJECT::DESTROY_ITERATOR(it);

    static Actor list[65536]; int n = REDHOOK::WORLD_GET_ALL_ACTORS(list); if (n > 65536) n = 65536;
    int dead = 0;
    for (int i = 0; i < n; i++) {                                                               // bodies that are still actors: people and undead
        Actor a = list[i];
        if (a == me || a == horse || !ENTITY::IS_ACTOR_VALID(a) || !HEALTH::IS_ACTOR_DEAD(a) || ENTITY::IS_ACTOR_ANIMAL(a)) continue;
        dead++; Body(OBJECT::GET_OBJECT_FROM_ACTOR(a), p, now, best);
    }
    static uint64_t told = 0; if (now - told > 30000) { told = now; Log("around: %d plants, %d corpse objects, %d dead actors", plants, corpses, dead); }
    return best.d < 900;
}

// Waits until the player is using exactly this target, then until that ends. Stops early on death or a fade.
static bool WaitUse(Actor me, int gringo, int startMs) {
    uint64_t t0 = GetTickCount64();
    while (ENTITY::GET_CURRENT_GRINGO(me) != gringo) { if (!Playing(me) || GetTickCount64() - t0 > (uint64_t)startMs) return false; ScriptWait(20); }
    t0 = GetTickCount64();
    while (Playing(me) && ENTITY::GET_CURRENT_GRINGO(me) == gringo && GetTickCount64() - t0 < 12000) ScriptWait(20);
    return true;
}
static bool Use(Actor me, const Target& t, const char* how, int startMs) {
    TASKS::TASK_USE_GRINGO(me, t.gringo, how, 1, 1);
    if (WaitUse(me, t.gringo, startMs)) return true;
    if (Playing(me)) TASKS::TASK_CLEAR(me);                                                     // don't leave a refused order behind
    return false;
}

static bool InVehicle(Actor a) { return Invoke<0xDE19A1F9, bool>(a) || Invoke<0xDC99C124, bool>(a) || Invoke<0x12325AE7, bool>(a); }   // riding, driving or inside one
static bool Wet(Actor a) { return Invoke<0x7D65D9C7, bool>(a); }
static bool Calm(Actor me) {   // never in the middle of a scene or in a vehicle
    return Playing(me) && !CORE::IS_GAME_PAUSED() && !Invoke<0xA61FA36B, bool>() && !InVehicle(me) && (Invoke<0x9613C2D0, int>(0) & 0xFF);
}
static bool Fighting() { return (Invoke<0x6576AD43, int>(0) & 0xFF) != 0; }

static void Remount(Actor me) {   // keeps trying for a few seconds; gives up if you walk away, a fight starts or the horse is gone
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (!g_MountUntil) return;
    if (RIDING::IS_ACTOR_MOUNTED(me)) { g_MountUntil = 0; return; }
    if (now > g_MountUntil || !Calm(me) || Fighting() || !ENTITY::IS_ACTOR_VALID(g_Horse) || HEALTH::IS_ACTOR_DEAD(g_Horse) ||
        Dist(ACTOR::GET_POSITION(me), g_MountFrom) > 4 || Dist(ACTOR::GET_POSITION(me), ACTOR::GET_POSITION(g_Horse)) > 15) { g_MountUntil = 0; Log("  not getting back on the horse"); return; }
    if (now < next || Using(me)) return; next = now + 500;
    RIDING::ACTOR_MOUNT_ACTOR(me, g_Horse);
}
static void WantHorse(Actor me, Actor horse) { g_Horse = horse; g_MountFrom = ACTOR::GET_POSITION(me); g_MountUntil = GetTickCount64() + 6000; }

static bool Gone(Actor me) { return !Playing(me) || me != Me(); }   // died, or another save was loaded while waiting

static void Hop(Actor me, Actor horse, const Target& t, Try& tr) {
    tr.hopped = true; tr.done = true;
    ACTOR::ACTOR_DISMOUNT_NOW(me);
    for (int i = 0; i < 40 && RIDING::IS_ACTOR_MOUNTED(me); i++) ScriptWait(25);
    if (Gone(me)) return;
    if (RIDING::IS_ACTOR_MOUNTED(me)) { Log("  hop: could not get off"); g_HopFail++; return; }
    ScriptWait(150); if (Gone(me)) return;
    bool can = false, moved = false, ok = false; const char* how = How(t, me, can);
    if (!can && CORE::IS_GRINGO_VALID(t.gringo)) {                                              // just out of reach: step next to it
        Vector3 s = ACTOR::GET_POSITION(me); float dx = s.x - t.pos.x, dz = s.z - t.pos.z, l = std::hypot(dx, dz);
        if (l > 1.0f && l < 4.0f) { s.x = t.pos.x + dx / l * .8f; s.z = t.pos.z + dz / l * .8f; s.y = (std::max)(s.y, t.pos.y); ACTOR::TELEPORT_ACTOR(me, &s, true, true, true); moved = true; ScriptWait(250); if (Gone(me)) return; how = How(t, me, can); }
    }
    if (can) { ok = Use(me, t, how, 1000); if (Gone(me)) return; g_HopFail = ok ? 0 : g_HopFail + 1; }   // refused: most likely picked already
    Log("  hop: allowed %d with %s, stepped closer %d, used %d", can, how, moved, ok);
    WantHorse(me, horse);
}

static void Tick() {
    static Vector3 last; static uint64_t lastAt = 0, still = 0;
    Actor me = Me(); if (!Calm(me)) {
        static uint64_t told = 0; uint64_t now = GetTickCount64();                              // say why it is waiting, for bug reports
        if (Playing(me) && RIDING::IS_ACTOR_MOUNTED(me) && now - told > 60000) { told = now; Log("waiting: paused %d, scene %d, vehicle %d, controllable %d", CORE::IS_GAME_PAUSED(), Invoke<0xA61FA36B, bool>(), InVehicle(me), Invoke<0x9613C2D0, int>(0)); }
        still = 0; lastAt = 0; return;
    }
    if (!RIDING::IS_ACTOR_MOUNTED(me)) { still = 0; lastAt = 0; Remount(me); return; }
    if (g_MountUntil) { g_MountUntil = 0; Log("  back on the horse"); }
    Actor horse = RIDING::GET_MOUNT(me); Vector3 p = ACTOR::GET_POSITION(me); uint64_t now = GetTickCount64();
    float speed = lastAt && now > lastAt ? Dist(p, last) * 1000.0f / (now - lastAt) : 99.0f; last = p; lastAt = now;
    if (speed > 1.0f) still = 0; else if (!still) still = now;
    bool saddle = g_SaddleOk > 0 || g_SaddleFail < 6, hop = g_Hop && still && now - still > 700;
    if ((!saddle && !hop) || Using(me)) return;
    Target t; if (!Find(me, horse, p, t)) return;
    if (g_Tried.size() > 2000) g_Tried.clear();
    bool first = !g_Tried.count(t.obj), can = false; Try& tr = g_Tried[t.obj]; tr.at = now; tr.plant = t.plant;
    const char* how = How(t, me, can); bool drawn = INVENTORY::IS_WEAPON_DRAWN(me) != 0;
    if (first) Log("%s '%s' %.1f m, speed %.1f, allowed from the saddle %d (%s), gait %d, weapon out %d", t.plant ? "plant" : "body", t.name.c_str(), t.d, speed, can, how, (int)ENTITY::GET_ACTOR_GAIT_TYPE(me), drawn);
    if (can && !tr.allowed) { tr.allowed = true; Log("  allowed at %.1f m", t.d); }
    bool probe = !can && t.d < 2 && g_Probe < 3;                                                // three tries to see whether the game allows more than it says
    if (saddle && tr.saddle < 2 && (can || probe) && !drawn && !Fighting()) {                    // the game puts the weapon away for this, so never in a fight
        tr.saddle++; tr.next = now + 700; if (probe) g_Probe++;
        bool ok = Use(me, t, how, 350); if (Gone(me)) return; bool on = RIDING::IS_ACTOR_MOUNTED(me);
        Log("  from the saddle: used %d, still riding %d", ok, on);
        if (ok) { g_SaddleOk++; tr.done = true; }
        else if (can && ++g_SaddleFail == 6 && !g_SaddleOk) Log("the game refuses from the saddle, only hopping off from now on");
        if (!on) WantHorse(me, horse);
        if (ok || !on) return;
    }
    if (tr.saddle >= 2 && !hop) tr.next = now + 700;                                            // let something else nearby have a turn
    if (hop && !drawn && !tr.hopped && !Fighting() && Calm(me) && t.d < 3 && std::fabs(p.y - t.pos.y) < 2 && !Wet(me) && !Wet(horse)) Hop(me, horse, t, tr);
}

static void Script() {
    g_Name = "HorseLoot"; g_On = Cfg("Enabled", 1) != 0; g_Hop = Cfg("HopOffWhenStopped", 1) != 0; g_Range = Cfg("RangeCentimetres", 450) / 100.0f;
    int key = Cfg("KeyToggle", VK_F7), pad = Cfg("ControllerToggle", 1);
    Log("--- HorseLoot 0.9 started, enabled %d", g_On); ScriptWait(8000);
    LARGE_INTEGER f; QueryPerformanceFrequency(&f); double worst = 0;
    for (uint64_t next = 0;;) {
        if ((Tap(key) || (pad && BothSticks() == 2)) && Playing(Me())) { g_On = !g_On; CfgSet("Enabled", g_On); Say(g_On ? "Horse looting on" : "Horse looting off"); }
        if (g_On && GetTickCount64() >= next) {
            size_t tried = g_Tried.size(); LARGE_INTEGER a, b; QueryPerformanceCounter(&a); Tick(); QueryPerformanceCounter(&b);
            double ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart; bool plain = tried == g_Tried.size() && ms < 100;
            if (plain && ms > worst + 1) { worst = ms; Log("slowest look around: %.1f ms", ms); }
            next = GetTickCount64() + (uint64_t)(plain ? (std::max)(250.0, ms * 60) : 250.0);      // look less often if looking is slow
        }
        ScriptWait(0);
    }
}
