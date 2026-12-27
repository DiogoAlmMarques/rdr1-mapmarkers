// MapMarkers for Red Dead Redemption (PC). Real map markers that go away once found, with a filter.
// The normal game and Undead Nightmare each have their own markers and their own found list. Needs RedHook.
#include "common.h"
#include <algorithm>
#include <fstream>
#include <set>

enum Kind { Treasure, Hideout, Stranger, Place, Outfit, Poster };       // in Undead Nightmare: treasure, graveyard, stranger, town
struct Marker {
    bool undead; Kind kind; const char* name; float x, z;
    Blip blip = -1; bool hud = false;    // hud: also on the minimap
    uint64_t inside = 0;                 // milliseconds spent there so far
    bool snapped = false, hold = false;  // hold: brought back by hand, so leave the area first before it can clear again
    int task = -1;                       // strangers: number in the game's own list of tasks, -1 if not found
    bool open = true, done = false;      // strangers and outfits: unlocked / finished, as the game itself sees it
    int region = -1;                     // places and hideouts: number in the game's own list of places
    bool seen = false; uint64_t told = 0;
 int vis = -1; std::string label; };
static Marker g_Markers[] = {
#include "markers.inc"
};
static const int kOff = 7;
static const char* kFilters[2][8] = {
    { "Everything", "Treasures only", "Gang hideouts only", "Stranger missions only", "Named places only", "Outfit pieces only", "Wanted posters only", "Markers off" },
    { "Everything", "Treasures only", "Graveyards only", "Stranger missions only", "Towns only", "", "Missing person posters only", "Markers off" } };

// Outfit pieces that have a fixed place. The numbers are the game's own: outfit, and the bit it sets once you have that piece.
// Pieces from bounties, gang attacks, hideouts and Stranger missions are not listed here.
struct Piece { const char* at; int outfit, bit; const char* text; };
static const Piece kPieces[] = {
    { "Thieves' Landing warehouse", 5, 1, "Bollard Twins: open the chest upstairs in the big warehouse" },
    { "Silent Stead chest", 6, 1, "Treasure Hunter: open the chest in the house" },
    { "Sidewinder Gulch chest", 7, 1, "Bandito: open the chest in the tent at the east end" },
    { "Sepulcro chest", 8, 1, "Reyes' Rebels: open the chest in southeast corner of the graveyard" },
    { "Aurora Basin cabin", 9, 1, "US Army: open the chest in the cabin" },
    { "Solomon's Folly cellar", 4, 1, "Walton's Gang: open the chest in the cellar" },
    { "Coot's Chapel chest", 2, 1, "Deadly Assassin: open the chest at the back of the church" },
    { "MacFarlane's Ranch", 5, 2, "Bollard Twins: do a nightwatch job" }, { "MacFarlane's Ranch", 5, 4, "Bollard Twins: win at horseshoes" },
    { "Rathskeller Fork", 6, 4, "Treasure Hunter: make a profit at blackjack" },
    { "Ridgewood Farm", 4, 2, "Walton's Gang: do a horsebreaking job" },
    { "Armadillo", 4, 4, "Walton's Gang: beat everyone at poker" }, { "Armadillo", 2, 8, "Deadly Assassin: win a duel" },
    { "Thieves' Landing tailor", 3, 1, "Elegant Suit: buy it from the tailor" }, { "Thieves' Landing tailor", 5, 32, "Bollard Twins: buy a piece from the tailor" },
    { "Thieves' Landing tailor", 6, 32, "Treasure Hunter: buy a piece from the tailor" }, { "Thieves' Landing tailor", 4, 32, "Walton's Gang: buy a piece from the tailor" },
    { "Chuparosa", 7, 2, "Bandito: do a nightwatch job" }, { "Chuparosa", 8, 4, "Reyes' Rebels: do a horsebreaking job" }, { "Chuparosa", 7, 32, "Bandito: buy a piece from the general store" },
    { "Casa Madrugada", 7, 4, "Bandito: beat everyone at liar's dice" },
    { "Torquemada", 8, 16, "Reyes' Rebels: win at five finger fillet" },
    { "Escalera", 8, 32, "Reyes' Rebels: general store, after the mission An Appointed Time" },
    { "Pacific Union Railroad Camp", 9, 2, "US Army: win at arm wrestling" },
    { "Blackwater", 9, 4, "US Army: beat everyone at poker" }, { "Blackwater", 9, 16, "US Army: do a nightwatch job" }, { "Blackwater", 9, 32, "US Army: buy it from the tailor, after the end of the story" },
};
static bool g_HaveStats = false;           // the game's own count of each treasure was found
static std::set<std::string> g_Found; static std::vector<std::string> g_Order;
static std::atomic<int> g_Mask{ 63 };      // one bit per kind of marker, 1 = shown
static bool g_ClearVisited = true; static int g_Filter = 0; static bool g_Undead = false; static float g_HudRange = 250; static int g_Shown = -1; static bool g_HideLocked = true; static int g_Group = 7;

