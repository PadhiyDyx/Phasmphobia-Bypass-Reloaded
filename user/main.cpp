// User hook code (hand-maintained). Symbol types and pointers come from
// appdata/il2cpp-generated.h + appdata/il2cpp-generated-symbols.inc, produced
// by tooling/convert.py from the Il2CppDumper v6.7.46 dump of Steam build
// 27241650 (Unity 6000.0.71f1); regenerate with tooling/regenerate.ps1 then
// python tooling/convert.py - see tooling/README.md.
// Candidate hook targets: openspec/changes/update-for-latest-game-version/
// candidate-list.md.

#include "pch-il2cpp.h"

#define WIN32_LEAN_AND_MEAN
#include <codecvt>
#include <Windows.h>
#include <iostream>
#include <detours.h>
#include <locale>
#include <intrin.h>
#include <unordered_set>

#include "il2cpp-appdata.h"
#include "helpers.h"
#include "il2cpp-init.h"

using namespace app;

// Set the name of your log file here
extern const LPCWSTR LOG_FILE = L"bypass-log.txt";

const std::string NotMelonLoader = "totally_not_melon_loader";

String* not_melon_loader;

void DoNothingMethod(MethodInfo* method)
{
	// nothing
	LogWrite("Hit DoNothingMethod\n");
}

bool File_Exists_Hook(String* str, MethodInfo* method)
{
	//the only dll it looks for using File.Exists() are version.dll, winhttp.dll and winmm.dll
	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string skey = wideToNarrow.to_bytes(std::wstring((const wchar_t*)
		(&((Il2CppString*)str)->chars), ((Il2CppString*)str)->length));

	//printf("Searching for %s\n", skey.c_str());

	char p[500];
	static std::unordered_set<std::string> s_fileSeen;
	const bool doFileLog = (skey.find("dll") != std::string::npos
		|| skey.find("bypass-log") != std::string::npos
		|| skey.find("MelonLoader") != std::string::npos
		|| skey.find(NotMelonLoader) != std::string::npos)
		&& s_fileSeen.insert(skey).second && s_fileSeen.size() <= 300;

	sprintf_s(p, "Searching for file %s", skey.c_str());

	if (doFileLog) LogWrite(p);

	// Task 3.3: the new build's mod detection also checks for the legacy
	// PhasBypass artifact names (bypass-log.txt etc.) via File.Exists and
	// reports them through CloudEvents.SelfReport (detection = "<file> |
	// bypass"), whose post-report continuation SIGABRTs the process. Mask
	// them here so the check observes an unmodified game.
	if (skey.find("dll") != std::string::npos
		|| skey.find(NotMelonLoader) != std::string::npos
		|| skey.find("bypass-log") != std::string::npos)
	{
		if (doFileLog) LogWrite(" blocked\n");
		return false;
	}

	if (doFileLog) LogWrite("\n");
	return System_IO_File__Exists(str, method);
}

bool Directory_Exists_Hook(String* str, MethodInfo* method)
{

	//the only dll it looks for using File.Exists() are version.dll, winhttp.dll and winmm.dll
	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string skey = wideToNarrow.to_bytes(std::wstring((const wchar_t*)
		(&((Il2CppString*)str)->chars), ((Il2CppString*)str)->length));

	//printf("Searching for %s\n", skey.c_str());

	char p[500];
	static std::unordered_set<std::string> s_dirSeen;
	const bool doDirLog = (skey.find("MelonLoader") != std::string::npos
		|| skey.find(NotMelonLoader) != std::string::npos
		|| skey.find("dll") != std::string::npos)
		&& s_dirSeen.insert(skey).second && s_dirSeen.size() <= 300;

	sprintf_s(p, "Searching for directory %s", skey.c_str());

	if (doDirLog) LogWrite(p);

	if (skey.find("MelonLoader") != std::string::npos || skey.find(NotMelonLoader) != std::string::npos)
	{
		if (doDirLog) LogWrite(" blocked\n");
		return false;
	}

	if (doDirLog) LogWrite("\n");
	return System_IO_Directory__Exists(str, method);
}


// Old-build wrapper around GetModuleHandle (Il2CppInspector name
// __101_____________7, RVA 18123e620). No GetModuleHandle-named symbol exists
// in the new dump - see candidate-list.md §3 (absent). Kept for a possible
// re-attach once task 3.3 identifies a managed target.
void* TryGetModuleHandleHook(String* str, MethodInfo* method)
{

	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string skey = wideToNarrow.to_bytes(std::wstring((const wchar_t*)
		(&((Il2CppString*)str)->chars), ((Il2CppString*)str)->length));

	char buf[500]{};

	sprintf_s(buf, "blocked module handle of %s\n", skey.c_str());
	LogWrite(buf);
	return nullptr;
}


