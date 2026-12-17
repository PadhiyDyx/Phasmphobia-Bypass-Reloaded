// winhttp.dll proxy support (see winhttp-proxy.h). Standalone translation
// unit (no PCH): plain Windows headers only.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "winhttp-proxy.h"

// Pass-through signatures. The real types (HINTERNET, WIN_HTTP_PROXY_OPTIONS,
// WIN_HTTP_PROXY_INFO) are pointer-identical to these, so no winhttp.h is
// needed; the arguments are forwarded unchanged.
//
// The first four are what UnityPlayer.dll statically imports. vivoxsdk.dll
// (dependency of the VivoxNative voice plugin) statically imports nine
// WINHTTP functions: two of the four above (WinHttpOpen, WinHttpCloseHandle)
// plus the seven more below. Without those seven, deploying this proxy as
// winhttp.dll makes the loader fail vivoxsdk.dll with "The specified procedure
// could not be found" (the app directory takes precedence over System32 for
// implicit imports), which fails the VivoxNative plugin.
typedef HANDLE(WINAPI* PFN_WinHttpOpen)(LPCWSTR, DWORD, DWORD, LPCWSTR, DWORD);
typedef BOOL(WINAPI* PFN_WinHttpGetIEProxyConfigForCurrentUser)(LPVOID);
typedef BOOL(WINAPI* PFN_WinHttpGetProxyForUrl)(HANDLE, LPCWSTR, LPVOID, LPVOID);
typedef BOOL(WINAPI* PFN_WinHttpCloseHandle)(HANDLE);
typedef HANDLE(WINAPI* PFN_WinHttpConnect)(HANDLE, LPCWSTR, WORD, DWORD);
typedef BOOL(WINAPI* PFN_WinHttpSetOption)(HANDLE, DWORD, LPVOID, DWORD);
typedef HANDLE(WINAPI* PFN_WinHttpOpenRequest)(HANDLE, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR,
	LPCWSTR*, DWORD);
typedef BOOL(WINAPI* PFN_WinHttpSendRequest)(HANDLE, LPCWSTR, DWORD, LPVOID, DWORD, DWORD,
	DWORD_PTR);
typedef BOOL(WINAPI* PFN_WinHttpReceiveResponse)(HANDLE, LPVOID);
typedef BOOL(WINAPI* PFN_WinHttpQueryHeaders)(HANDLE, DWORD, LPCWSTR, LPVOID, LPDWORD, LPDWORD);
typedef BOOL(WINAPI* PFN_WinHttpReadData)(HANDLE, LPVOID, DWORD, LPDWORD);

static HMODULE s_realWinHttp = NULL;
static PFN_WinHttpOpen s_WinHttpOpen = NULL;
static PFN_WinHttpGetIEProxyConfigForCurrentUser s_WinHttpGetIEProxyConfigForCurrentUser = NULL;
static PFN_WinHttpGetProxyForUrl s_WinHttpGetProxyForUrl = NULL;
static PFN_WinHttpCloseHandle s_WinHttpCloseHandle = NULL;
static PFN_WinHttpConnect s_WinHttpConnect = NULL;
static PFN_WinHttpSetOption s_WinHttpSetOption = NULL;
static PFN_WinHttpOpenRequest s_WinHttpOpenRequest = NULL;
static PFN_WinHttpSendRequest s_WinHttpSendRequest = NULL;
static PFN_WinHttpReceiveResponse s_WinHttpReceiveResponse = NULL;
static PFN_WinHttpQueryHeaders s_WinHttpQueryHeaders = NULL;
static PFN_WinHttpReadData s_WinHttpReadData = NULL;

void InitWinHttpProxy()
{
	if (s_realWinHttp != NULL)
		return;

	// Full path: a plain name lookup would find this proxy itself when the
	// DLL is deployed as winhttp.dll.
	s_realWinHttp = LoadLibraryW(L"C:\\Windows\\System32\\winhttp.dll");
	if (s_realWinHttp == NULL)
		return;

	s_WinHttpOpen = (PFN_WinHttpOpen)GetProcAddress(s_realWinHttp, "WinHttpOpen");
	s_WinHttpGetIEProxyConfigForCurrentUser =
		(PFN_WinHttpGetIEProxyConfigForCurrentUser)GetProcAddress(s_realWinHttp, "WinHttpGetIEProxyConfigForCurrentUser");
	s_WinHttpGetProxyForUrl =
		(PFN_WinHttpGetProxyForUrl)GetProcAddress(s_realWinHttp, "WinHttpGetProxyForUrl");
	s_WinHttpCloseHandle =
		(PFN_WinHttpCloseHandle)GetProcAddress(s_realWinHttp, "WinHttpCloseHandle");
	s_WinHttpConnect = (PFN_WinHttpConnect)GetProcAddress(s_realWinHttp, "WinHttpConnect");
	s_WinHttpSetOption = (PFN_WinHttpSetOption)GetProcAddress(s_realWinHttp, "WinHttpSetOption");
	s_WinHttpOpenRequest = (PFN_WinHttpOpenRequest)GetProcAddress(s_realWinHttp, "WinHttpOpenRequest");
	s_WinHttpSendRequest = (PFN_WinHttpSendRequest)GetProcAddress(s_realWinHttp, "WinHttpSendRequest");
	s_WinHttpReceiveResponse =
		(PFN_WinHttpReceiveResponse)GetProcAddress(s_realWinHttp, "WinHttpReceiveResponse");
	s_WinHttpQueryHeaders =
		(PFN_WinHttpQueryHeaders)GetProcAddress(s_realWinHttp, "WinHttpQueryHeaders");
	s_WinHttpReadData = (PFN_WinHttpReadData)GetProcAddress(s_realWinHttp, "WinHttpReadData");
}

