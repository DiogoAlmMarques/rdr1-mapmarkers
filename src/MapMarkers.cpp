// MapMarkers for Red Dead Redemption (PC). Real map markers that go away once found, with a filter.
// The normal game and Undead Nightmare each have their own markers and their own found list. Needs RedHook.
#include "common.h"
#include <algorithm>
#include <fstream>
#include <set>

enum Kind { Treasure, Hideout, Stranger, Place, Outfit };       // in Undead Nightmare: treasure, graveyard, stranger, town
struct Marker {
    bool undead; Kind kind; const char* name; float x, z;
    Blip blip = -1; bool hud = false;    // hud: also on the minimap
    uint64_t inside = 0;                 // milliseconds spent there so far
    bool snapped = false, hold = false;  // hold: brought back by hand, so leave the area first before it can clear again
    int task = -1;                       // strangers: number in the game's own list of tasks, -1 if not found
    bool open = true, done = false;      // strangers and outfits: unlocked / finished, as the game itself sees it
    bool seen = false; uint64_t told = 0;
};
static Marker g_Markers[] = {
#include "markers.inc"
};
static const int kOff = 6;
static const char* kFilters[2][7] = {
    { "Everything", "Treasures only", "Gang hideouts only", "Stranger missions only", "Named places only", "Outfit pieces only", "Markers off" },
    { "Everything", "Treasures only", "Graveyards only", "Stranger missions only", "Towns only", "", "Markers off" } };

// Outfit pieces that have a fixed place. The numbers are the game's own: outfit, and the bit it sets once you have that piece.
// Pieces from bounties, gang attacks, hideouts and Stranger missions are not listed here.
struct Piece { const char* at; int outfit, bit; const char* text; };
static const Piece kPieces[] = {
    { "Thieves' Landing warehouse", 5, 1, "Bollard Twins: chest upstairs in the big warehouse" },
    { "Silent Stead chest", 6, 1, "Treasure Hunter: chest in the house" },
    { "Sidewinder Gulch chest", 7, 1, "Bandito: chest in the tent at the east end" },
    { "Sepulcro chest", 8, 1, "Reyes' Rebels: chest in the southeast corner of the graveyard" },
    { "Aurora Basin cabin", 9, 1, "US Army: chest in the cabin" },
    { "Solomon's Folly cellar", 4, 1, "Walton's Gang: chest in the cellar" },
    { "Coot's Chapel chest", 2, 1, "Deadly Assassin: chest at the back of the church" },
    { "MacFarlane's Ranch", 5, 2, "Bollard Twins: do a nightwatch job" }, { "MacFarlane's Ranch", 5, 4, "Bollard Twins: win at horseshoes" },
    { "Rathskeller Fork", 6, 4, "Treasure Hunter: make a profit at blackjack" },
    { "Ridgewood Farm", 4, 2, "Walton's Gang: do a horsebreaking job" },
    { "Armadillo", 4, 4, "Walton's Gang: beat everyone at poker" }, { "Armadillo", 2, 8, "Deadly Assassin: win a duel" },
    { "Thieves' Landing tailor", 3, 1, "Elegant Suit: buy it from the tailor" }, { "Thieves' Landing tailor", 5, 32, "Bollard Twins: buy a piece from the tailor" },
    { "Thieves' Landing tailor", 6, 32, "Treasure Hunter: buy a piece from the tailor" }, { "Thieves' Landing tailor", 4, 32, "Walton's Gang: buy a piece from the tailor" },
    { "Chuparosa", 7, 2, "Bandito: do a nightwatch job" }, { "Chuparosa", 8, 4, "Reyes' Rebels: do a horsebreaking job" }, { "Chuparosa", 7, 32, "Bandito: buy a piece from the general store" },
    { "Casa Madrugada", 7, 4, "Bandito: beat everyone at liar's dice" },
    { "Torquemada", 8, 16, "Reyes' Rebels: win at five finger fillet" },
    { "Escalera", 8, 32, "Reyes' Rebels: buy a piece from the general store, after the mission An Appointed Time" },
    { "Pacific Union Railroad Camp", 9, 2, "US Army: win at arm wrestling" },
    { "Blackwater", 9, 4, "US Army: beat everyone at poker" }, { "Blackwater", 9, 16, "US Army: do a nightwatch job" }, { "Blackwater", 9, 32, "US Army: buy a piece from the tailor, after the end of the story" },
};
static std::set<std::string> g_Found; static std::vector<std::string> g_Order;
static int g_Filter = 0; static bool g_Undead = false; static float g_HudRange = 250; static int g_Shown = -1; static bool g_HideLocked = true;

