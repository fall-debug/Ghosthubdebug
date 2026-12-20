#include <windows.h>
#include <d3d9.h>
#include <string>
#include <Psapi.h>

#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "psapi.lib")

// ============================================================================
// VARIABEL KONFIGURASI (Sinkron dengan ghosthubdebug.ini v0.01)
// ============================================================================
bool bShowMenu = false;
int iMenuToggleKey = VK_F1;
int iSpawnWeaponKey = VK_F2;
int iKillAllKey = VK_F3;
int iToggleGodKey = VK_F4;
int iToggleNoClipKey = VK_F5;

// Player & Combat OP
bool bGodMode = false;
bool bOneHitKill = false;
bool bRapidFire = false;
bool bInstantRedExec = false;
bool bAlwaysShadow = false;
bool bInfiniteAmmo = false;
bool bInfiniteStamina = false;
float fSpeedMultiplier = 1.0f;

// World & AI Control
bool bKillAllEnemies = false;
bool bFriendlyFire = false;
bool bFreezeAI = false;
bool bUnbreakableWeapons = true;
bool bNoFilter = true;
bool bNoClip = false;
float fTimeScale = 1.0f;

// ============================================================================
// FUNGSI AOB PATTERN SCANNER & MEMORY PATCHER (Universal MH2 OldGamesDownload)
// ============================================================================
uintptr_t FindPattern(const char* pattern, const char* mask) {
    MODULEINFO mInfo = { 0 };
    HMODULE hModule = GetModuleHandleA(NULL);
    if (!hModule) return 0;
    GetModuleInformation(GetCurrentProcess(), hModule, &mInfo, sizeof(MODULEINFO));

    uintptr_t base = (uintptr_t)mInfo.lpBaseOfDll;
    uintptr_t size = (uintptr_t)mInfo.SizeOfImage;
    size_t patternLen = strlen(mask);

    for (uintptr_t i = 0; i < size - patternLen; i++) {
        bool found = true;
        for (size_t j = 0; j < patternLen; j++) {
            if (mask[j] != '?' && pattern[j] != *(char*)(base + i + j)) {
                found = false;
                break;
            }
        }
        if (found) return base + i;
    }
    return 0;
}

void PatchBytes(uintptr_t address, const BYTE* bytes, size_t size) {
    if (!address) return;
    DWORD oldProtect;
    VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memcpy((void*)address, bytes, size);
    VirtualProtect((void*)address, size, oldProtect, &oldProtect);
}

void NopBytes(uintptr_t address, size_t size) {
    if (!address) return;
    DWORD oldProtect;
    VirtualProtect((void*)address, size, PAGE_EXECUTE_READWRITE, &oldProtect);
    memset((void*)address, 0x90, size);
    VirtualProtect((void*)address, size, oldProtect, &oldProtect);
}

