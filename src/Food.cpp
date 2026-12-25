// The food and elixir option of Keep Inventory Open. It does nothing itself: KeepInventoryOpen.asi checks whether this file is loaded.
#include <windows.h>
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID) { if (why == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h); return TRUE; }