static std::string Id(const Marker& m) { return std::string(m.undead ? "U" : "N") + std::to_string((int)m.kind) + ":" + m.name; }
static BlipIcon Icon(Kind k) { return k == Treasure ? BLIP_CHEST : k == Hideout ? BLIP_SKULL : k == Stranger ? BLIP_QUESTION_MARK : k == Outfit ? BLIP_SCRAP : BLIP_WHITE; }
static bool Mine(const Marker& m) { return m.blip != -1 && HUD::IS_BLIP_VALID(m.blip) && HUD::GET_BLIP_ICON(m.blip) == Icon(m.kind); }   // never touch a game marker that reused the number
static bool Open(const Marker& m) { return m.undead == g_Undead && !g_Found.count(Id(m)); }
static bool Wanted(const Marker& m) { return Open(m) && !m.done && (m.open || !g_HideLocked) && g_Filter != kOff && (g_Filter == 0 || g_Filter - 1 == (int)m.kind); }
static void Drop(Marker& m) { if (Mine(m)) HUD::REMOVE_BLIP(m.blip); m.blip = -1; }

static void Save() { std::ofstream f(File(".found.txt"), std::ios::trunc); for (auto& s : g_Order) f << s << "\n"; }
static void Clear(Marker& m, const char* why) {
    if (g_Found.insert(Id(m)).second) { g_Order.push_back(Id(m)); Save(); }
    Drop(m); m.inside = 0; Log("cleared %s (%s)", Id(m).c_str(), why); Say(std::string("Marker cleared: ") + m.name);
}

static float Radius(Kind k) { return k == Treasure ? 200.0f : k == Stranger ? 12.0f : 60.0f; }

// Has the player actually been there / done it? dt is play time since the last look; pauses, fades and cutscenes don't count.
static bool Reached(Marker& m, Actor me, float d, uint64_t dt) {
    if (d > Radius(m.kind)) { m.inside = 0; m.hold = false; return false; }
    if (m.hold) return false;
    if (m.kind == Treasure) {
        if (!Using(me)) { m.inside = 0; return false; }
        std::string n = Low(ObjName(OBJECT::GET_OBJECT_FROM_GRINGO(ENTITY::GET_CURRENT_GRINGO(me))));
        bool chest = n.find("treasure_hunting_") != n.npos && n.find("book") == n.npos;
        if (!m.inside && d < 30) Log("using '%s' %.0f m from %s", n.c_str(), d, m.name);
        if (!chest && !(n.empty() && d < 6)) { m.inside = 0; return false; }       // something else, such as a plant
        m.inside += dt; return m.inside >= 1500;
    }
    if (m.kind == Stranger || m.kind == Outfit) return false;                             // the game itself says when these are done
    m.inside += dt;
    return m.inside >= (m.kind == Place ? 1500u : 180000u);
}

// When the real treasure spot is loaded nearby, move its marker exactly onto it.
static void Snap(const Vector3& p) {
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (now < next) return; next = now + 4000;
    bool close = false; for (Marker& m : g_Markers) if (Open(m) && m.kind == Treasure && !m.snapped && std::hypot(p.x - m.x, p.z - m.z) < 300) close = true;
    if (!close) return;
    Iterator it = OBJECT::CREATE_OBJECT_ITERATOR(OBJECT::GET_AMBIENT_LAYOUT());
    OBJECT::ITERATE_EVERYWHERE(it);                                                      // the treasures belong to region layouts, not the ambient one
    OBJECT::ITERATE_ON_OBJECT_TYPE(it, OBJECT_TYPE_Gringo); Invoke<0x9624A938, void>(it, "treasure_hunting_");
    int o = OBJECT::START_OBJECT_ITERATOR(it);
    for (int n = 0; n < 200 && OBJECT::IS_OBJECT_VALID(o); n++, o = OBJECT::OBJECT_ITERATOR_NEXT(it)) {
        std::string name = Low(ObjName(o)); if (name.find("book") != name.npos) continue;
        Vector3 q = OBJECT::GET_OBJECT_POSITION(o);
        for (Marker& m : g_Markers) if (Open(m) && m.kind == Treasure && !m.snapped && std::hypot(q.x - m.x, q.z - m.z) < 120) {
            Log("treasure spot '%s' at %.1f %.1f, moving %s from %.1f %.1f", name.c_str(), q.x, q.z, m.name, m.x, m.z);
            Drop(m); m.x = q.x; m.z = q.z; m.snapped = true; break;
        }
    }
    OBJECT::DESTROY_ITERATOR(it);
}

