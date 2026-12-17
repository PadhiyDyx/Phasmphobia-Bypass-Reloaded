// winhttp.dll proxy support.
//
// UnityPlayer.dll statically imports four WinHttp* functions from
// WINHTTP.dll, and vivoxsdk.dll (dependency of the VivoxNative voice
// plugin) statically imports nine, including seven more. When this DLL is
// deployed into the game directory as winhttp.dll (the load mechanism used
// for task 3.3 - see the File_Exists_Hook comment in user\main.cpp), it
// must provide the union of those imports itself - eleven exports in total;
// each one forwards to the real system winhttp.dll, loaded by full path so
// the proxy is not re-entered by name.
#pragma once

// Resolve the real system winhttp.dll and its exported functions.
// Called from DllMain; idempotent.
void InitWinHttpProxy();
