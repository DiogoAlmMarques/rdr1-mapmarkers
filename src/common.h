// Shared helpers for MapMarkers and HorseLoot.
#pragma once
#include <pch.h>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

static std::string g_Dir;
static const char* g_Name = "";
static std::string File(const char* ext) { return g_Dir + g_Name + ext; }
static int Cfg(const char* k, int d) { return (int)GetPrivateProfileIntA("Settings", k, d, File(".ini").c_str()); }
static void CfgSet(const char* k, int v) { WritePrivateProfileStringA("Settings", k, std::to_string(v).c_str(), File(".ini").c_str()); }
static void Log(const char* f, ...) {
    FILE* o = nullptr; if (fopen_s(&o, File(".log").c_str(), "a") || !o) return;
    SYSTEMTIME t; GetLocalTime(&t); fprintf(o, "%02d:%02d:%02d ", t.wHour, t.wMinute, t.wSecond);
    va_list a; va_start(a, f); vfprintf(o, f, a); va_end(a); fputc('\n', o); fclose(o);
}
static void Say(const std::string& s) { HUD::PRINT_HELP_B(s.c_str(), 4.0f, true, 1, 0, 0, 0, 0); }
static bool Focused() { DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid); return pid == GetCurrentProcessId(); }
static bool Tap(int vk) {
    static bool was[256] = {}; bool dn = Focused() && (GetAsyncKeyState(vk) & 0x8000);
    bool hit = dn && !was[vk & 255]; was[vk & 255] = dn; return hit;
}
static bool Undead() { return HUD::IS_DLC_ZOMBIEPACK_ACTIVE(); }
static Actor Me() { return ACTOR::GET_PLAYER_ACTOR(-1); }
static bool Playing(Actor me) { return ENTITY::IS_ACTOR_VALID(me) && !HEALTH::IS_ACTOR_DEAD(me) && !HUD::HUD_IS_FADED(); }
static bool Using(Actor me) { return CORE::IS_GRINGO_VALID(ENTITY::GET_CURRENT_GRINGO(me)); }
static std::string ObjName(int o) { const char* s = OBJECT::IS_OBJECT_VALID(o) ? OBJECT::GET_OBJECT_NAME(o) : nullptr; return s ? s : ""; }
static std::string Low(std::string s) { for (char& c : s) c = (char)tolower((unsigned char)c); return s; }

// Controller (any XInput pad, Steam Input included). Returns 1 for a short press of both sticks, 2 when they are held for 1.2 s.
struct PadState { DWORD packet; WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; };
// A small thread of its own watches the controller, so a press also counts while the game holds scripts back (map or menu open).
static std::atomic<int> g_Pad{ 0 }; static std::atomic<bool> g_PadSeen{ false }; static std::atomic<uint64_t> g_NativeDown{ 0 };
static std::atomic<bool> g_PadFast{ false };          // look more often, for things that are drawn from this thread
static std::atomic<uint64_t> g_Beat{ 0 }; static std::atomic<int> g_HeldKey{ 0 }; static void (*g_WhileHeld)() = nullptr, (*g_PadTick)(bool held) = nullptr;   // called by the pad thread when the map is open and scripts stand still
static bool Held(uint64_t now) { uint64_t b = g_Beat.load(); return g_WhileHeld && b && now > b + 500; }
static DWORD WINAPI PadThread(LPVOID) {
    using Fn = DWORD(WINAPI*)(DWORD, PadState*);
    HMODULE lib = LoadLibraryA("xinput1_4.dll"); Fn get = lib ? (Fn)GetProcAddress(lib, "XInputGetState") : nullptr;
    uint64_t since = 0, check[4] = {}, lastDown = 0; bool held = false, keyWas = false;
    using Period = UINT(WINAPI*)(UINT); HMODULE mm = g_PadTick ? LoadLibraryA("winmm.dll") : nullptr; Period begin = mm ? (Period)GetProcAddress(mm, "timeBeginPeriod") : nullptr; if (begin) begin(1);   // short sleeps are otherwise rounded up
    for (;; Sleep(g_PadFast ? 2 : g_PadTick ? 4 : 10)) {
        uint64_t now = GetTickCount64(); if (g_PadTick) g_PadTick(Held(now)); bool down = now - g_NativeDown.load() < 60;
        for (DWORD i = 0; get && i < 4; i++) {
            if (now < check[i]) continue;
            PadState s = {}; if (get(i, &s)) { check[i] = now + 2000; continue; }  // empty slot: look again in 2 s
            g_PadSeen = true; if ((s.buttons & 0xC0) == 0xC0) down = true;
        }
        if (!Focused()) { since = 0; continue; }
        bool key = g_HeldKey && (GetAsyncKeyState(g_HeldKey) & 0x8000); if (key && !keyWas && Held(now)) g_WhileHeld(); keyWas = key;
        if (down) { lastDown = now; if (!since) { since = now; held = false; } else if (!held && now - since > 1200) { held = true; g_Pad = 2; } }
        else if (since && now - lastDown > 80) { if (!held) { if (Held(now)) g_WhileHeld(); else g_Pad = 1; } since = 0; }
    }
}
static int BothSticks() {
    static bool started = false;
    if (!started) {
        started = true; HMODULE self; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, (LPCSTR)&PadThread, &self);
        if (HANDLE t = CreateThread(nullptr, 0, PadThread, nullptr, 0, nullptr)) CloseHandle(t);
    }
    if (CORE::IS_BUTTON_DOWN(0, BUTTON_STICK_LEFT) && CORE::IS_BUTTON_DOWN(0, BUTTON_STICK_RIGHT)) g_NativeDown = GetTickCount64();   // the game's own view of the pad
    static bool told = false; if (!told && g_PadSeen) { told = true; Log("controller found"); }
    return g_Pad.exchange(0);
}

static void Script();
BOOL APIENTRY DllMain(HMODULE mod, DWORD why, LPVOID ending) {
    static bool on = false;
    if (why == DLL_PROCESS_ATTACH) {
        char b[MAX_PATH] = {}; GetModuleFileNameA(nullptr, b, MAX_PATH); const char* exe = strrchr(b, '\\');
        if (!exe || _stricmp(exe + 1, "RDR.exe")) return TRUE;                     // RedHook also loads plugins into the launcher and the crash reporter: stay out of those
        GetModuleFileNameA(mod, b, MAX_PATH); g_Dir = b; g_Dir.resize(g_Dir.find_last_of("\\/") + 1);
        ScriptRegister(mod, Script); on = true;
    } else if (why == DLL_PROCESS_DETACH && on && !ending) ScriptUnregister(mod);  // not when the whole game is closing: RedHook may be gone already
    return TRUE;
}