// ---- The game's own list of Stranger tasks. Only read, never changed, and only used after its contents have been checked.
// Offsets come from the game's decompiled scripts: 80 tasks of 43 variables, with the start position at byte 184.
static const int kPlayerVar = 54076, kTasks = 99725, kStates = 116927, kMax = 77;
static uintptr_t g_Vars = 0, g_Head = 0; static bool g_HaveTasks = false;

template <class T> static bool Peek(uintptr_t at, T* out) {   // fails safely on a bad address
    SIZE_T got = 0; return at > 0xFFFF && ReadProcessMemory(GetCurrentProcess(), (const void*)at, out, sizeof(T), &got) && got == sizeof(T);
}
static uintptr_t TaskAt(int i) { return g_Vars + (kTasks + g_Head + i * 43) * 8ull; }
static uintptr_t StateAt(int i) { return g_Vars + (kStates + g_Head + i * 6) * 8ull; }
struct Spot3 { float x, y, z; };
static bool TaskSpot(int i, Spot3* p) {
    return Peek(TaskAt(i) + 184, p) && p->x > -5200 && p->x < 2100 && p->y > -60 && p->y < 400 && p->z > 800 && p->z < 5400;
}
static bool FindVars(Actor me) {   // the variables start where the player's own number is stored in the right place
    if (g_Vars) return true;
    uintptr_t base = GetGlobalPtr(), inner = 0; int v = 0;
    if (Peek(base + kPlayerVar * 8ull, &v) && v == (int)me) g_Vars = base;
    else if (Peek(base, &inner) && Peek(inner + kPlayerVar * 8ull, &v) && v == (int)me) g_Vars = inner;
    return g_Vars != 0;
}
static void FindTasks(Actor me) {
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (g_HaveTasks || now < next) return; next = now + 10000;
    static bool told = false;
    if (!FindVars(me)) { if (!told) { told = true; Log("game variables not found, so all strangers are shown"); } return; }
    for (uintptr_t h : { 1, 0, 2 }) {
        g_Head = h; int good = 0, bad = 0;
        for (int i = 0; i < kMax; i++) { Spot3 p; int st = 0; if (TaskSpot(i, &p)) good++; if (!Peek(StateAt(i), &st) || st < 0 || st > 7) bad++; }
        if (good < 10 || bad) continue;
        int found = 0;
        for (Marker& m : g_Markers) {
            if (m.undead != g_Undead || m.kind != Stranger) continue;
            m.task = -1; float best = 15;
            for (int i = 0; i < kMax; i++) {
                Spot3 p; int first = 0; if (!TaskSpot(i, &p)) continue; Peek(TaskAt(i) + 36, &first);
                float d = std::hypot(p.x - m.x, p.z - m.z) + (first == i ? 0.0f : 5.0f);      // the first part of a chain wins
                if (d < best) { best = d; m.task = i; }
            }
            if (m.task >= 0) found++; else Log("no task found for '%s'", m.name);
        }
        g_HaveTasks = found > 0; Log("task list found (header %d): %d places, %d strangers matched", (int)h, good, found);
        if (g_HaveTasks) return;
    }
    if (!told) { told = true; Log("task list not recognised, so all strangers are shown"); }
}
static std::vector<Marker*> g_JustDone; static int g_Undone = 0;
static void SetState(Marker& m, bool done, bool open) {
    if (!m.seen) { m.seen = true; m.done = done; m.open = open; return; }
    if (done && !m.done) g_JustDone.push_back(&m); else if (!done && m.done) g_Undone++;
    if (open && !m.open) { m.open = true; Log("unlocked %s", m.name); }                            // the game switches this off during missions, so it stays on once seen
    m.done = done;
}
static void UpdateStranger(Marker& m) {
    if (m.task < 0) return;
    int st = 0, flags = 0; if (!Peek(StateAt(m.task), &st) || !Peek(TaskAt(m.task) + 228, &flags) || st < 0 || st > 7) return;
    if (!m.seen) Log("  %s: task %d, state %d, flags %d", m.name, m.task, st, flags);
    SetState(m, st == 6, (flags & 64) || (st >= 2 && st != 6));                                    // 6 = finished, 64 = the game offers it now
}