// ============================================================================
// BACA PENGATURAN DARI ghosthubdebug.ini
// ============================================================================
void LoadGhostHubIni() {
    char iniPath[MAX_PATH];
    GetModuleFileNameA(NULL, iniPath, MAX_PATH);
    std::string path(iniPath);
    path = path.substr(0, path.find_last_of("\\/")) + "\\ghosthubdebug.ini";

    iMenuToggleKey   = GetPrivateProfileIntA("General", "MenuToggleKey", VK_F1, path.c_str());
    bShowMenu        = GetPrivateProfileIntA("General", "AutoOpenMenu", 0, path.c_str()) == 1;

    bGodMode         = GetPrivateProfileIntA("Player_And_Combat_OP", "GodMode", 0, path.c_str()) == 1;
    bOneHitKill      = GetPrivateProfileIntA("Player_And_Combat_OP", "OneHitKill", 0, path.c_str()) == 1;
    bRapidFire       = GetPrivateProfileIntA("Player_And_Combat_OP", "RapidFireNoCooldown", 0, path.c_str()) == 1;
    bInstantRedExec  = GetPrivateProfileIntA("Player_And_Combat_OP", "InstantRedExecution", 0, path.c_str()) == 1;
    bAlwaysShadow    = GetPrivateProfileIntA("Player_And_Combat_OP", "AlwaysShadowUnseen", 0, path.c_str()) == 1;
    bInfiniteAmmo    = GetPrivateProfileIntA("Player_And_Combat_OP", "InfiniteAmmo", 0, path.c_str()) == 1;
    bInfiniteStamina = GetPrivateProfileIntA("Player_And_Combat_OP", "InfiniteStamina", 0, path.c_str()) == 1;

    char buf[32];
    GetPrivateProfileStringA("Player_And_Combat_OP", "SpeedMultiplier", "1.0", buf, sizeof(buf), path.c_str());
    fSpeedMultiplier = std::stof(buf);

    bKillAllEnemies     = GetPrivateProfileIntA("World_And_AI_Control", "KillAllEnemies", 0, path.c_str()) == 1;
    bFriendlyFire       = GetPrivateProfileIntA("World_And_AI_Control", "HunterFriendlyFire", 0, path.c_str()) == 1;
    bFreezeAI           = GetPrivateProfileIntA("World_And_AI_Control", "FreezeEnemyAI", 0, path.c_str()) == 1;
    bUnbreakableWeapons = GetPrivateProfileIntA("World_And_AI_Control", "UnbreakableWeapons", 1, path.c_str()) == 1;
    bNoFilter           = GetPrivateProfileIntA("World_And_AI_Control", "NoFilterUncensored", 1, path.c_str()) == 1;
    bNoClip             = GetPrivateProfileIntA("World_And_AI_Control", "NoClipFreeCam", 0, path.c_str()) == 1;

    GetPrivateProfileStringA("World_And_AI_Control", "TimeScale", "1.0", buf, sizeof(buf), path.c_str());
    fTimeScale = std::stof(buf);

    iSpawnWeaponKey  = GetPrivateProfileIntA("Quick_Hotkeys", "SpawnWeaponKey", VK_F2, path.c_str());
    iKillAllKey      = GetPrivateProfileIntA("Quick_Hotkeys", "KillAllEnemiesKey", VK_F3, path.c_str());
    iToggleGodKey    = GetPrivateProfileIntA("Quick_Hotkeys", "ToggleGodModeKey", VK_F4, path.c_str());
    iToggleNoClipKey = GetPrivateProfileIntA("Quick_Hotkeys", "ToggleNoClipKey", VK_F5, path.c_str());
}

// ============================================================================
// EKSEKUSI CHEAT IN-GAME (Memory Loop & AoB)
// ============================================================================
void ApplyInGameCheats() {
    static uintptr_t baseAddr = (uintptr_t)GetModuleHandleA(NULL);
    if (!baseAddr) return;

    // 1. Patch No Filter / Uncensored Execution
    static uintptr_t addrFilter = FindPattern("\x80\x3D\x00\x00\x00\x00\x00\x74\x0A\xC6\x05", "xx?????xxxx");
    if (addrFilter && bNoFilter) {
        BYTE forceJump[] = { 0xEB };
        PatchBytes(addrFilter + 7, forceJump, 1);
    }

    // 2. Patch Infinite Ammo
    static uintptr_t addrAmmo = FindPattern("\xFF\x4E\x08\x8B\x46\x08\x85\xC0", "xxxxxxxx");
    if (addrAmmo) {
        if (bInfiniteAmmo) NopBytes(addrAmmo, 3);
        else { BYTE orig[] = { 0xFF, 0x4E, 0x08 }; PatchBytes(addrAmmo, orig, 3); }
    }

    // 3. Patch Infinite Stamina
    static uintptr_t addrStamina = FindPattern("\xD9\x5E\x14\xD9\x46\x14\xD8\x1D", "xxxxxxxx");
    if (addrStamina) {
        if (bInfiniteStamina) NopBytes(addrStamina, 3);
        else { BYTE orig[] = { 0xD9, 0x5E, 0x14 }; PatchBytes(addrStamina, orig, 3); }
    }

    // 4. Pointer Player Entity (Health, Stealth, Speed)
    uintptr_t playerPtr = *(uintptr_t*)(baseAddr + 0x38949C);
    if (playerPtr > 0x10000) {
        if (bGodMode) {
            *(float*)(playerPtr + 0x84) = 100.0f;
        }
        if (bAlwaysShadow) {
            *(int*)(playerPtr + 0x118) = 0;
        }
        if (fSpeedMultiplier != 1.0f) {
            *(float*)(playerPtr + 0x9C) = fSpeedMultiplier;
        }
    }

    // 5. World TimeScale
    uintptr_t timeAddr = baseAddr + 0x35B210;
    if (*(float*)timeAddr > 0.0f && *(float*)timeAddr < 10.0f) {
        *(float*)timeAddr = fTimeScale;
    }
}