extern "C"
{
	__declspec(dllexport) HANDLE WINAPI WinHttpOpen(LPCWSTR pwszUserAgent, DWORD dwAccessType,
		DWORD dwNameSpace, LPCWSTR lpszProxyName, DWORD dwCallbackFlags)
	{
		return s_WinHttpOpen != NULL
			? s_WinHttpOpen(pwszUserAgent, dwAccessType, dwNameSpace, lpszProxyName, dwCallbackFlags)
			: (HANDLE)NULL;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpGetIEProxyConfigForCurrentUser(LPVOID pProxyConfig)
	{
		return s_WinHttpGetIEProxyConfigForCurrentUser != NULL
			? s_WinHttpGetIEProxyConfigForCurrentUser(pProxyConfig)
			: FALSE;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpGetProxyForUrl(HANDLE hSession, LPCWSTR lpszUrl,
		LPVOID pProxyOptions, LPVOID pProxyInfo)
	{
		return s_WinHttpGetProxyForUrl != NULL
			? s_WinHttpGetProxyForUrl(hSession, lpszUrl, pProxyOptions, pProxyInfo)
			: FALSE;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpCloseHandle(HANDLE hHandle)
	{
		return s_WinHttpCloseHandle != NULL
			? s_WinHttpCloseHandle(hHandle)
			: FALSE;
	}

	__declspec(dllexport) HANDLE WINAPI WinHttpConnect(HANDLE hSession, LPCWSTR pwszServerName,
		WORD nServerPort, DWORD dwReserved)
	{
		return s_WinHttpConnect != NULL
			? s_WinHttpConnect(hSession, pwszServerName, nServerPort, dwReserved)
			: (HANDLE)NULL;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpSetOption(HANDLE hInternet, DWORD dwOption,
		LPVOID lpBuffer, DWORD dwBufferLength)
	{
		return s_WinHttpSetOption != NULL
			? s_WinHttpSetOption(hInternet, dwOption, lpBuffer, dwBufferLength)
			: FALSE;
	}

	__declspec(dllexport) HANDLE WINAPI WinHttpOpenRequest(HANDLE hConnect, LPCWSTR pwszVerb,
		LPCWSTR pwszObjectName, LPCWSTR pwszVersion, LPCWSTR pwszReferrer,
		LPCWSTR* ppwszAcceptTypes, DWORD dwFlags)
	{
		return s_WinHttpOpenRequest != NULL
			? s_WinHttpOpenRequest(hConnect, pwszVerb, pwszObjectName, pwszVersion,
				pwszReferrer, ppwszAcceptTypes, dwFlags)
			: (HANDLE)NULL;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpSendRequest(HANDLE hRequest, LPCWSTR lpszHeaders,
		DWORD dwHeadersLength, LPVOID lpOptional, DWORD dwOptionalLength,
		DWORD dwTotalLength, DWORD_PTR dwContext)
	{
		return s_WinHttpSendRequest != NULL
			? s_WinHttpSendRequest(hRequest, lpszHeaders, dwHeadersLength, lpOptional,
				dwOptionalLength, dwTotalLength, dwContext)
			: FALSE;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpReceiveResponse(HANDLE hRequest, LPVOID lpReserved)
	{
		return s_WinHttpReceiveResponse != NULL
			? s_WinHttpReceiveResponse(hRequest, lpReserved)
			: FALSE;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpQueryHeaders(HANDLE hRequest, DWORD dwInfoLevel,
		LPCWSTR pwszName, LPVOID lpBuffer, LPDWORD lpdwBufferLength, LPDWORD lpdwIndex)
	{
		return s_WinHttpQueryHeaders != NULL
			? s_WinHttpQueryHeaders(hRequest, dwInfoLevel, pwszName, lpBuffer,
				lpdwBufferLength, lpdwIndex)
			: FALSE;
	}

	__declspec(dllexport) BOOL WINAPI WinHttpReadData(HANDLE hRequest, LPVOID lpBuffer,
		DWORD dwNumberOfBytesToRead, LPDWORD lpdwNumberOfBytesRead)
	{
		return s_WinHttpReadData != NULL
			? s_WinHttpReadData(hRequest, lpBuffer, dwNumberOfBytesToRead, lpdwNumberOfBytesRead)
			: FALSE;
	}
}