// The game's own record of outfits: 9 variables each, with the pieces you have at byte 4 and a short name at byte 32.
static uintptr_t g_Fits = 0;
static uintptr_t FitAt(int i) { return g_Fits + i * 72ull; }
static void FindFits(Actor me) {
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (g_Fits || now < next || !FindVars(me)) return; next = now + 10000;
    static bool told = false;
    for (int h = 0; h < 3 && !g_Fits; h++) {
        uintptr_t at = g_Vars + (42265 + h) * 8ull; char x[8] = {}, y[8] = {};
        if (Peek(at + 32, &x) && Peek(at + 5 * 72 + 32, &y) && !strncmp(x, "cowboy", 6) && !strncmp(y, "rustler", 7)) { g_Fits = at; Log("outfit list found (header %d)", h); }
    }
    if (g_Fits) for (int i = 2; i < 10; i++) { int got = 0, st = 0; Peek(FitAt(i) + 4, &got); Peek(FitAt(i) + 8, &st); Log("  outfit %d: pieces %d, status %d", i, got, st); }
    else if (!told) { told = true; Log("outfit list not recognised, so all outfit markers stay until cleared by hand"); }
}
// Mexico and West Elizabeth count as open once the game offers, or you have finished, any of their Stranger missions.
static bool RegionOpen(bool mexico) {
    if (!g_HaveTasks) return true;
    static const char* const kSouth[] = { "Deadalus and Son", "Poppycock", "Eva in Peril", "Aztec Gold", "I Know You 2", "Love is the Opiate" };
    static const char* const kEast[] = { "American Lobbyist", "The Wronged Woman", "I Know You 3", "The Prohibitionist", "Remember My Family" };
    bool known = false;
    for (Marker& m : g_Markers) {
        if (m.undead || m.kind != Stranger || !m.seen) continue;
        for (const char* n : kSouth) if (mexico && !strcmp(n, m.name)) { known = true; if (m.open || m.done) return true; }
        for (const char* n : kEast) if (!mexico && !strcmp(n, m.name)) { known = true; if (m.open || m.done) return true; }
    }
    return !known;
}
static bool InMexico(const char* n) {
    static const char* const k[] = { "Sidewinder Gulch chest", "Sepulcro chest", "Chuparosa", "Casa Madrugada", "Torquemada", "Escalera", "Nosalida", "Tesoro Azul" };
    for (const char* q : k) if (!strcmp(q, n)) return true; return false;
}
static bool InWestElizabeth(const char* n) {
    static const char* const k[] = { "Aurora Basin cabin", "Pacific Union Railroad Camp", "Blackwater" };
    for (const char* q : k) if (!strcmp(q, n)) return true; return false;
}
static void UpdateOutfit(Marker& m, float d) {
    if (!g_Fits) return;
    int total = 0, missing = 0; std::string hint;
    for (const Piece& q : kPieces) {
        if (strcmp(q.at, m.name)) continue;
        int got = 0, st = 0; if (!Peek(FitAt(q.outfit) + 4, &got) || !Peek(FitAt(q.outfit) + 8, &st)) return;
        if (q.outfit == 2 && !(st & 2) && !(got & q.bit)) continue;                                // the game only counts this outfit once it has been discovered
        total++; if (got & q.bit) continue;
        missing++; if (missing <= 2) hint += (hint.empty() ? "" : ". ") + std::string(q.text);
    }
    bool region = InMexico(m.name) ? RegionOpen(true) : InWestElizabeth(m.name) ? RegionOpen(false) : true;
    SetState(m, total && !missing, total && region);
    uint64_t now = GetTickCount64();
    if (missing && d < 50 && Wanted(m) && now - m.told > 900000) { m.told = now; HUD::PRINT_HELP_B(hint.c_str(), 7.0f, true, 1, 0, 0, 0, 0); }
}
// Only logged, to double-check the game mode.
static int GameFlags() { int v = -1; return g_Vars && Peek(g_Vars + 131807 * 8ull + 1304, &v) ? v : -1; }