// ============================================================================
// THEME UI HITAM-PUTIH TAKTIS (v0.01 Initial Release)
// ============================================================================
void ApplyMonochromeTacticalTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 0.0f;
    style.ChildRounding     = 0.0f;
    style.FrameRounding     = 0.0f;
    style.GrabRounding      = 0.0f;
    style.PopupRounding     = 0.0f;
    style.WindowBorderSize  = 1.5f;
    style.FrameBorderSize   = 1.5f;
    style.ItemSpacing       = ImVec2(10.0f, 8.0f);
    style.FramePadding      = ImVec2(6.0f, 4.0f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text]             = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_WindowBg]         = ImVec4(0.02f, 0.02f, 0.02f, 0.96f);
    colors[ImGuiCol_Border]           = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_FrameBg]          = ImVec4(0.00f, 0.00f, 0.00f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]   = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgActive]    = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
    colors[ImGuiCol_CheckMark]        = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrab]       = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.80f, 0.80f, 0.80f, 1.00f);
    colors[ImGuiCol_Button]           = ImVec4(0.05f, 0.05f, 0.05f, 1.00f);
    colors[ImGuiCol_ButtonHovered]    = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
    colors[ImGuiCol_ButtonActive]     = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
    colors[ImGuiCol_Separator]        = ImVec4(1.00f, 1.00f, 1.00f, 0.80f);
}

// ============================================================================
// RENDER UI 2 KOLOM (v0.01)
// ============================================================================
void RenderGhostHubUI() {
    if (!bShowMenu) return;

    ImGui::SetNextWindowSize(ImVec2(640, 390), ImGuiCond_FirstUseEver);
    ImGui::Begin("GHOSTDEBUG // UNIVERSAL OP MENU", &bShowMenu, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);

    ImGui::Text("GHOSTDEBUG // UNIVERSAL OP MENU");
    ImGui::SameLine(ImGui::GetWindowWidth() - 150);
    ImGui::Text("VER: 0.01 [ACTIVE]");
    ImGui::Separator();

    ImGui::Columns(2, "GhostColumns", true);

    // --- KOLOM KIRI: PLAYER & COMBAT OP ---
    ImGui::Text("PLAYER & COMBAT OP");
    ImGui::Separator();
    ImGui::Checkbox("God Mode // Immortal", &bGodMode);
    ImGui::Checkbox("One-Hit Kill", &bOneHitKill);
    ImGui::Checkbox("Rapid Fire // No Cooldown", &bRapidFire);
    ImGui::Checkbox("Instant Red Execution", &bInstantRedExec);
    ImGui::Checkbox("Always Shadow // Unseen", &bAlwaysShadow);
    ImGui::Checkbox("Infinite Ammo", &bInfiniteAmmo);
    ImGui::Checkbox("Infinite Stamina", &bInfiniteStamina);
    ImGui::Text("Speed Multiplier:");
    ImGui::SliderFloat("##Speed", &fSpeedMultiplier, 1.0f, 5.0f, "%.1fx");

    ImGui::NextColumn();

    // --- KOLOM KANAN: WORLD & AI CONTROL ---
    ImGui::Text("WORLD & AI CONTROL");
    ImGui::Separator();
    ImGui::Checkbox("Kill All Enemies", &bKillAllEnemies);
    ImGui::Checkbox("Hunter Friendly Fire", &bFriendlyFire);
    ImGui::Checkbox("Freeze Enemy AI", &bFreezeAI);
    ImGui::Checkbox("Unbreakable Weapons", &bUnbreakableWeapons);
    ImGui::Checkbox("No Filter // Uncensored", &bNoFilter);
    ImGui::Checkbox("NoClip // FreeCam", &bNoClip);
    ImGui::Text("TimeScale:");
    ImGui::SliderFloat("##Time", &fTimeScale, 0.2f, 2.0f, "%.1fx");

    ImGui::Spacing();
    if (ImGui::Button("[ RELOAD INI ]", ImVec2(145, 28))) {
        LoadGhostHubIni();
    }
    ImGui::SameLine();
    if (ImGui::Button("[ F1: HIDE MENU ]", ImVec2(145, 28))) {
        bShowMenu = false;
    }

    ImGui::Columns(1);
    ImGui::Separator();
    ImGui::TextDisabled("GHOSTDEBUG MODDING COMMUNITY // WINLATOR / GAMEHUB / PC");
    ImGui::End();
}

