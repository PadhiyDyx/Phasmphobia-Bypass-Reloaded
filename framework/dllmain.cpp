// Generated C++ file by Il2CppInspector - http://www.djkaty.com - https://github.com/djkaty
// DLL entry point

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "main.h"
#include "helpers.h"
#include "winhttp-proxy.h"

// DLL entry point
BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        // Task 3.3: this DLL is deployed as winhttp.dll (a proxy for the
        // system winhttp.dll); set up the forwarding exports before anything
        // in the process can call them. Symbol resolution moved to Run() -
        // GameAssembly.dll is not mapped yet at proxy load time.
        InitWinHttpProxy();
        {
            HANDLE runThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE) Run, NULL, 0, NULL);
            LogWrite(std::string("MARK-0 CreateThread = ") + to_hex_string((uintptr_t)runThread)
                + (runThread ? std::string() : " err " + std::to_string((int)GetLastError())));
        }
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}