#include "pch.h"

HINSTANCE g_hInstance = nullptr;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
        g_hInstance = reinterpret_cast<HINSTANCE>(hModule);
    return TRUE;
}
