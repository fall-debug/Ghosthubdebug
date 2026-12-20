#include <windows.h>
#include <string>
#include <cstdio>

// ==========================================
// KONFIGURASI & HOTKEY (Ghosthubdebug.ini)
// ==========================================
bool bShowMenu = true; // Langsung tampil saat masuk game biar gampang dites
int iSelectedIndex = 0;
const int MAX_ITEMS = 5;

int iMenuToggleKey = VK_F1;
int iUpKey         = VK_UP;
int iDownKey       = VK_DOWN;
int iToggleKey     = VK_RETURN;

// Status Cheat
bool bGodMode         = false;
bool bInfiniteAmmo    = false;
bool bInfiniteStamina = false;
bool bOneHitKill      = false;
bool bAlwaysShadow    = false;

// ==========================================
// OFFSETS MEMORI MANHUNT 2 PC (SESUAIKAN DENGAN EXE LU)
// Contoh struktur pointer Player (cek via Cheat Engine / referensi PluginMH2)
// ==========================================
uintptr_t baseAddr = 0x00400000;
// Catatan: Ganti placeholder address di bawah ini dengan offset valid Manhunt2.exe kamu
uintptr_t ptrPlayerBase = 0x00789ABC; // Contoh alamat pointer player

// Fungsi Tulis Memori Aman (Anti Access Violation)
template <typename T>
void WriteMemory(uintptr_t address, T value) {
    if (address == 0) return;
    DWORD oldProtect;
    if (VirtualProtect(reinterpret_cast<void*>(address), sizeof(T), PAGE_EXECUTE_READWRITE, &oldProtect)) {
        *reinterpret_cast<T*>(address) = value;
        VirtualProtect(reinterpret_cast<void*>(address), sizeof(T), oldProtect, &oldProtect);
    }
}

std::string GetIniPath(HMODULE hModule) {
    char path[MAX_PATH];
    GetModuleFileNameA(hModule, path, MAX_PATH);
    std::string fullPath(path);
    size_t lastSlash = fullPath.find_last_of("\\/");
    if (lastSlash != std::string::npos) {
        return fullPath.substr(0, lastSlash + 1) + "Ghosthubdebug.ini";
    }
    return "Ghosthubdebug.ini";
}

void LoadConfig(HMODULE hModule) {
    std::string iniPath = GetIniPath(hModule);
    iMenuToggleKey = GetPrivateProfileIntA("Settings", "MenuToggleKey", VK_F1, iniPath.c_str());
    bGodMode       = GetPrivateProfileIntA("Cheats", "GodMode", 0, iniPath.c_str()) == 1;
    bInfiniteAmmo  = GetPrivateProfileIntA("Cheats", "InfiniteAmmo", 0, iniPath.c_str()) == 1;
}

// ==========================================
// RENDER HUD OVERLAY RINGAN (AMAN DI DXVK / GAMEHUB)
// ==========================================
void DrawSimpleHUD(HWND hwnd) {
    if (!bShowMenu || !hwnd) return;

    HDC hdc = GetDC(hwnd);
    if (!hdc) return;

    SetBkMode(hdc, OPAQUE);
    SetBkColor(hdc, RGB(20, 0, 0));      // Latar merah gelap khas GhostHub
    SetTextColor(hdc, RGB(255, 60, 60)); // Teks merah terang

    const char* title = "=== GHOSTHUB DEBUG v1.0 (F1: Hide | UP/DOWN | ENTER) ===";
    TextOutA(hdc, 20, 20, title, strlen(title));

    const char* items[MAX_ITEMS] = {
        bGodMode         ? "[>] GOD MODE        : ON " : "[ ] GOD MODE        : OFF",
        bInfiniteAmmo    ? "[>] INFINITE AMMO   : ON " : "[ ] INFINITE AMMO   : OFF",
        bInfiniteStamina ? "[>] INFINITE STAMINA: ON " : "[ ] INFINITE STAMINA: OFF",
        bOneHitKill      ? "[>] ONE HIT KILL    : ON " : "[ ] ONE HIT KILL    : OFF",
        bAlwaysShadow    ? "[>] ALWAYS SHADOW   : ON " : "[ ] ALWAYS SHADOW   : OFF"
    };

    for (int i = 0; i < MAX_ITEMS; i++) {
        if (i == iSelectedIndex) {
            SetTextColor(hdc, RGB(255, 255, 0)); // Kuning untuk menu yang sedang dipilih
        } else {
            SetTextColor(hdc, RGB(220, 220, 220));
        }
        TextOutA(hdc, 20, 45 + (i * 20), items[i], strlen(items[i]));
    }

    ReleaseDC(hwnd, hdc);
}

// ==========================================
// LOGIKA CHEAT IN-GAME
// ==========================================
void ApplyCheats() {
    // Pastikan pointer player sudah terbentuk di dalam level (bukan di main menu)
    uintptr_t* pPlayer = reinterpret_cast<uintptr_t*>(ptrPlayerBase);
    if (!pPlayer || IsBadReadPtr(pPlayer, sizeof(uintptr_t)) || *pPlayer == 0) {
        return; // Aman dari force close saat loading/main menu
    }

    uintptr_t playerObj = *pPlayer;

    if (bGodMode) {
        // Contoh: Set health float ke 100.0f pada offset health player (sesuaikan offset)
        // WriteMemory<float>(playerObj + 0x104, 100.0f);
    }

    if (bInfiniteStamina) {
        // Contoh: Set stamina float ke 100.0f (sesuaikan offset)
        // WriteMemory<float>(playerObj + 0x108, 100.0f);
    }
}

DWORD WINAPI MainThread(LPVOID lpParam) {
    HMODULE hModule = static_cast<HMODULE>(lpParam);
    Sleep(4000);
    LoadConfig(hModule);

    HWND gameHwnd = FindWindowA(nullptr, "Manhunt 2");
    if (!gameHwnd) {
        gameHwnd = GetForegroundWindow();
    }

    while (true) {
        // Toggle buka/tutup HUD
        if (GetAsyncKeyState(iMenuToggleKey) & 1) {
            bShowMenu = !bShowMenu;
        }

        if (bShowMenu) {
            if (GetAsyncKeyState(iUpKey) & 1) {
                iSelectedIndex = (iSelectedIndex - 1 + MAX_ITEMS) % MAX_ITEMS;
            }
            if (GetAsyncKeyState(iDownKey) & 1) {
                iSelectedIndex = (iSelectedIndex + 1) % MAX_ITEMS;
            }
            if (GetAsyncKeyState(iToggleKey) & 1) {
                switch (iSelectedIndex) {
                    case 0: bGodMode = !bGodMode; break;
                    case 1: bInfiniteAmmo = !bInfiniteAmmo; break;
                    case 2: bInfiniteStamina = !bInfiniteStamina; break;
                    case 3: bOneHitKill = !bOneHitKill; break;
                    case 4: bAlwaysShadow = !bAlwaysShadow; break;
                }
            }
            DrawSimpleHUD(gameHwnd);
        }

        ApplyCheats();
        Sleep(30);
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, MainThread, hModule, 0, nullptr);
        if (hThread) {
            CloseHandle(hThread);
        }
    }
    return TRUE;
}