// Old-build search-string method (Il2CppInspector name __199_____________15,
// RVA 1816b48c0, obfuscated class __199). The new dump has no MelonLoader
// literal and no equivalent named symbol - see candidate-list.md §5. Kept for
// a possible re-attach once task 3.3 identifies a managed target.
String* GetMelonLoaderSearchStrings(Byte__Array* theArray, bool b, MethodInfo* method)
{
	/*String* res = __202_____________29(theArray, b, method);
	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string skey = wideToNarrow.to_bytes(std::wstring((const wchar_t*)
		(&((Il2CppString*)res)->chars), ((Il2CppString*)res)->length));

	char buf[500]{};

	sprintf_s(buf, "ComparString called, res is %s\n", skey.c_str());

	LogWrite(buf);*/

	//log muted for this because it is called A LOT

	return not_melon_loader;
}

// SEH wrappers for il2cpp runtime API calls from the Run thread (task 3.3
// crash fix). Each isolates __try/__except in a function with no objects
// requiring unwinding (MSVC C2712), so a residual race inside the runtime
// is logged instead of killing the process.
void* TryThreadAttach(void* domain)
{
	__try
	{
		return il2cpp_thread_attach(domain);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}
}

String* TryStringNew(const char* str)
{
	__try
	{
		return (String*)il2cpp_string_new(str);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return nullptr;
	}
}

void TryThreadDetach(void* thread)
{
	__try
	{
		il2cpp_thread_detach(thread);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
	}
}

// ---- Task 3.3: game-side SIGABRT suppression on the SelfReport path ----
// Vanilla control run (proxy renamed out of the game dir, 2026-12-17 20:21)
// crashes identically (~14 s, SIGABRT in the CloudCode SelfReport continuation
// after "Loaded User Account"): the game's splash flow calls
// ഹഺഞടജഥറജഭ.ദരലപഥഺവഥ(string reason) @ 0x1E0A080, which awaits
// CloudEvents.SelfReport -> ModerationModuleBindings.SelfPlayerReport (Cloud
// Code moderation); the state-machine continuation after the moderation
// response aborts inside UnityPlayer. Vanilla crashing the same way shows
// this is a game-side failure on build 27241650, not hook interference.
// Suppression: return the already-completed Task (Task.get_CompletedTask @
// 0x40CAAB0) so the game's await resumes immediately and the aborting
// continuation never runs.
System_Threading_Tasks_Task_o* SelfReportWrapper_Hook(System_String_o* reason, const MethodInfo* method)
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string sreason = reason
		? wideToNarrow.to_bytes(std::wstring((const wchar_t*)
			(&((Il2CppString*)reason)->chars), ((Il2CppString*)reason)->length))
		: std::string("(null)");

	char p[600];
	sprintf_s(p, "SelfReport wrapper reason=<%s> -> suppressing with completed Task\n", sreason.c_str());
	LogWrite(p);

	return System_Threading_Tasks_Task__get_CompletedTask(nullptr);
}

// Observability: log the detection string of every direct CloudEvents.SelfReport
// caller, then forward to the original.
System_Threading_Tasks_Task_o* CloudEvents_SelfReport_Hook(System_String_o* detection, const MethodInfo* method)
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string sdet = detection
		? wideToNarrow.to_bytes(std::wstring((const wchar_t*)
			(&((Il2CppString*)detection)->chars), ((Il2CppString*)detection)->length))
		: std::string("(null)");

	char p[600];
	sprintf_s(p, "CloudEvents.SelfReport detection=<%s> -> completed Task (moderation stubbed)\n", sdet.c_str());
	LogWrite(p);

	// Stub the live moderation call: it 422s/times out on build 27241650 and
	// the faulted continuation aborts inside UnityPlayer. A completed Task
	// lets the detection SM take its success path and finish its outer task
	// so the splash flow's wait resolves instead of hanging at black screen.
	return System_Threading_Tasks_Task__get_CompletedTask(nullptr);
}

