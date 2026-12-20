#include <windows.h>
#include <string>
#include <cstdio>

// Konfigurasi default dari Ghosthubdebug.ini
int g_ToggleKey = VK_F5;      // Default F5 (atau sesuaikan tombol D-Pad/Key di GameHub)
bool g_GodMode = false;
bool g_InfiniteAmmo = false;
bool g_MenuOpen = false;

// Ambil path lengkap ke Ghosthubdebug.ini di folder yang sama dengan .asi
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
    g_ToggleKey = GetPrivateProfileIntA("Settings", "ToggleKey", VK_F5, iniPath.c_str());
    g_GodMode = GetPrivateProfileIntA("Cheats", "GodMode", 0, iniPath.c_str()) == 1;
    g_InfiniteAmmo = GetPrivateProfileIntA("Cheats", "InfiniteAmmo", 0, iniPath.c_str()) == 1;
}

DWORD WINAPI MainThread(LPVOID lpParam) {
    HMODULE hModule = static_cast<HMODULE>(lpParam);

    // 1. Tunggu 4 detik agar engine Manhunt 2 & DXVK GameHub selesai inisialisasi
    Sleep(4000);

    // 2. Baca konfigurasi dari Ghosthubdebug.ini
    LoadConfig(hModule);

    // 3. Loop utama (aman di thread terpisah, tidak bikin DllMain deadlock)
    while (true) {
        // Cek tombol buka/tutup menu (pakai GetAsyncKeyState biar ramah input GameHub)
        if (GetAsyncKeyState(g_ToggleKey) & 1) {
            g_MenuOpen = !g_MenuOpen;
            // TODO: Panggil fungsi tampilkan teks / debug menu Manhunt 2 di sini
        }

        // TODO: Taruh logika memory patch / cheat di sini dengan pengecekan pointer != nullptr

        Sleep(50); // Cegah penggunaan CPU 100% di HP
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