static std::string Id(const Marker& m) { return std::string(m.undead ? "U" : "N") + std::to_string((int)m.kind) + ":" + m.name; }
static BlipIcon Icon(Kind k) { return k == Treasure ? BLIP_CHEST : k == Hideout ? BLIP_SKULL : k == Stranger ? BLIP_QUESTION_MARK : k == Outfit ? BLIP_SCRAP : k == Poster ? BLIP_MOST_WANTED : BLIP_WHITE; }
struct Look { float r, g, b, scale; const char* name; };
static Look Style(const Marker& m) {
    switch (m.kind) {
        case Treasure: return { 1.00f, 0.78f, 0.15f, 1.00f, "Treasure" };                                  // gold
        case Hideout:  return { 0.95f, 0.22f, 0.16f, 1.00f, m.undead ? "Graveyard" : "Gang hideout" };     // red
        case Stranger: return { 0.25f, 0.75f, 1.00f, 1.00f, "Stranger mission" };                                  // light blue
        case Outfit:   return { 0.40f, 0.90f, 0.35f, 1.00f, "Outfit piece" };                              // green
        case Poster:   return { 0.85f, 0.45f, 0.95f, 1.00f, m.undead ? "Missing person poster" : "Wanted poster" };                             // pink
        default:       return { 1.00f, 0.55f, 0.15f, 0.60f, m.undead ? "Town" : "Place to discover" };                 // small orange dot
    }
}
static bool Mine(const Marker& m) { return m.blip != -1 && HUD::IS_BLIP_VALID(m.blip) && HUD::GET_BLIP_ICON(m.blip) == Icon(m.kind); }   // never touch a game marker that reused the number
static bool Open(const Marker& m) { return m.undead == g_Undead && !g_Found.count(Id(m)); }
static bool Avail(const Marker& m) { return Open(m) && !m.done && (m.open || !g_HideLocked); }
static bool Wanted(const Marker& m) { return Avail(m) && (g_Mask >> (int)m.kind & 1); }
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
    if (m.kind == Treasure && g_HaveStats) return false;                          // the game itself counts these
    if (m.kind == Treasure) {
        if (!Using(me)) { m.inside = 0; return false; }
        std::string n = Low(ObjName(OBJECT::GET_OBJECT_FROM_GRINGO(ENTITY::GET_CURRENT_GRINGO(me))));
        bool chest = n.find("treasure_hunting_") != n.npos && n.find("book") == n.npos;
        if (!m.inside && d < 30) Log("using '%s' %.0f m from %s", n.c_str(), d, m.name);
        if (!chest && !(n.empty() && d < 6)) { m.inside = 0; return false; }       // something else, such as a plant
        m.inside += dt; return m.inside >= 1500;
    }
    if (m.kind == Stranger || m.kind == Outfit || m.kind == Poster) return false;                             // the game itself says when these are done
    if (!g_ClearVisited || m.kind == Hideout || m.region >= 0) return false;                   // the game itself says when these are done
    m.inside += dt; return m.inside >= 1500;                                                   // towns in Undead Nightmare: being there is enough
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
// Offsets come from the game's decompiled scripts and were checked in the running game: variables are 4 bytes apart,
// a list starts with its length (8 bytes), and each Stranger task takes 344 bytes with the start position at byte 184.
static const int kPlayerVar = 54076, kTasks = 99725, kStates = 116927, kMax = 77;
static uintptr_t g_Vars = 0; static bool g_HaveTasks = false;