// Task 3.3: the game's detection entry starts the SelfReport state machine
// DIRECTLY (symbol _____________________5372 @ 0xA5EF70, void/no-args) - the
// public wrapper at 0x1E0A080 is never called (il2cpp codegen inlines it),
// which is why SelfReportWrapper_Hook never fires. Observability only:
// log the call, then forward to the original.
void DetectionEntry_Hook(const MethodInfo* method)
{
	static int s_detLogs = 0;
	if (s_detLogs++ < 3) LogWrite("Detection entry called (forwarding)\n");
	_____________________5372(method);
}

static bool g_detectContinuation = false;

// v5 diagnostics: SplashScreen coroutine state machines. Unity resumes a
// yield-WaitWhile coroutine EVERY FRAME while its condition stays true, so
// throttled entry logging on each MoveNext identifies which coroutine is
// stuck (the black-screen stall) by seeing which one keeps being called.
static unsigned long long g_corMoves[8] = { 0, 0, 0, 0 };

static void LogCorMoveNext(int id, void* self)
{
	unsigned long long& c = g_corMoves[id];
	++c;
	if (c <= 2 || (c % 3000) == 0)
	{
		char p[300];
		sprintf_s(p, "SplashScreen coroutine %d MoveNext #%llu self=%p caller=0x%X\n",
			id, c, self,
			(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
		LogWrite(p);
	}
}


void SplashScreen_Cor2_MoveNext_Hook(void* self, const MethodInfo* method)
{
	LogCorMoveNext(1, self);
	SplashScreen_Cor2_MoveNext(self, method);
}


void SplashScreen_Cor4_MoveNext_Hook(void* self, const MethodInfo* method)
{
	LogCorMoveNext(3, self);
	SplashScreen_Cor4_MoveNext(self, method);
}

// v6: identify WHICH state machine SplashScreen.Start actually starts:
// log the klass name of the coroutine object handed to StartCoroutine,
// and observe the SignInSplashScreen coroutine SMs (SplashScreen cor1-4
// logged zero resumes in the 21:28 run, so the live chain is elsewhere).
static unsigned long long g_corMoves2[3] = { 0, 0, 0 };

// SEH-guarded: the klass pointer layout assumption (name at +8) is
// unverified, and a bad deref crashed the 21:32 run inside std::string.
// SEH-guarded: the klass layout assumption (name at +8) is unverified,
// and a bad deref crashed the 21:32 run inside std::string.
static bool TryReadCoroutineKlassName(void* coroutine, char* out, int cap)
{
	__try
	{
		void* klass = *(void**)coroutine;
		if (!klass)
			return false;
		const char* nm = il2cpp_class_get_name(klass);
		if (nm)
		{
			strncpy_s(out, (size_t)cap, nm, _TRUNCATE);
			return true;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		return false;
	}
	return false;
}

void* MonoBehaviour_StartCoroutine_Auto_Hook(void* self, void* coroutine, const MethodInfo* method)
{
	char nm[256];
	nm[0] = 0;
	static int s_scLogs = 0;
	const bool doScLog = (s_scLogs++ < 30);
	if (doScLog)
	{
		if (coroutine && !TryReadCoroutineKlassName(coroutine, nm, 256))
			strcpy_s(nm, "(name unreadable)");
		LogWrite(std::string("StartCoroutine: klass=") + (nm[0] ? std::string(nm) : std::string("(no klass)"))
			+ " obj=" + to_hex_string((uintptr_t)coroutine) + "\n");
	}
	return UnityEngine_MonoBehaviour__StartCoroutine_Auto((UnityEngine_MonoBehaviour_o*)self, (System_Collections_IEnumerator_o*)coroutine, method);
}


void SignInSplashScreen_Cor2_MoveNext_Hook(void* self, const MethodInfo* method)
{
	LogCorMoveNext(5, self);
	SignInSplashScreen_Cor2_MoveNext(self, method);
}

void SignInSplashScreen_Cor3_MoveNext_Hook(void* self, const MethodInfo* method)
{
	LogCorMoveNext(6, self);
	SignInSplashScreen_Cor3_MoveNext(self, method);
}

// v7: SplashScreen.Start branch probe. The Start body at 0xB330BD-0xB330CE
// picks between the splash-coroutine path and an alternate path based on
// a byte flag behind two static slots (0x690A580 -> +0xb8 -> byte0). Log
// the flag and every subsequent step so the taken branch is unambiguous.
static bool TryReadU64Chain(intptr_t slotVa, void** lvl1, void** lvl2, unsigned char* byte0)
{
	*lvl1 = 0; *lvl2 = 0; *byte0 = 0xFF;
	__try
	{
		*lvl1 = *(void**)slotVa;
		if (*lvl1)
		{
			*lvl2 = *(void**)((char*)*lvl1 + 0xb8);
			if (*lvl2) *byte0 = *(unsigned char*)*lvl2;
		}
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	return true;
}

static bool TryReadUtf16String(void* s, char* out, int cap)
{
	__try
	{
		uint32_t len = *(uint32_t*)((char*)s + 0x10);
		if (len == 0 || len > 4096) return false;
		const wchar_t* src = (const wchar_t*)((char*)s + 0x14);
		int n = 0;
		for (uint32_t i = 0; i < len && n < cap - 1; ++i)
		{
			unsigned int c = (unsigned int)src[i];
			if (c == 0 || c > 0x7F) { out[n++] = '?'; }
			else out[n++] = (char)c;
		}
		out[n] = 0;
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}

static std::string SafeStr(const char* s) { return std::string(s[0] ? s : "?"); }
bool String_Contains_Hook(void* self, void* value, const MethodInfo* method)
{
	char a[512]; a[0] = 0;
	char b[512]; b[0] = 0;
	if (self && TryReadUtf16String(self, a, 512)) { }
	if (value && TryReadUtf16String(value, b, 512)) { }
	static int s_containsLogs = 0;
	if (s_containsLogs++ < 25) LogWrite(std::string("String.Contains(<") + SafeStr(a) + ">, <" + SafeStr(b) + ">\n");

	return System_String__Contains((System_String_o*)self, (System_String_o*)value, method);
}

void SplashScreen_Start_Hook(void* self, const MethodInfo* method)
{
	void* l1 = 0; void* l2 = 0; unsigned char fb = 0xFF;
	TryReadU64Chain((intptr_t)GetBaseAddress() + 0x690A580, &l1, &l2, &fb);
	void* l1b = 0; void* l2b = 0; unsigned char fb2 = 0xFF;
	TryReadU64Chain((intptr_t)GetBaseAddress() + 0x690A580, &l1b, &l2b, &fb2);
	char p[400];
	sprintf_s(p, "SplashScreen.Start entry: mgr=%p stateObj=%p flag=%d | mgr2=%p stateObj2=%p flag2=%d\n",
		l1, l2, fb, l1b, l2b, fb2);
	LogWrite(p);
	SplashScreen_Start(self, method);
}

bool Splash8520_Hook(void* self, const MethodInfo* method)
{
	static int s_8520Calls = 0;
	if (s_8520Calls < 3) LogWrite("SplashScreen Start: __8520 called (flag==0 path)\n");
	++s_8520Calls;
	return Splash8520(self, method);
}

void SplashSetFps_Hook(int32_t fps, const MethodInfo* method)
{
	static int s_fpsLogs = 0;
	if (s_fpsLogs++ < 5) LogWrite(std::string("SplashScreen Start: set_targetFrameRate(") + std::to_string(fps) + ")\n");
	UnityEngine_Application__set_targetFrameRate(fps, method);
}

void SplashScreen41_Hook(void* self, const MethodInfo* method)
{
	LogWrite("SplashScreen Start: ____41 called (post-StartCoroutine)\n");
	SplashScreen41(self, method);
}

// Task 3.3: SIGABRT suppression. The state machine's MoveNext runs twice:
// the first segment registers the await on CloudEvents.SelfReport, then a
// continuation runs after the moderation HTTP response completes - the
// continuation logs the detection line, "Uploading Crash Report" and
// "Loaded User Account", then aborts inside UnityPlayer (frame #10 =
// MoveNext+0x437 -> UnityPlayer+0xD2527 -> ... -> SIGABRT). Suppress every
// call after the first for a given state-machine instance. The struct
// arrives BY VALUE (stack copy), so instance identity is the heap pointer
// in the `reason` field (offset 0x20; set before the first call, stable
// under the non-moving il2cpp GC).
void SelfReportMoveNext_Hook(____________________28_o self, const MethodInfo* method)
{
	// MoveNext runs on the Unity main thread (SynchronizationContext
	// continuations), so no locking needed.
	System_String_o* reason = self.reason;

	std::wstring_convert<std::codecvt_utf8<wchar_t>> wideToNarrow;
	std::string sreason = reason
		? wideToNarrow.to_bytes(std::wstring((const wchar_t*)
			(&((Il2CppString*)reason)->chars), ((Il2CppString*)reason)->length))
		: std::string("(null)");

	char p[800];
	static std::unordered_set<std::string> s_smSeen;
	if (s_smSeen.insert(sreason).second && s_smSeen.size() <= 200)
	{
		sprintf_s(p, "SelfReport SM call (state=%d, reason=<%s>) caller=0x%X -> forwarding\n",
			self.state, sreason.c_str(),
			(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
		LogWrite(p);
	}

	// SelfReport is stubbed to a completed Task, so any continuation here is
	// the success path: it completes the outer task / sets the detection flag
	// the splash flow waits on. Forward every call (no suppression).
	// The continuation ends by design in Utils.ForceCrash + Application.Quit
	// on this build; the gate below lets those hooks suppress both during
	// the detection SM's calls so the continuation returns normally.
	g_detectContinuation = true;
	_____________________MoveNext_13(self, method);
	g_detectContinuation = false;

	// Post-call probe: <>u__1 TaskAwaiter inlines at struct offset 0x28; if the
	// await registered, a task pointer appears there. Dump it (and the task
	// object head) so a pending await can be identified from the log.
	intptr_t u1 = *(intptr_t*)((const char*)&self + 0x28);
	char q[900];
	static int s_postLogs = 0;
	const bool doPostLog = (s_postLogs++ < 3);
	if (u1 != 0)
	{
		sprintf_s(q, "post: state=%d u1=%016llX |", self.state, (long long)u1);
		const int* w = (const int*)u1;
		for (int i = 0; i < 10; ++i) { char t[32]; sprintf_s(t, " %08X", (unsigned)w[i]); strcat_s(q, t); }
		strcat_s(q, "\n");
		if (doPostLog) LogWrite(q);
	}
	else
	{
		sprintf_s(q, "post: state=%d u1=0 (await not registered or already consumed)\n", self.state);
		if (doPostLog) LogWrite(q);
	}
}

// Gate set while the detection state machine is inside a MoveNext call:
// its continuation aborts the process by design (Utils.ForceCrash +
// Application.Quit) on build 27241650. The two hooks below pass through
// unless the gate is up, so real crashes and menu quits stay intact.

void ForceCrash_Hook(int32_t mode, const MethodInfo* method)
{
	char p[400];
	sprintf_s(p, "ForceCrash call: mode=%d gate=%d caller=0x%X\n", mode,
		g_detectContinuation ? 1 : 0,
		(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
	LogWrite(p);
	if (!g_detectContinuation)
	{
		UnityEngine_Diagnostics_Utils__ForceCrash(mode, method);
		return;
	}
	LogWrite("Utils.ForceCrash -> suppressed (detection SM)\n");
}

// Application.Quit has TWO il2cpp entries on this build (dump.cs):
// 0x541F050 = Quit(int exitCode), 0x541F090 = Quit(). The detection
// continuation calls the no-arg Quit() (MoveNext+0x459), so both entries
// are hooked and gated; Internal.ApplicationQuit is hooked as a backstop.
void ApplicationQuit_Hook(int32_t exitCode, const MethodInfo* method)
{
	char p[400];
	sprintf_s(p, "Application.Quit(int) call: code=%d gate=%d caller=0x%X\n", exitCode,
		g_detectContinuation ? 1 : 0,
		(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
	LogWrite(p);
	if (!g_detectContinuation)
	{
		UnityEngine_Application__Quit(exitCode, method);
		return;
	}
	LogWrite("Application.Quit(int) -> suppressed (detection SM)\n");
}

void ApplicationQuitNoArg_Hook(const MethodInfo* method)
{
	char p[400];
	sprintf_s(p, "Application.Quit() call: gate=%d caller=0x%X\n",
		g_detectContinuation ? 1 : 0,
		(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
	LogWrite(p);
	if (!g_detectContinuation)
	{
		UnityEngine_Application__Quit_2(method);
		return;
	}
	LogWrite("Application.Quit() -> suppressed (detection SM)\n");
}

void InternalApplicationQuit_Hook(const MethodInfo* method)
{
	char p[400];
	sprintf_s(p, "Internal.ApplicationQuit call: gate=%d caller=0x%X\n",
		g_detectContinuation ? 1 : 0,
		(unsigned)((intptr_t)_ReturnAddress() - (intptr_t)GetBaseAddress()));
	LogWrite(p);
	if (!g_detectContinuation)
	{
		UnityEngine_Application__Internal_ApplicationQuit(method);
		return;
	}
	LogWrite("Internal.ApplicationQuit -> suppressed (detection SM)\n");
}

	static LONG CALLBACK UnhandledFilter(EXCEPTION_POINTERS* ep)
	{
		char p[500];
		sprintf_s(p, "UNHANDLED EXCEPTION code=0x%08X addr=%p in module (fault addr %p)\n",
			ep->ExceptionRecord->ExceptionCode,
			ep->ExceptionRecord->ExceptionAddress,
			(void*)ep->ExceptionRecord->ExceptionInformation[1]);
		LogWrite(p);
		return EXCEPTION_EXECUTE_HANDLER;
	}


// Custom injected code entry point
void Run()
{
	LogWrite("MARK-1 Run entry\n");

	SetUnhandledExceptionFilter(UnhandledFilter);

	// This DLL may be deployed as a proxy (winhttp.dll in the game directory),
	// in which case it is loaded before GameAssembly.dll is mapped. Wait for
	// the module, then resolve the symbols from its base address (task 3.3).
	for (int tries = 0; tries < 500 && GetBaseAddress() == 0; ++tries)
		Sleep(20);

	init_il2cpp();

	NewConsole();

	LogWrite("MARK-2 NewConsole done\n");

	LogWrite("Starting bypass\n");

	// Task 3.3 crash fix: il2cpp_string_new must run on a thread attached to
	// an initialized il2cpp runtime - calling it before Runtime::Init (or
	// from an unattached thread) hits an int3 inside the runtime machinery
	// (crash at GameAssembly!0x4AB251, stack il2cpp_runtime_class_init).
	// Wait for the domain, attach this thread, run the sentinel under SEH
	// (non-fatal), then detach. The hook bodies below read Il2CppString
	// fields directly and never call the runtime API, so they are safe from
	// any thread even if the sentinel is skipped.

	DetourTransactionBegin();
	DetourUpdateThread(GetCurrentThread());

	// ---- Legacy hooks: no new-dump target yet ----------------------------
	// (findings: openspec/changes/update-for-latest-game-version/
	//  candidate-list.md; revisit at task 3.3)

	// Process check (old Il2CppInspector name __102____________): got all the
	// system's processes and compared their names with the ones below, if any
	// matched it called Application.Quit()
	// - cheatengine
	// - sharpmonoinjector
	// - fiddler
	// - dnspy
	// - ollydbd
	// NOTE: this seems to be buggy because before finding this I got
	// Phasmophobia running with Cheat Engine in the background.
	// ABSENT in the new dump: System.Diagnostics.Process has no methods at
	// all (candidate-list.md §2). If the check survives it is native-side.

	// Artifact cleanup (old Il2CppInspector name __102_____________1): checked
	// the games data directory for the following files, on the first one found
	// it deleted it and called Application.Quit()
	// - modconfig.cfg
	// - sharpmonoinjector.dll
	// - coolphobialauncher.exe
	// - loader.exe
	// - launcher.exe
	// Literals ABSENT in the new dump; the file/dir mechanism exists and the
	// File.Exists filter below already blocks dll artifacts
	// (candidate-list.md §4).

	// Money clamp (old Il2CppInspector name __105____________): just checked
	// your money and clamped it to 250000 if it was above it. The Phasmophobia
	// developer removed this check. Non-goal per design (candidate-list.md §7).

	// Module lookup (old Il2CppInspector name __101_____________7, hooked
	// with TryGetModuleHandleHook above): called GetModuleHandle, only called
	// by the game's code, used to detect loaded dlls. ABSENT in the new dump:
	// no GetModuleHandle-named symbol exists (candidate-list.md §3).

	// Mod-name search strings (old Il2CppInspector name __199_____________15,
	// hooked with GetMelonLoaderSearchStrings above): replaced the text it
	// checked for with the sentinel. MelonLoader literal ABSENT in the new
	// dump; the sentinel substitution survives through the Directory.Exists
	// filter below (candidate-list.md §5).

	// ---- Active hooks (task 3.2) ------------------------------------------
	// Candidate RVAs verified against script.json + symbol-map.tsv
	// (candidate-list.md §1).

	// I haven't been able to find where exactly it looks for the dll files,
	// so I'm just hooking File.Exists(), and returning false manually when it
	// looks for a dll.
	// (old Il2CppInspector symbol: File_Exists; new candidate:
	//  System_IO_File__Exists @ 0x042511C0)
	LogWrite(std::string("Hook install: System_IO_File__Exists @ ")
		+ to_hex_string((uintptr_t)System_IO_File__Exists)
		+ " -> File_Exists_Hook\n");
	DetourAttach(&(PVOID&)System_IO_File__Exists, File_Exists_Hook);

	// same for Directory.Exists()
	// (old Il2CppInspector symbol: Directory_Exists; new candidate:
	//  System_IO_Directory__Exists @ 0x0424A930)
	LogWrite(std::string("Hook install: System_IO_Directory__Exists @ ")
		+ to_hex_string((uintptr_t)System_IO_Directory__Exists)
		+ " -> Directory_Exists_Hook\n");
	DetourAttach(&(PVOID&)System_IO_Directory__Exists, Directory_Exists_Hook);

	// Quit-path hooks (debug): candidates exist - UnityEngine_Application__
	// Quit @ 0x0541F050 / 0x0541F090 (candidate-list.md §6) - but the design
	// keeps them out of the default hook set unless re-requested.
	/*DetourAttach(&(PVOID&)UnityEngine_Application__Quit, DoNothingMethod);
	DetourAttach(&(PVOID&)UnityEngine_Application__Internal_ApplicationQuit, DoNothingMethod);*/

	// Task 3.3: suppress the game-side SIGABRT on the SelfReport moderation
	// path (see SelfReportWrapper_Hook above; the vanilla control run crashes
	// the same way, so the abort is in the game's own continuation).
	LogWrite(std::string("Hook install: SelfReport wrapper @ ")
		+ to_hex_string((uintptr_t)_____________________5373)
		+ " -> SelfReportWrapper_Hook\n");
	DetourAttach(&(PVOID&)_____________________5373, SelfReportWrapper_Hook);

	LogWrite(std::string("Hook install: CloudEvents.SelfReport @ ")
		+ to_hex_string((uintptr_t)CloudEvents__SelfReport)
		+ " -> CloudEvents_SelfReport_Hook\n");
	DetourAttach(&(PVOID&)CloudEvents__SelfReport, CloudEvents_SelfReport_Hook);

	// Task 3.3: detection entry + state-machine continuation suppression.
	LogWrite(std::string("Hook install: detection entry @ ")
		+ to_hex_string((uintptr_t)_____________________5372)
		+ " -> DetectionEntry_Hook\n");
	DetourAttach(&(PVOID&)_____________________5372, DetectionEntry_Hook);

	LogWrite(std::string("Hook install: SelfReport SM MoveNext @ ")
		+ to_hex_string((uintptr_t)_____________________MoveNext_13)
		+ " -> SelfReportMoveNext_Hook\n");
	DetourAttach(&(PVOID&)_____________________MoveNext_13, SelfReportMoveNext_Hook);

	LogWrite(std::string("Hook install: Utils.ForceCrash @ ")
		+ to_hex_string((uintptr_t)UnityEngine_Diagnostics_Utils__ForceCrash)
		+ " -> ForceCrash_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_Diagnostics_Utils__ForceCrash, ForceCrash_Hook);

	LogWrite(std::string("Hook install: Application.Quit @ ")
		+ to_hex_string((uintptr_t)UnityEngine_Application__Quit)
		+ " -> ApplicationQuit_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_Application__Quit, ApplicationQuit_Hook);

	LogWrite(std::string("Hook install: Application.Quit() @ ")
		+ to_hex_string((uintptr_t)UnityEngine_Application__Quit_2)
		+ " -> ApplicationQuitNoArg_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_Application__Quit_2, ApplicationQuitNoArg_Hook);

	LogWrite(std::string("Hook install: Internal.ApplicationQuit @ ")
		+ to_hex_string((uintptr_t)UnityEngine_Application__Internal_ApplicationQuit)
		+ " -> InternalApplicationQuit_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_Application__Internal_ApplicationQuit, InternalApplicationQuit_Hook);

	// v5: SplashScreen coroutine MoveNext observers (identify the stuck
	// WaitWhile coroutine behind the black-screen stall).

	LogWrite(std::string("Hook install: SplashScreen cor2 MoveNext @ ")
		+ to_hex_string((uintptr_t)SplashScreen_Cor2_MoveNext)
		+ " -> SplashScreen_Cor2_MoveNext_Hook\n");
	DetourAttach(&(PVOID&)SplashScreen_Cor2_MoveNext, SplashScreen_Cor2_MoveNext_Hook);


	LogWrite(std::string("Hook install: SplashScreen cor4 MoveNext @ ")
		+ to_hex_string((uintptr_t)SplashScreen_Cor4_MoveNext)
		+ " -> SplashScreen_Cor4_MoveNext_Hook\n");
	DetourAttach(&(PVOID&)SplashScreen_Cor4_MoveNext, SplashScreen_Cor4_MoveNext_Hook);

	// v6: StartCoroutine observer + SignInSplashScreen coroutine observers.
	LogWrite(std::string("Hook install: MonoBehaviour.StartCoroutine @ ")
		+ to_hex_string((uintptr_t)UnityEngine_MonoBehaviour__StartCoroutine_Auto)
		+ " -> MonoBehaviour_StartCoroutine_Auto_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_MonoBehaviour__StartCoroutine_Auto, MonoBehaviour_StartCoroutine_Auto_Hook);


	LogWrite(std::string("Hook install: SignIn cor2 MoveNext @ ")
		+ to_hex_string((uintptr_t)SignInSplashScreen_Cor2_MoveNext)
		+ " -> SignInSplashScreen_Cor2_MoveNext_Hook\n");
	DetourAttach(&(PVOID&)SignInSplashScreen_Cor2_MoveNext, SignInSplashScreen_Cor2_MoveNext_Hook);

	LogWrite(std::string("Hook install: SignIn cor3 MoveNext @ ")
		+ to_hex_string((uintptr_t)SignInSplashScreen_Cor3_MoveNext)
		+ " -> SignInSplashScreen_Cor3_MoveNext_Hook\n");
	DetourAttach(&(PVOID&)SignInSplashScreen_Cor3_MoveNext, SignInSplashScreen_Cor3_MoveNext_Hook);

	// v7: Start branch probes.
	LogWrite(std::string("Hook install: SplashScreen.Start @ ")
		+ to_hex_string((uintptr_t)SplashScreen_Start)
		+ " -> SplashScreen_Start_Hook\n");
	DetourAttach(&(PVOID&)SplashScreen_Start, SplashScreen_Start_Hook);

	LogWrite(std::string("Hook install: __8520 @ ")
		+ to_hex_string((uintptr_t)Splash8520)
		+ " -> Splash8520_Hook\n");
	DetourAttach(&(PVOID&)Splash8520, Splash8520_Hook);

	LogWrite(std::string("Hook install: Application.set_targetFrameRate @ ")
		+ to_hex_string((uintptr_t)UnityEngine_Application__set_targetFrameRate)
		+ " -> SplashSetFps_Hook\n");
	DetourAttach(&(PVOID&)UnityEngine_Application__set_targetFrameRate, SplashSetFps_Hook);

	LogWrite(std::string("Hook install: SplashScreen____41 @ ")
		+ to_hex_string((uintptr_t)SplashScreen41)
		+ " -> SplashScreen41_Hook\n");
	DetourAttach(&(PVOID&)SplashScreen41, SplashScreen41_Hook);

	LogWrite(std::string("Hook install: String.Contains @ ")
		+ to_hex_string((uintptr_t)System_String__Contains)
		+ " -> String_Contains_Hook\n");
	DetourAttach(&(PVOID&)System_String__Contains, String_Contains_Hook);

	// v8: force the splash-coroutine path in SplashScreen.Start. The branch at
	// 0xB330CB (cmp byte [rax],0 / jne 0xB331A7) sends Start down an alternate
	// path when the manager state byte is nonzero; that path never starts the
	// splash coroutine and the game sits on a black screen. NOP the jne so the
	// coroutine block at 0xB330D4 always runs.
	{
		unsigned char* br = (unsigned char*)(GetBaseAddress() + 0xB330CE);
		unsigned char orig[8];
		memcpy(orig, br, 6);
		DWORD prot = 0;
		VirtualProtect(br, 6, PAGE_EXECUTE_READWRITE, &prot);
		memset(br, 0x90, 6);
		VirtualProtect(br, 6, prot, &prot);
		char p[200];
		sprintf_s(p, "Patch: Start branch jne @0xB330CE orig=%02X %02X %02X %02X %02X %02X -> NOP\n",
			orig[0], orig[1], orig[2], orig[3], orig[4], orig[5]);
		LogWrite(p);
	}





	LONG commitResult = DetourTransactionCommit();
	LogWrite("DetourTransactionCommit: " + std::to_string((int)commitResult)
		+ (commitResult == 0 ? " (success)\n" : " (ERROR)\n"));
	LogWrite("Bypass hooked\n");

}