static void Tick() {
    static uint64_t last = 0; uint64_t now = GetTickCount64(), dt = last ? (std::min)(now - last, (uint64_t)1000) : 0; last = now;
    Actor me = Me(); if (!Playing(me) || CORE::IS_GAME_PAUSED() || !STREAM::STREAMING_IS_WORLD_LOADED()) return;
    static bool known = false; bool u = Undead();
    if (!known || u != g_Undead) {
        for (Marker& m : g_Markers) { Drop(m); m.inside = 0; m.task = -1; m.open = true; m.done = false; m.seen = false; }
        g_Undead = u; g_Shown = -1; known = true; g_HaveTasks = false; FindVars(me); Log("mode: %s (flags %d)", u ? "Undead Nightmare" : "normal", GameFlags());
    }
    Vector3 p = ACTOR::GET_POSITION(me); int shown = 0, failed = 0;
    Snap(p); FindTasks(me); if (!g_Undead) FindFits(me);
    g_JustDone.clear(); g_Undone = 0;
    for (Marker& m : g_Markers) {
        if (!Open(m)) { Drop(m); continue; }
        float d = std::hypot(p.x - m.x, p.z - m.z);
        if (m.kind == Stranger) UpdateStranger(m); else if (m.kind == Outfit) UpdateOutfit(m, d);
        else if (m.kind == Hideout && InMexico(m.name)) m.open = RegionOpen(true);
        if (Reached(m, me, d, dt)) { Clear(m, "reached"); continue; }                     // counts even while the marker is filtered out
        if (!Wanted(m)) { Drop(m); continue; }
        bool hud = d < (m.hud ? g_HudRange + 20 : g_HudRange);
        if (hud != m.hud) { Drop(m); m.hud = hud; }
        if (!Mine(m)) {
            Vector3 v = p; v.x = m.x; v.z = m.z;
            m.blip = Invoke<0xC6F43D0E, Blip>(&v, (int)Icon(m.kind), 0.0f, 2, 0);              // same arguments the game's own scripts use
            if (!HUD::IS_BLIP_VALID(m.blip)) { m.blip = -1; failed++; continue; }
            HUD::SET_BLIP_PRIORITY(m.blip, 1); if (!hud) HUD::SET_BLIP_PAUSEMAP_ONLY(m.blip, true);
        }
        shown++;
    }
    if (g_JustDone.size() + g_Undone > 2) { for (Marker& m : g_Markers) m.seen = false; Log("another save was loaded"); }
    else for (Marker* m : g_JustDone) { Log("finished %s", m->name); Say(std::string("Marker cleared: ") + m->name); }
    if (shown != g_Shown) { g_Shown = shown; Log("showing %d markers, %d refused, at %.0f %.0f", shown, failed, p.x, p.z); }
}

static void NextFilter() { g_Filter = (g_Filter + 1) % 7; if (g_Undead && g_Filter == 5) g_Filter = kOff; CfgSet("Filter", g_Filter); Say(std::string("Map markers: ") + kFilters[g_Undead][g_Filter]); }

static void Script() {
    g_Name = "MapMarkers"; g_Filter = (std::max)(0, Cfg("Filter", 0)) % 7; g_HudRange = (float)Cfg("MinimapRange", 250); g_HideLocked = Cfg("HideLocked", 1) != 0;
    int kF = Cfg("KeyFilter", VK_F9), kC = Cfg("KeyFound", VK_F10), kU = Cfg("KeyUndo", VK_F11), pad = Cfg("ControllerFilter", 1);
    std::ifstream f(File(".found.txt")); for (std::string s; std::getline(f, s);) if (s.size() > 3 && g_Found.insert(s).second) g_Order.push_back(s);
    Log("--- MapMarkers 0.9 started, %d already found", (int)g_Order.size()); ScriptWait(8000);
    for (uint64_t next = 0;;) {
        if ((Tap(kF) || (pad && BothSticks() == 1)) && Playing(Me())) { NextFilter(); next = 0; }
        if (Tap(kC) && Playing(Me())) {
            Vector3 p = ACTOR::GET_POSITION(Me()); Marker* b = nullptr; float bd = 150;
            for (Marker& m : g_Markers) if (Wanted(m)) { float d = std::hypot(p.x - m.x, p.z - m.z); if (d < bd) { bd = d; b = &m; } }
            if (b) Clear(*b, "by hand"); else Say("No marker close enough to clear");
        }
        if (Tap(kU) && Playing(Me())) {
            int i = (int)g_Order.size() - 1; while (i >= 0 && g_Order[i][0] != (g_Undead ? 'U' : 'N')) i--;
            if (i < 0) Say("Nothing to bring back");
            else {
                std::string s = g_Order[i]; g_Order.erase(g_Order.begin() + i); g_Found.erase(s); Save(); Say("Marker back: " + s.substr(3)); next = 0;
                for (Marker& m : g_Markers) if (Id(m) == s) m.hold = true;
            }
        }
        if (GetTickCount64() >= next) { Tick(); next = GetTickCount64() + 500; }
        ScriptWait(0);
    }
}
