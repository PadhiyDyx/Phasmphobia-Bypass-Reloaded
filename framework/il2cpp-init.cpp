// IL2CPP application initializer.
//
// Resolves the DO_APP_FUNC symbol pointers from the generated symbol file
// (appdata/il2cpp-generated-symbols.inc, produced by tooling/convert.py) as
// baseAddress + RVA, and resolves the il2cpp runtime API by export name.

#include "pch-il2cpp.h"

// HMODULE / GetModuleHandleW / GetProcAddress (the PCH carries no windows.h).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "il2cpp-appdata.h"
#include "il2cpp-init.h"
#include "helpers.h"

// Define the application function pointers in THIS translation unit (the
// other TUs see them as extern declarations through il2cpp-appdata.h).
// The .inc has no include guard, so it is processed again inside
// init_il2cpp() below to assign the pointers.
#define DO_APP_FUNC(a, r, n, p) r (*n) p
namespace app {
#include "il2cpp-generated-symbols.inc"
}
#undef DO_APP_FUNC

// Define the IL2CPP API function pointer in this TU (declared extern in
// il2cpp-appdata.h; assigned by GetProcAddress in init_il2cpp() below).
Il2CppString* (*il2cpp_string_new)(const char* str);

// Runtime API definitions (task 3.3 crash fix); declared extern in
// il2cpp-appdata.h, assigned by GetProcAddress in init_il2cpp() below.
void* (*il2cpp_domain_get)(void);
void* (*il2cpp_thread_attach)(void* domain);
void (*il2cpp_thread_detach)(void* thread);

// IL2CPP application initializer
void init_il2cpp()
{
	// Get base address of IL2CPP module
	uintptr_t baseAddress = GetBaseAddress();

	using namespace app;

	// Define application function addresses (RVA offsets from the generated
	// symbol file). The types were already declared through il2cpp-appdata.h
	// (the generated header's type block is guarded); this include re-emits
	// only the raw DO_APP_FUNC lines, which expand to pointer assignments.
	#define DO_APP_FUNC(a, r, n, p) n = (r (*) p)(baseAddress + a)
	#include "il2cpp-generated-symbols.inc"
	#undef DO_APP_FUNC

	// Resolve IL2CPP API functions exported by name from the IL2CPP module
	// (the dump has no offsets for these).
	HMODULE il2cppModule = GetModuleHandleW(L"GameAssembly.dll");
	if (il2cppModule)
	{
		il2cpp_string_new = (Il2CppString* (*)(const char*))
			GetProcAddress(il2cppModule, "il2cpp_string_new");

		// Runtime API used by the Run thread to attach itself before calling
		// il2cpp_string_new (task 3.3 crash fix).
		il2cpp_domain_get = (void* (*)(void))
			GetProcAddress(il2cppModule, "il2cpp_domain_get");
		il2cpp_thread_attach = (void* (*)(void*))
			GetProcAddress(il2cppModule, "il2cpp_thread_attach");
		il2cpp_thread_detach = (void (*)(void*))
			GetProcAddress(il2cppModule, "il2cpp_thread_detach");
	}

	// Probe: confirm symbol resolution at DLL load.
	// (change update-for-latest-game-version, task 2.3)
	LogWrite("Symbol probe, IL2CPP base " + to_hex_string((uintptr_t)baseAddress) + ":");
	LogWrite("  il2cpp_string_new = " + to_hex_string((uintptr_t)il2cpp_string_new));
	LogWrite("  il2cpp_domain_get = " + to_hex_string((uintptr_t)il2cpp_domain_get));
	LogWrite("  il2cpp_thread_attach = " + to_hex_string((uintptr_t)il2cpp_thread_attach));
	LogWrite("  il2cpp_thread_detach = " + to_hex_string((uintptr_t)il2cpp_thread_detach));
	LogWrite("  System_IO_File__Exists = " + to_hex_string((uintptr_t)System_IO_File__Exists));
	LogWrite("  System_IO_Directory__Exists = " + to_hex_string((uintptr_t)System_IO_Directory__Exists));
	LogWrite("  System_Environment__GetCommandLineArgs = " + to_hex_string((uintptr_t)System_Environment__GetCommandLineArgs));
	LogWrite("  System_String__Compare = " + to_hex_string((uintptr_t)System_String__Compare));
}