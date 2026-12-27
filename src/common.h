// Shared helpers for MapMarkers and HorseLoot.
#pragma once
#include <pch.h>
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
static int BothSticks() {
    using Fn = DWORD(WINAPI*)(DWORD, PadState*);
    static Fn get = [] { HMODULE m = LoadLibraryA("xinput1_4.dll"); return m ? (Fn)GetProcAddress(m, "XInputGetState") : nullptr; }();
    static uint64_t since = 0, check[4] = {}; static bool heldSent = false;
    if (!get || !Focused()) { since = 0; return 0; }
    bool down = false; uint64_t now = GetTickCount64();
    for (DWORD i = 0; i < 4; i++) {
        if (now < check[i]) continue;
        PadState s = {}; if (get(i, &s)) { check[i] = now + 3000; continue; }   // empty slot: look again in 3 s
        if ((s.buttons & 0xC0) == 0xC0) down = true;
    }
    if (down) { if (!since) { since = now; heldSent = false; } else if (!heldSent && now - since > 1200) { heldSent = true; return 2; } return 0; }
    int r = since && !heldSent && now - since > 40 ? 1 : 0; since = 0; return r;
}

static void Script();
BOOL APIENTRY DllMain(HMODULE mod, DWORD why, LPVOID) {
    if (why == DLL_PROCESS_ATTACH) {
        char b[MAX_PATH] = {}; GetModuleFileNameA(mod, b, MAX_PATH); g_Dir = b; g_Dir.resize(g_Dir.find_last_of("\\/") + 1);
        ScriptRegister(mod, Script);
    } else if (why == DLL_PROCESS_DETACH) ScriptUnregister(mod);
    return TRUE;
}
