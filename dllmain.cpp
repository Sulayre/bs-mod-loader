
#include "pch.h"
#include <windows.h>
#include <filesystem>
#include <algorithm>
#include <cstdio>
#include "MinHook.h"
#include "winmm_exports.h"

namespace fs = std::filesystem;

using SwapBuffers_t = BOOL(WINAPI*)(HDC);
SwapBuffers_t oSwapBuffers = nullptr;

BOOL WINAPI hkSwapBuffers(HDC hdc)
{
    return oSwapBuffers(hdc);
}

void LoadMods(HMODULE self)
{
    wchar_t path[MAX_PATH];
    if (!GetModuleFileNameW(self, path, MAX_PATH))
        return;

    fs::path mods = fs::path(path).parent_path() / L"mods";
    fs::create_directories(mods);

    std::vector<fs::path> files;

    for (const auto& entry : fs::directory_iterator(mods))
    {
        if (!entry.is_regular_file())
            continue;

        auto ext = entry.path().extension().wstring();

        if (_wcsicmp(ext.c_str(), L".dll") == 0 ||
            _wcsicmp(ext.c_str(), L".asi") == 0)
            files.push_back(entry.path());
    }

    std::sort(files.begin(), files.end());

    for (const auto& file : files)
    {
        if (!LoadLibraryExW(file.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH))
            printf("[BSML] Failed: %ls (%lu)\n", file.filename().c_str(), GetLastError());
        else
            printf("[BSML] Loaded: %ls\n", file.filename().c_str());
    }
}

DWORD WINAPI InitThread(LPVOID param)
{
    HMODULE self = static_cast<HMODULE>(param);

    while (!FindWindowW(nullptr, L"Blade Strangers"))
        Sleep(100);

    Sleep(500);

    AllocConsole();
    FILE* console;
    freopen_s(&console, "CONOUT$", "w", stdout);

    printf("[BSML] Attached to Blade Strangers\n");

    if (MH_Initialize() != MH_OK)
        return 1;

    if (MH_CreateHookApi(
        L"gdi32.dll",
        "SwapBuffers",
        &hkSwapBuffers,
        reinterpret_cast<void**>(&oSwapBuffers)) != MH_OK)
        return 1;

    MH_EnableHook(MH_ALL_HOOKS);

    LoadMods(self);

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, InitThread, hModule, 0, nullptr);
    }

    return TRUE;
}