// ============================================================================
// DIRECTX 9 HOOK (EndScene & WndProc)
// ============================================================================
typedef HRESULT(APIENTRY* EndScene_t)(LPDIRECT3DDEVICE9 pDevice);
EndScene_t oEndScene = nullptr;
WNDPROC oWndProc = nullptr;
bool bImGuiInitialized = false;

extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT CALLBACK hkWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_KEYDOWN && wParam == iMenuToggleKey) {
        bShowMenu = !bShowMenu;
    }
    if (bShowMenu && ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam)) {
        return true;
    }
    return CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam);
}

HRESULT APIENTRY hkEndScene(LPDIRECT3DDEVICE9 pDevice) {
    if (!bImGuiInitialized) {
        D3DDEVICE_CREATION_PARAMETERS params;
        pDevice->GetCreationParameters(&params);
        oWndProc = (WNDPROC)SetWindowLongPtr(params.hFocusWindow, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

        ImGui::CreateContext();
        ApplyMonochromeTacticalTheme();
        ImGui_ImplWin32_Init(params.hFocusWindow);
        ImGui_ImplDX9_Init(pDevice);
        bImGuiInitialized = true;
    }

    ApplyInGameCheats();

    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    RenderGhostHubUI();

    ImGui::EndFrame();
    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

    return oEndScene(pDevice);
}

// ============================================================================
// THREAD UTAMA ASI PLUGIN
// ============================================================================
DWORD WINAPI MainThread(LPVOID lpParam) {
    LoadGhostHubIni();
    Sleep(3000);

    IDirect3D9* pD3D = Direct3DCreate9(D3D_SDK_VERSION);
    if (pD3D) {
        D3DPRESENT_PARAMETERS d3dpp = { 0 };
        d3dpp.Windowed = TRUE;
        d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        d3dpp.hDeviceWindow = GetForegroundWindow();

        IDirect3DDevice9* pDummyDevice = nullptr;
        if (SUCCEEDED(pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, d3dpp.hDeviceWindow,
            D3DCREATE_SOFTWARE_VERTEXPROCESSING, &d3dpp, &pDummyDevice))) {
            void** vTable = *reinterpret_cast<void***>(pDummyDevice);
            oEndScene = (EndScene_t)vTable[42];

            DWORD oldProtect;
            VirtualProtect(vTable[42], 5, PAGE_EXECUTE_READWRITE, &oldProtect);
            *(BYTE*)vTable[42] = 0xE9;
            *(DWORD*)((BYTE*)vTable[42] + 1) = (DWORD)hkEndScene - (DWORD)vTable[42] - 5;
            VirtualProtect(vTable[42], 5, oldProtect, &oldProtect);

            pDummyDevice->Release();
        }
        pD3D->Release();
    }

    while (true) {
        if (iToggleGodKey && (GetAsyncKeyState(iToggleGodKey) & 1)) bGodMode = !bGodMode;
        if (iToggleNoClipKey && (GetAsyncKeyState(iToggleNoClipKey) & 1)) bNoClip = !bNoClip;
        Sleep(100);
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        CreateThread(NULL, 0, MainThread, hModule, 0, NULL);
    }
    return TRUE;
}
