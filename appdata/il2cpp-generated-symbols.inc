// appdata/il2cpp-generated-symbols.inc - GENERATED FILE; DO NOT EDIT.
// Regenerate with: python tooling\convert.py
// Raw DO_APP_FUNC lines (script.json order). No include guard: the
// file is re-included on demand with DO_APP_FUNC defined (extern
// declarations in il2cpp-appdata.h; assignments in il2cpp-init.cpp).

DO_APP_FUNC(0x01BE2C30, System_Threading_Tasks_Task_o*, CloudEvents__SelfReport, (System_String_o* detection, const MethodInfo* method));
DO_APP_FUNC(0x01DFB280, void, _____________________MoveNext_13, (____________________28_o __this, const MethodInfo* method));
DO_APP_FUNC(0x00A9C770, void, _____________________5372, (const MethodInfo* method));
DO_APP_FUNC(0x01DFC7A0, System_Threading_Tasks_Task_o*, _____________________5373, (System_String_o* _________, const MethodInfo* method));
DO_APP_FUNC(0x041663E0, int32_t, System_String__Compare, (System_String_o* strA, System_String_o* strB, const MethodInfo* method));
DO_APP_FUNC(0x04166AE0, int32_t, System_String__Compare_2, (System_String_o* strA, System_String_o* strB, bool ignoreCase, const MethodInfo* method));
DO_APP_FUNC(0x04166DF0, int32_t, System_String__Compare_3, (System_String_o* strA, System_String_o* strB, int32_t comparisonType, const MethodInfo* method));
DO_APP_FUNC(0x04167250, int32_t, System_String__Compare_4, (System_String_o* strA, System_String_o* strB, System_Globalization_CultureInfo_o* culture, int32_t options, const MethodInfo* method));
DO_APP_FUNC(0x04167190, int32_t, System_String__Compare_5, (System_String_o* strA, System_String_o* strB, bool ignoreCase, System_Globalization_CultureInfo_o* culture, const MethodInfo* method));
DO_APP_FUNC(0x04167310, int32_t, System_String__Compare_6, (System_String_o* strA, int32_t indexA, System_String_o* strB, int32_t indexB, int32_t length, const MethodInfo* method));
DO_APP_FUNC(0x04166C90, int32_t, System_String__Compare_7, (System_String_o* strA, int32_t indexA, System_String_o* strB, int32_t indexB, int32_t length, bool ignoreCase, const MethodInfo* method));
DO_APP_FUNC(0x04167470, int32_t, System_String__Compare_8, (System_String_o* strA, int32_t indexA, System_String_o* strB, int32_t indexB, int32_t length, bool ignoreCase, System_Globalization_CultureInfo_o* culture, const MethodInfo* method));
DO_APP_FUNC(0x04166AF0, int32_t, System_String__Compare_9, (System_String_o* strA, int32_t indexA, System_String_o* strB, int32_t indexB, int32_t length, System_Globalization_CultureInfo_o* culture, int32_t options, const MethodInfo* method));
DO_APP_FUNC(0x04166600, int32_t, System_String__Compare_10, (System_String_o* strA, int32_t indexA, System_String_o* strB, int32_t indexB, int32_t length, int32_t comparisonType, const MethodInfo* method));
DO_APP_FUNC(0x041686E0, bool, System_String__Contains, (System_String_o* __this, System_String_o* value, const MethodInfo* method));
DO_APP_FUNC(0x042A02F0, System_String_array*, System_Environment__GetCommandLineArgs, (const MethodInfo* method));
DO_APP_FUNC(0x040734F0, System_Threading_Tasks_Task_o*, System_Threading_Tasks_Task__get_CompletedTask, (const MethodInfo* method));
DO_APP_FUNC(0x041F33C0, bool, System_IO_Directory__Exists, (System_String_o* path, const MethodInfo* method));
DO_APP_FUNC(0x041F37D0, System_String_array*, System_IO_Directory__GetFiles, (System_String_o* path, const MethodInfo* method));
DO_APP_FUNC(0x041F36F0, System_String_array*, System_IO_Directory__GetFiles_2, (System_String_o* path, System_String_o* searchPattern, const MethodInfo* method));
DO_APP_FUNC(0x041F38C0, System_String_array*, System_IO_Directory__GetFiles_3, (System_String_o* path, System_String_o* searchPattern, int32_t searchOption, const MethodInfo* method));
DO_APP_FUNC(0x041F3AA0, System_String_array*, System_IO_Directory__GetFiles_4, (System_String_o* path, System_String_o* searchPattern, System_IO_EnumerationOptions_o* enumerationOptions, const MethodInfo* method));
DO_APP_FUNC(0x041F9C50, bool, System_IO_File__Exists, (System_String_o* path, const MethodInfo* method));
DO_APP_FUNC(0x05369440, void, UnityEngine_Application__Quit, (int32_t exitCode, const MethodInfo* method));
DO_APP_FUNC(0x05369480, void, UnityEngine_Application__Quit_2, (const MethodInfo* method));
DO_APP_FUNC(0x0536B060, void, UnityEngine_Application__set_targetFrameRate, (int32_t value, const MethodInfo* method));
DO_APP_FUNC(0x05368C70, void, UnityEngine_Application__Internal_ApplicationQuit, (const MethodInfo* method));
DO_APP_FUNC(0x053D87C0, UnityEngine_Coroutine_o*, UnityEngine_MonoBehaviour__StartCoroutine_Auto, (UnityEngine_MonoBehaviour_o* __this, System_Collections_IEnumerator_o* routine, const MethodInfo* method));
DO_APP_FUNC(0x0541D240, void, UnityEngine_Diagnostics_Utils__ForceCrash, (int32_t crashCategory, const MethodInfo* method));

// Manual additions for game build 27442193 (lost on regeneration; re-resolve via tooling\output\dump.cs):
//   SplashScreen::Start, static-bool gate (Splash8520), post-coroutine hook (SplashScreen41),
//   four coroutine MoveNext probes, and the native il2cpp_class_get_name export.
DO_APP_FUNC(0x004A26C0, const char*, il2cpp_class_get_name, (void* klass));
DO_APP_FUNC(0x00B33040, void, SplashScreen_Start, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x0155E150, bool, Splash8520, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x00B35D60, void, SplashScreen41, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x00B4DF60, void, SplashScreen_Cor2_MoveNext, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x00B4CFB0, void, SplashScreen_Cor4_MoveNext, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x00B32D30, void, SignInSplashScreen_Cor2_MoveNext, (void* __this, const MethodInfo* method));
DO_APP_FUNC(0x00B4D200, void, SignInSplashScreen_Cor3_MoveNext, (void* __this, const MethodInfo* method));

// 29 symbols emitted (of 444444 in the dump).