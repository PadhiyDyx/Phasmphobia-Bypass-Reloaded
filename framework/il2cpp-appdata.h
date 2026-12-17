// IL2CPP application data.
//
// Symbol declarations come from appdata/il2cpp-generated.h and
// appdata/il2cpp-generated-symbols.inc, produced by tooling/convert.py from
// the Il2CppDumper script.json dump (see tooling/README.md). Regenerate those
// files instead of editing them.

#pragma once

#include <cstdint>

// Core IL2CPP types + forward declarations for every type in the dump.
// Guarded and at global scope (same layout as the legacy il2cpp-types.h
// design), so user code referencing dump types by pointer keeps working.
#include "il2cpp-generated.h"

// Application function pointers: every dump symbol referenced by user/ +
// framework/ code, as extern declarations inside namespace app. The .inc has
// no include guard; it is included on demand with DO_APP_FUNC defined (this
// extern form here, the assignment form in il2cpp-init.cpp).
#define DO_APP_FUNC(a, r, n, p) extern r (*n) p
namespace app {
#include "il2cpp-generated-symbols.inc"
}
#undef DO_APP_FUNC

// IL2CPP API functions. The Il2CppDumper dump carries no offsets for the
// il2cpp runtime API, but GameAssembly.dll exports it by name; the pointers
// are resolved with GetProcAddress in init_il2cpp() (framework/il2cpp-init.cpp).
extern Il2CppString* (*il2cpp_string_new)(const char* str);

// Runtime API the Run thread uses to attach itself before calling il2cpp
// runtime functions (task 3.3 crash fix): il2cpp_domain_get reports whether
// Runtime::Init completed; il2cpp_thread_attach/detach bind the calling
// thread to the runtime. Resolved by name in init_il2cpp().
extern void* (*il2cpp_domain_get)(void);
extern void* (*il2cpp_thread_attach)(void* domain);
extern void (*il2cpp_thread_detach)(void* thread);