template <class T> static bool Peek(uintptr_t at, T* out) {   // fails safely on a bad address
    SIZE_T got = 0; return at > 0xFFFF && ReadProcessMemory(GetCurrentProcess(), (const void*)at, out, sizeof(T), &got) && got == sizeof(T);
}
static uintptr_t TaskAt(int i) { return g_Vars + kTasks * 4ull + 8 + i * 344ull; }
static uintptr_t StateAt(int i) { return g_Vars + kStates * 4ull + 8 + i * 48ull; }
struct Spot3 { float x, y, z; };
static bool TaskSpot(int i, Spot3* p) {
    return Peek(TaskAt(i) + 184, p) && p->x > -5200 && p->x < 2100 && p->y > -60 && p->y < 400 && p->z > 800 && p->z < 5400;
}
static bool FindVars(Actor me) {   // the variables start where the player's own number is stored in the right place
    if (g_Vars) return true;
    uintptr_t base = GetGlobalPtr(); int v = 0;
    if (Peek(base + kPlayerVar * 4ull, &v) && v == (int)me) g_Vars = base;
    return g_Vars != 0;
}
static void FindTasks(Actor me) {
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (g_HaveTasks || now < next) return; next = now + 1000;
    static bool told = false;
    if (!FindVars(me)) { if (!told) { told = true; Log("game variables not found, so all strangers are shown"); } return; }
    int good = 0, bad = 0;
    for (int i = 0; i < kMax; i++) { Spot3 p; int st = 0; if (TaskSpot(i, &p)) good++; if (!Peek(StateAt(i), &st) || st < 0 || st > 7) bad++; }
    if (good >= 10 && !bad) {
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
        g_HaveTasks = found > 0; Log("task list found: %d places, %d strangers matched", good, found);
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
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (g_Fits || now < next || !FindVars(me)) return; next = now + 1000;
    static bool told = false;
    uintptr_t at = g_Vars + 42265 * 4ull + 8; char x[8] = {}, y[8] = {};
    if (Peek(at + 32, &x) && Peek(at + 5 * 72 + 32, &y) && !strncmp(x, "cowboy", 6) && !strncmp(y, "rustler", 7)) { g_Fits = at; Log("outfit list found"); }
    if (g_Fits) for (int i = 2; i < 10; i++) { int got = 0, st = 0; Peek(FitAt(i) + 4, &got); Peek(FitAt(i) + 8, &st); Log("  outfit %d: pieces %d, status %d", i, got, st); }
    else if (!told) { told = true; Log("outfit list not recognised, so all outfit markers stay until cleared by hand"); }
}
// The game's own list of places: a set of switches each (4096 = discovered, 2048 = the gang there is gone for now, 0x10000000 = town discovered in Undead Nightmare), and a three-letter name.
struct Region { const char *name, *code; };
static const Region kRegions[] = { { "Aurora Basin", "aur" }, { "The Old Bacchus Place", "bac" }, { "Barranca", "bar" }, { "Riley's Charge", "bat" }, { "Bearclaw Camp", "bcc" }, { "Benedict Pass", "bep" }, { "Brittlebush Trawl", "brb" }, { "Broken Tree", "brk" }, { "Butter Bridge", "but" }, { "Campo Mirada", "mir" }, { "Coot's Chapel", "coo" }, { "Critchley's Ranch", "cri" }, { "Cueva Seca", "cue" }, { "Del Lobo Rock", "dlr" }, { "Dixon Crossing", "dix" }, { "Greenhollow", "grn" }, { "Hamlin's Passing", "ham" }, { "The Hanging Rock", "han" }, { "Hendidura Grande", "hnd" }, { "Laguna Borrego", "lag" }, { "Lake Don Julio", "ldj" }, { "Montana Ford", "mtf" }, { "Mason's Bridge", "msb" }, { "Mercer Station", "mcr" }, { "Mescalero", "mes" }, { "Odd Fellow's Rest", "odd" }, { "Plata Grande", "plt" }, { "Pleasance House", "ple" }, { "Primera Quebrada", "pri" }, { "Puerto Cuchillo", "pch" }, { "Rancho Polvo", "rnp" }, { "Rio del Toro", "tro" }, { "Roca de Madera", "roc" }, { "The Scratching Post", "scr" }, { "Sepulcro", "sep" }, { "Sidewinder Gulch", "sid" }, { "Silent Stead", "sil" }, { "Solomon's Folly", "sol" }, { "Stillwater Creek", "stl" }, { "Tanner's Reach", "tnr" }, { "Tanner's Span", "tns" }, { "Two Crows", "tcr" }, { "Venter's Place", "ven" }, { "Warthington Ranch", "war" }, { "Wreck of the Serendipity", "ser" }, { "Nekoti Rock", "nek" }, { "Agave Viejo", "agv" }, { "Ojo del Diablo", "dia" }, { "Crooked Toes", "crk" }, { "Ramita de la Baya", "ram" }, { "Frontera Bridge", "frb" }, { "Beecher's Hope", "beh" }, { "Fort Mercer", "fom" }, { "Gaptooth Breach", "gap" }, { "Pike's Basin", "pik" }, { "Twin Rocks", "twr" }, { "Tumbleweed", "tum" }, { "Nosalida", "nos" }, { "Tesoro Azul", "tes" }, { "Armadillo", "arm" }, { "Blackwater", "blk" }, { "Casa Madrugada", "cas" }, { "Chuparosa", "chu" }, { "Cochinay", "coc" }, { "El Matadero", "emt" }, { "El Presidio", "fod" }, { "Escalera", "esc" }, { "Las Hermanas", "lsh" }, { "MacFarlane's Ranch", "hen" }, { "Manzanita Post", "mtp" }, { "Pacific Union Railroad Camp", "pur" }, { "Plainview", "pln" }, { "Rathskeller Fork", "rat" }, { "Ridgewood Farm", "rwf" }, { "Thieves' Landing", "thi" }, { "Torquemada", "tor" } };
static uintptr_t g_Regions = 0;
// Undead Nightmare: each graveyard has a number in the game's list of 275 jobs, and that job counts how often it was completed.
static int Grave(const char* name) {
    static const char* const k[] = { "Blackwater", "Coot's Chapel", "Sepulcro", "Tumbleweed", "Odd Fellow's Rest" }; int size = 0, no[5] = {};
    if (!Peek(g_Vars + 21684 * 4ull, &size) || size != 275 || !Peek(g_Vars + 46948 * 4ull, &no)) return -2;
    for (int i = 0; i < 5; i++) { if (no[i] < 1 || no[i] >= 275) return -2; for (int j = 0; j < i; j++) if (no[i] == no[j]) return -2; }
    for (int i = 0; i < 5; i++) if (!strncmp(name, k[i], strlen(k[i]))) return no[i];
    return -2;
}
static void FindRegions(Actor me) {
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (now < next || !FindVars(me)) return; next = now + 1000;
    if (g_Regions) { bool all = true; for (Marker& m : g_Markers) if (m.undead == g_Undead && (m.kind == Place || m.kind == Hideout) && m.region == -1) all = false; if (all) return; }
    static bool told = false; uintptr_t sw = g_Vars + 43791 * 4ull, list = g_Vars + 44085 * 4ull; int a = 0, b = 0; char x[4] = {};
    if (!Peek(sw, &a) || !Peek(list, &b) || a != 146 || b != 146 || !Peek(list + 8 + 5 * 72 + 32, &x) || strncmp(x, "cho", 3)) { if (!told) { told = true; Log("list of places not recognised"); } return; }
    g_Regions = sw + 8; int found = 0;
    for (Marker& m : g_Markers) {
        if (m.undead != g_Undead || (m.kind != Place && m.kind != Hideout)) continue;
        if (m.undead && m.kind == Hideout) { m.region = Grave(m.name); if (m.region >= 0) found++; else Log("no graveyard found for '%s'", m.name); continue; }
        m.region = -2; for (const Region& q : kRegions) if (!strcmp(q.name, m.name)) for (int i = 0; i < 146; i++) { char c[4] = {}; if (Peek(list + 8 + i * 72ull + 32, &c) && !strncmp(c, q.code, 4)) { m.region = i; found++; break; } }
        if (m.region < 0) Log("no place found for '%s'", m.name);
    }
    Log("list of places found: %d matched", found);
}
static void UpdateRegion(Marker& m) {
    int f = 0; if (!g_ClearVisited || m.region < 0) return;
    if (m.undead && m.kind == Hideout) { if (!Peek(g_Vars + 21684 * 4ull + 8 + m.region * 56ull + 12, &f) || f < 0 || f > 100000) return; }
    else { if (!Peek(g_Regions + m.region * 8ull, &f)) return; f &= m.kind == Hideout ? 2048 : m.undead ? 0x10000000 : 4096; }
    if (m.undead && m.told != 1 + (uint64_t)(f != 0)) { m.told = 1 + (uint64_t)(f != 0); Log("  %s: %s", m.name, f ? "done" : "to do"); }
    SetState(m, f != 0, m.open);
}
// Treasures: they are dug up in order, and number 357 of the game's 696 statistics is how many you have. The game itself uses it to take the finished ones away.
// The chest of one treasure holds the map to the next, so you have the map for one treasure at a time: the first one you have not dug up.
// The very first map comes from a chance meeting, and then it is in your satchel.
static bool HasMap() { __try { return Invoke<0xD91ED898, int>("ITEM_TREASURE_MAP", Me()) > 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static void UpdateTreasure(Marker& m) {
    if (!g_Vars) return;
    int n = atoi(m.name + 9), size = 0, dug = 0; float v = -1; uintptr_t at = g_Vars + 54086 * 4ull;
    if (m.undead) {                                                                                // Undead Nightmare counts them as levels of its fourth challenge: 0 to 4, and 10 once all five are done
        int rank = -1; at = g_Vars + 77932 * 4ull;
        if (n < 1 || n > 5 || !Peek(at, &size) || size != 4 || !Peek(at + 8 + 3 * 144 + 8, &rank) || rank < 0 || rank > 10) return;
        dug = (std::min)(rank, 5); v = rank >= n ? 1.0f : 0.0f;
    } else if (n < 1 || n > 9 || !Peek(at, &size) || size != 696 || !Peek(at + 8 + 357 * 8ull, &v) || !(v >= 0 && v < 100)) return;
    else { dug = (int)v; v = v >= n ? 1.0f : 0.0f; }
    bool map = n == dug + 1 && (dug > 0 || HasMap());
    if (!g_HaveStats) { g_HaveStats = true; Log("treasure count found"); }
    uint64_t now = v >= 1 ? 1 : map ? 2 : 3; if (m.told != now) { m.told = now; Log("  %s: %s", m.name, now == 1 ? "dug up" : now == 2 ? "you have the map" : "no map yet"); }
    SetState(m, v >= 1, map);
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
    static const char* const k[] = { "Sidewinder Gulch chest", "Sepulcro chest", "Chuparosa", "Casa Madrugada", "Torquemada", "Escalera", "Nosalida", "Tesoro Azul", "El Presidio" };
    for (const char* q : k) if (!strcmp(q, n)) return true; return false;
}
static bool InWestElizabeth(const char* n) {
    static const char* const k[] = { "Aurora Basin cabin", "Pacific Union Railroad Camp", "Blackwater", "Manzanita Post" };
    for (const char* q : k) if (!strcmp(q, n)) return true; return false;
}
// The eight notice boards. Close by, the marker shows only while a poster is really hanging there.
static void UpdatePoster(Marker& m, float d, bool live) {
    static uint64_t next = 0; uint64_t now = GetTickCount64();
    if (d > 45) { if (m.told && now - m.told > 600000) m.told = 0; m.open = !m.told; }                 // told: when the board was last seen empty
    else if (live && now >= next) {
        next = now + 2000; int found = 0;
        Iterator it = OBJECT::CREATE_OBJECT_ITERATOR(OBJECT::GET_AMBIENT_LAYOUT());
        OBJECT::ITERATE_EVERYWHERE(it); Invoke<0x9624A938, void>(it, "bhPoster");
        for (int o = OBJECT::START_OBJECT_ITERATOR(it), n = 0; n < 50 && OBJECT::IS_OBJECT_VALID(o); n++, o = OBJECT::OBJECT_ITERATOR_NEXT(it)) {
            Vector3 q = OBJECT::GET_OBJECT_POSITION(o); if (std::hypot(q.x - m.x, q.z - m.z) < 8) found++;
        }
        OBJECT::DESTROY_ITERATOR(it);
        if ((found > 0) != m.open) Log("poster board %s: %s", m.name, found ? "poster up" : "empty");
        m.open = found > 0; m.told = found ? 0 : now;
    }
    bool region = InMexico(m.name) ? RegionOpen(true) : InWestElizabeth(m.name) ? RegionOpen(false) : true;
    if (m.undead) for (const Marker& q : g_Markers) if (q.undead && q.kind == Stranger && !strcmp(q.name, "Missing Souls") && q.seen && !q.open && !q.done) region = false;
    if (!region) m.open = false;
}
static void UpdateOutfit(Marker& m, float d) {
    if (!g_Fits) return;
    int total = 0, missing = 0; std::string hint, first;
    for (const Piece& q : kPieces) {
        if (strcmp(q.at, m.name)) continue;
        int got = 0, st = 0; if (!Peek(FitAt(q.outfit) + 4, &got) || !Peek(FitAt(q.outfit) + 8, &st)) return;
        if (q.outfit == 2 && !(st & 2) && !(got & q.bit)) continue;                                // the game only counts this outfit once it has been discovered
        total++; if (got & q.bit) continue;
        missing++; if (missing <= 2) hint += (hint.empty() ? "" : ". ") + std::string(q.text);
        if (missing == 1) first = q.text;
    }
    if (missing) {
        std::string t = missing > 1 ? first + " (and " + std::to_string(missing - 1) + " more here)" : first;
        if (t.size() > 62) t = first; if (t.size() > 62) t = t.substr(0, 59) + "..."; if (t.size() < 48) t = "Outfit piece, " + t; m.label = t;
    }
    bool region = InMexico(m.name) ? RegionOpen(true) : InWestElizabeth(m.name) ? RegionOpen(false) : true;
    SetState(m, total && !missing, total && region);
    uint64_t now = GetTickCount64();
    if (missing && d < 50 && Playing(Me()) && !CORE::IS_GAME_PAUSED() && Wanted(m) && now - m.told > 900000) { m.told = now; HUD::PRINT_HELP_B(hint.c_str(), 7.0f, true, 1, 0, 0, 0, 0); }
}
// Only logged, to double-check the game mode.
static int GameFlags() { int v = -1; return g_Vars && Peek(g_Vars + 131807 * 4ull + 1304, &v) ? v : -1; }

// Marker names. The map only shows texts from the game's own text list, so each name is put in that list first.
static bool TrySetText(const char* key, const char* text) { __try { UI::UI_SET_STRING(key, text); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static const char* TryGetText(const char* key) { __try { return UI::UI_GET_STRING(key); } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
static bool SameText(const char* a, const char* b) { __try { return a && !strcmp(a, b); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool PutText(const char* key, const char* text) { return TrySetText(key, text) && SameText(TryGetText(key), text); }
struct Slot { const char* key; int room; };
static const Slot kSlots[] = {
#include "slots.inc"
};
static const int kSlotCount = (int)(sizeof kSlots / sizeof *kSlots);
static bool g_SlotUsed[kSlotCount]; static int g_SlotOf[1024], g_KindSlot[8]; static bool g_Legend = false;      // g_Legend: the legend of the map is open
static int TakeSlot(const std::string& text, int room) {                                          // the smallest free text with enough room; returns its number + 1
    for (int i = 0; i < kSlotCount; i++) {
        if (g_SlotUsed[i] || kSlots[i].room <= (std::max)(room, (int)text.size() + 1)) continue;
        g_SlotUsed[i] = true; if (PutText(kSlots[i].key, text.c_str())) return i + 1;
        static int bad = 0; if (bad++ < 5) Log("text %s cannot be used", kSlots[i].key);
    }
    static bool told = false; if (!told) { told = true; Log("no free text left for %s", text.c_str()); }
    return 0;
}
static bool SetName(Blip b, const char* key) { __try { HUD::SET_BLIP_NAME(b, key); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool Bounty(const char* n) {                                                               // places where the targets of wanted posters hide
    static const char* const k[] = { "The Hanging Rock", "Mercer Station", "Silent Stead", "Brittlebush Trawl", "Mescalero", "Plata Grande", "Sepulcro", "Barranca", "Ojo del Diablo", "Rancho Polvo",
        "Primera Quebrada", "Laguna Borrego", "Hendidura Grande", "Aurora Basin", "Bearclaw Camp", "Nekoti Rock", "Tanner's Reach" };
    for (const char* q : k) if (!strcmp(q, n)) return true; return false;
}
static std::string Label(const Marker& m) {                                                       // always what it is and what to do there
    std::string n = m.name;
    switch (m.kind) {
        case Treasure: return n + (!m.open ? ": you don't have its map yet" : m.undead ? ": dig here, you have the map" : atoi(m.name + 9) < 9 ? ": dig here, the next map is inside" : ": dig here, this is the last one");
        case Hideout:  return m.undead ? n + ": burn the coffins" : "Gang hideout, " + n + ": clear out the gang";
        case Stranger: return "Stranger, " + n + ": talk to them";
        case Outfit:   return m.label.empty() ? "Outfit piece: " + n : m.label;
        case Poster:   return m.undead ? "Missing person poster, " + n + ": take it and find them" : "Wanted poster, " + n + ": take it for a bounty";
        default:       return m.undead ? n + ": discover this town" : n + (Bounty(m.name) ? ": bounty targets hide here" : ": discover it for 100%");
    }
}
static const char* RowText(int i);
static void NameBlip(const Marker& m) {
    int i = (int)(&m - &g_Markers[0]); if (i >= 1024) return;
    std::string full = Label(m); int& s = g_SlotOf[i]; int& k = g_KindSlot[(int)m.kind];
    if (!k) k = TakeSlot(Style(m).name, 0);
    if (!s) s = TakeSlot(full, m.kind == Outfit ? 63 : 0);
    if (s && !SameText(TryGetText(kSlots[s - 1].key), full.c_str())) PutText(kSlots[s - 1].key, full.c_str());
    int use = g_Legend && k ? k : s ? s : k; if (use) SetName(m.blip, kSlots[use - 1].key);
}
static void KeepNames() {                                                                         // the game can change its texts, so look again now and then
    static uint64_t next = 0; uint64_t now = GetTickCount64(); if (now < next) return; next = now + 2000; int n = 0;
    for (const Marker& m : g_Markers) {
        if (!Mine(m)) continue;
        int s = g_SlotOf[&m - &g_Markers[0]], k = g_KindSlot[(int)m.kind];
        if (k && !SameText(TryGetText(kSlots[k - 1].key), Style(m).name)) PutText(kSlots[k - 1].key, Style(m).name);
        if (s && !SameText(TryGetText(kSlots[s - 1].key), Label(m).c_str())) { NameBlip(m); n++; }
    }
    if (n) Log("%d names updated", n);
}
// Filtering only hides icons, it does not remove them. That way it can also be done while the map is open.
static bool TryShow(Blip b, bool on, float r, float g, float bl) { __try { HUD::SET_BLIP_VISIBLE(b, on); HUD::SET_BLIP_COLOR(b, r, g, bl, on ? 1.0f : 0.0f); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool Paint(Marker& m) { bool on = Wanted(m); if (m.vis == (int)on) return true; Look k = Style(m); if (!TryShow(m.blip, on, k.r, k.g, k.b)) return false; m.vis = on; return true; }

static void OpenMenu(); static void KeepMenuTexts();
static void Tick() {
    static uint64_t last = 0; uint64_t now = GetTickCount64(), dt = last ? (std::min)(now - last, (uint64_t)1000) : 0; last = now;
    Actor me = Me(); if (!ENTITY::IS_ACTOR_VALID(me)) return;
    bool live = Playing(me) && !CORE::IS_GAME_PAUSED() && STREAM::STREAMING_IS_WORLD_LOADED();         // markers are drawn right away, but visits only count while really playing
    static bool known = false; bool u = Undead();
    if (!known || u != g_Undead) {
        for (Marker& m : g_Markers) { Drop(m); m.inside = 0; m.task = -1; m.open = true; m.done = false; m.seen = false; m.region = -1; }
        g_HaveStats = false; g_Undead = u; g_Shown = -1; known = true; g_HaveTasks = false; FindVars(me); Log("mode: %s (flags %d)", u ? "Undead Nightmare" : "normal", GameFlags());
    }
    Vector3 p = ACTOR::GET_POSITION(me); int shown = 0, failed = 0;
    if (live) Snap(p); FindTasks(me); if (!g_Undead) FindFits(me); FindRegions(me);
    g_JustDone.clear(); g_Undone = 0;
    for (Marker& m : g_Markers) {
        if (!Open(m)) { Drop(m); continue; }
        if (!live) m.seen = false;                                                        // still loading: take the state as it is, without a message
        float d = std::hypot(p.x - m.x, p.z - m.z);
        if (m.kind == Treasure) UpdateTreasure(m); else if (m.kind == Stranger) UpdateStranger(m); else if (m.kind == Outfit) UpdateOutfit(m, d); else if (m.kind == Poster) UpdatePoster(m, d, live);
        else { if (!m.undead && m.kind == Hideout && InMexico(m.name)) m.open = RegionOpen(true); if (m.kind == Hideout || m.kind == Place) UpdateRegion(m); }
        if (live && Reached(m, me, d, dt)) { Clear(m, "reached"); continue; }                     // counts even while the marker is filtered out
        if (!Avail(m)) { Drop(m); continue; }
        bool hud = d < (m.hud ? g_HudRange + 20 : g_HudRange);
        if (hud != m.hud) { Drop(m); m.hud = hud; }
        if (!Mine(m)) {
            Vector3 v = p; v.x = m.x; v.z = m.z;
            m.blip = Invoke<0xC6F43D0E, Blip>(&v, (int)Icon(m.kind), 0.0f, 2, g_Group);        // same arguments the game uses for Strangers, which stay visible when zoomed out
            if (!HUD::IS_BLIP_VALID(m.blip)) { m.blip = -1; failed++; continue; }
            Look k = Style(m); HUD::SET_BLIP_COLOR(m.blip, k.r, k.g, k.b, 1.0f); if (k.scale != 1) HUD::SET_BLIP_SCALE(m.blip, k.scale); NameBlip(m); m.vis = -1;
            HUD::SET_BLIP_PRIORITY(m.blip, 3);                                            /* 3 is what the game gives its mission icons; lower ones vanish when zoomed out */ if (!hud) HUD::SET_BLIP_PAUSEMAP_ONLY(m.blip, true);
        }
        Paint(m); if (m.vis == 1) shown++;
    }
    KeepNames(); OpenMenu(); KeepMenuTexts();
    if (g_JustDone.size() + g_Undone > 2) { for (Marker& m : g_Markers) m.seen = false; Log("another save was loaded"); }
    else for (Marker* m : g_JustDone) { Log("finished %s", m->name); Say(std::string("Marker cleared: ") + m->name); }
    if (shown != g_Shown) { g_Shown = shown; Log("showing %d markers, %d refused, at %.0f %.0f", shown, failed, p.x, p.z); }
}

static void SetMask(int m) { g_Mask = m & 63; CfgSet("Shown", m & 63); }
static void StepFilter() {
    g_Filter = (g_Filter + 1) % 8; if (g_Undead && g_Filter == 5) g_Filter = 6;
    SetMask(g_Filter == 0 ? 63 : g_Filter == kOff ? 0 : 1 << (g_Filter - 1));
}
static void NextFilter() { StepFilter(); Say(std::string("Map markers: ") + kFilters[g_Undead][g_Filter]); }

// A second page in the filter list of the game's own map. The list always has seven rows, so moving past either end swaps the
// names and switches of the rows for ours, and moving past the end again brings the game's back. The map itself reads the game's
// switches from a copy, so ours never touch the game's icons. All addresses are checked first; in another game version there is no second page.
static struct {
    bool ready = false, ours = false; volatile unsigned char *sw = nullptr, *copy = nullptr; volatile int *row = nullptr, *rows = nullptr;
    const char** names = nullptr; const char* theirs[7] = {}; const char* mine[7] = {}; int last = 0; char* legend = nullptr; volatile unsigned char* open = nullptr;
} g_Menu;
static const char* RowText(int i) {
    static const char* const t[2][7] = { { "Treasures", "Gang hideouts", "Stranger missions", "Named places", "Outfit pieces", "Wanted posters", "All map markers" },
                                         { "Treasures", "Graveyards", "Stranger missions", "Towns", "-", "Missing person posters", "All map markers" } };
    return t[g_Undead][i];
}
static bool Same(const void* p, const void* q, size_t n) { __try { return !memcmp(p, q, n); } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
static bool Patch(void* at, uint64_t v) { DWORD o; if (!VirtualProtect(at, 8, PAGE_EXECUTE_READWRITE, &o)) return false; *(volatile uint64_t*)at = v; VirtualProtect(at, 8, o, &o); FlushInstructionCache(GetCurrentProcess(), at, 8); return true; }
static void OpenMenu() {
    static bool tried = false; if (tried) return; tried = true;
    char* b = (char*)GetModuleHandleA(nullptr); auto& g = g_Menu; static const char* const key[7] = { "FILTER_MINI", "FILTER_JOBS", "FILTER_SHOPS", "FILTER_XPORT", "FILTER_LAW", "FILTER_PROP", "FILTER_STRANGER" };
    static const unsigned char look[] = { 0x42, 0x80, 0xBC, 0x08, 0xF7, 0xCB, 0x27, 0x02, 0x00, 0x0F, 0x84 }; int seven = 7;
    char *code = b + 0x68DBE6, *copy = nullptr;
    for (uint64_t at = 0x5A800000; !copy && at < 0x7FF00000; at += 0x10000) copy = (char*)VirtualAlloc(b + at, 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    bool c1 = Same(code, look, sizeof look), c2 = Same(b + 0x22E40E0, &seven, 4), c3 = copy != nullptr;
    if (!c1 || !c2 || !c3) { Log("filter list: other game version (%d %d %d), no extra page", c1, c2, c3); return; }
    for (int i = 0; i < 7; i++) {
        const char** n = (const char**)(b + 0x1C4C790) + i; if (!Same(n, n, 8) || !Same(*n, key[i], strlen(key[i]) + 1)) { Log("filter list: row %d differs, no extra page", i); return; }
        g.theirs[i] = *n;
    }
    for (int i = 0; i < 7; i++) { int t = TakeSlot(RowText(i), 20); if (!t) { Log("filter list: no text free"); return; } g.mine[i] = kSlots[t - 1].key; }
    g.legend = b + 0x2C456C8;
    g.sw = (unsigned char*)b + 0x227CBF8; g.copy = (unsigned char*)copy; g.row = (int*)(b + 0x22E40DC); g.rows = (int*)(b + 0x22E40E0); g.names = (const char**)(b + 0x1C4C790);
    DWORD o; if (!VirtualProtect(g.names, 56, PAGE_READWRITE, &o)) { Log("filter list: names are locked"); return; }
    for (int i = 0; i < 7; i++) g.copy[i] = g.sw[i];
    char* q = (char*)((uintptr_t)(code + 4) & ~(uintptr_t)7); uint64_t v = *(uint64_t*)q; int to = (int)(copy - b) - 1; memcpy((char*)&v + (code + 4 - q), &to, 4);      // these four bytes lie inside one aligned block of eight
    if (!Patch(q, v)) { Log("filter list: could not change the game"); return; }
    g.open = (unsigned char*)b + 0x2AC5160; *g.rows = 8; g.last = *g.row; g.ready = true; Log("filter list: extra page ready");
}
static void KeepMenuTexts() { if (g_Menu.ready) for (int i = 0; i < 7; i++) if (!SameText(TryGetText(g_Menu.mine[i]), RowText(i))) PutText(g_Menu.mine[i], RowText(i)); }
static void ShowSwitches() { auto& g = g_Menu; for (int i = 0; i < 6; i++) g.sw[i] = g_Mask >> i & 1; g.sw[6] = g_Mask != 0; }
static void PaintNow(const char* why) { int ok = 0, bad = 0; for (Marker& m : g_Markers) if (m.blip != -1) (Paint(m) ? ok : bad)++; Log("%s: shown %d, %d icons done, %d failed", why, g_Mask.load(), ok, bad); }
static bool LegendOpen(char* p) { __try { char* o = *(char**)p; return o && o[0xC5B8] == 1; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
// An arrow that shows there is another page: under the last row on the game's page, above the first row on ours. Made of thin bars, because it needs no picture file.
static void Arrow(bool down) {
    const float x = 0.831f, y = down ? 0.441f : 0.066f, w = 0.017f, h = 0.0165f; const int n = 12;
    for (int i = 0; i < n; i++) { float part = (i + 0.5f) / n; RH_DrawRect(x, y - h / 2 + h * part, w * (down ? 1 - part : part), h / n * 1.25f, 225, 222, 212, 255); }
}
static void MenuTick(bool held) {                                                                 // on the pad thread, every few milliseconds
    auto& g = g_Menu; if (!g.ready) return;
    bool leg = LegendOpen(g.legend); if (leg != g_Legend) {                                       // in the legend: one line per kind instead of one per marker
        g_Legend = leg; int n = 0; for (Marker& m : g_Markers) if (m.blip != -1) { int s = g_SlotOf[&m - &g_Markers[0]], k = g_KindSlot[(int)m.kind], use = leg && k ? k : s ? s : k; if (use && SetName(m.blip, kSlots[use - 1].key)) n++; }
        Log("legend %s, %d names switched", leg ? "open" : "closed", n);
    }
    int row = *g.row; g_PadFast = *g.open == 1; if (g_PadFast) Arrow(!g.ours);
    if (row == 7) {                                                                               // moved past an end: other page
        bool down = g.last != 0; g.ours = !g.ours;
        if (g.ours) { for (int i = 0; i < 7; i++) { g.copy[i] = g.sw[i]; g.names[i] = g.mine[i]; } ShowSwitches(); }
        else for (int i = 0; i < 7; i++) { g.sw[i] = g.copy[i]; g.names[i] = g.theirs[i]; }
        row = down ? 0 : 6; *g.row = row; Log("filter list: %s page", g.ours ? "our" : "the game's");
    }
    g.last = row;
    if (!g.ours) { for (int i = 0; i < 7; i++) if (g.copy[i] != g.sw[i]) g.copy[i] = g.sw[i]; return; }
    int m = 0; for (int i = 0; i < 6; i++) if (g.sw[i]) m |= 1 << i;
    bool all = g.sw[6] != 0;
    if (m != g_Mask) SetMask(m); else if (all != (g_Mask != 0)) SetMask(all ? 63 : 0); else return;
    ShowSwitches(); if (held) PaintNow("filter list");                                            // otherwise the script itself repaints within half a second
}
static void FilterOnMap() { StepFilter(); if (g_Menu.ours) ShowSwitches(); PaintNow("both sticks with the map open"); }   // on the pad thread while the map is open
static void Script() {
    g_Name = "MapMarkers"; g_Mask = Cfg("Shown", 63) & 63; g_ClearVisited = Cfg("ClearVisited", 1) != 0; g_HudRange = (float)Cfg("MinimapRange", 250); g_HideLocked = Cfg("HideLocked", 1) != 0; g_Group = Cfg("MapGroup", 0) & 7;
    int kF = Cfg("KeyFilter", VK_F9), kC = Cfg("KeyFound", VK_F10), kU = Cfg("KeyUndo", VK_F11), pad = Cfg("ControllerFilter", 1);
    std::ifstream f(File(".found.txt")); for (std::string s; std::getline(f, s);) if (s.size() > 3 && g_Found.insert(s).second) g_Order.push_back(s);
    Log("--- MapMarkers 0.9.13 started, %d already found", (int)g_Order.size());
    g_PadTick = MenuTick; g_WhileHeld = FilterOnMap; g_HeldKey = kF;
    for (uint64_t next = 0, beat = GetTickCount64();;) {
        uint64_t t0 = GetTickCount64(); if (t0 - beat > 1500) Log("scripts were held back for %.1f s (paused %d)", (t0 - beat) / 1000.0, CORE::IS_GAME_PAUSED()); beat = t0; g_Beat = t0;
        static bool paused = false; if (CORE::IS_GAME_PAUSED() != paused) { paused = !paused; Log(paused ? "map or menu opened" : "map or menu closed"); }
        if (Tap(kF) || (pad && BothSticks() == 1)) { NextFilter(); if (g_Menu.ours) ShowSwitches(); Log("filter %d, paused %d", g_Filter, CORE::IS_GAME_PAUSED()); Tick(); }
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
        if (GetTickCount64() >= next) { Tick(); next = GetTickCount64() + (g_Shown < 0 ? 100 : 500); }
        ScriptWait(0);
    }
}
