
// JiYuKillerVirus.cpp : 定义 DLL 应用程序的导出函数。
//

#include "stdafx.h"
#include "JiYuTrainerHooks.h"
#include "resource.h"
#include "StringHlp.h"
#include "StringSplit.h"
#include "mhook-lib/mhook.h"
#include <list>
#include <string>
#include <time.h>
#include <stdio.h>
#include <Shlwapi.h>
#include <ShellAPI.h>
#include <CommCtrl.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <TlHelp32.h>

#define TIMER_WATCH_DOG_SRV 10011
#define TIMER_AUTO_HIDE 10012
#define TIMER_COUNTDOWN_TICK 10013
#define TIMER_LIGNT_DELAY1 10014
#define TIMER_LIGNT_DELAY2 10015

#define DirectorySeparatorChar L'\\'
#define AltDirectorySeparatorChar  L'/'
#define VolumeSeparatorChar  L':'

#define IDC_SW_STATUS_FAKEFULL 20001
#define IDC_SW_STATUS_LOCKED 20002
#define IDC_SW_STATUS_MAIN 20003
#define IDC_SW_STATUS_MAIN_OUT 20004
#define IDC_SW_STATUS_MAIN_FLASH 20005
#define IDC_SW_STATUS_RB_FLASH 20006
#define IDC_SW_STATUS_RB 20007
#define IDC_SW_STATUS_RB_FAIL 20008
#define IDC_SW_STATUS_RB_FAIL_FLASH 20009
#define IDC_SW_STATUS_RB_FLASH_FAST 20010

#define IDM_TOPMOST 25600
#define IDM_FULL 25601
#define IDM_HELP_GB 25602
#define IDM_CLOSE_GB 25603
#define IDM_HELP_GB2 25604

#define INVALID_HHOOK_MOUSE 0x0001
#define INVALID_HHOOK_KEYBOARD 0x0002

// ============================================================================
// [Lenovo] 联想适配常量
// 上游 JiYuTrainer 面向极域；以下是联想目标特有的类名、模块内偏移与守护周期。
// 数值与改造前完全一致。
// ============================================================================
#define LTS_RENDER_WND_CLASS L"MultiRenderWindowClass"	// 广播渲染窗口类名
#define LTS_HOOKLIB_HHOOK_OFFSET 0x1A1B4				// HookLib.dll 中 g_hHook 的偏移（逆向所得，随版本变化）
#define LTS_PERIODIC_FIX_MS 1200						// 周期性修复定时器间隔
#define LTS_WIN_GUARD_MS 400							// 窗口守护定时器间隔

using namespace std;

extern HINSTANCE hInst;

WNDPROC jiYuWndProc;
WNDPROC jiYuTDDeskWndProc;
list<HWND>  jiYuWnds;
list<HWND>  jiYuWndCanSize;
HWND jiYuGBWnd = NULL;
HWND jiYuGBDeskRdWnd = NULL;
HWND jiYuGBToolWnd = NULL;
int jiYuGBToolHeight = 0;

enum jiYuVersions {
	jiYuVersionsAuto,
	jiYuVersions40,
	jiYuVersions402016HH,
};
jiYuVersions jiYuVersion = jiYuVersionsAuto;

HWND hWndMsgCenter = NULL;
HWND hListBoxStatus = NULL;

HWND desktopWindow, fakeDesktopWindow;
HWND mainWindow;

HMENU hMenuGb = NULL;
HMENU hMenuGbP;
HANDLE hThreadMain = NULL;
LRESULT hWndOpConformRs = 0;
LRESULT hWndOutOfControlConformRs = 0;
INT screenWidth, screenHeight;
bool outlineEndJiy = false;
HWND hWndOpConformNoBtn = NULL;
bool bandAllRunOp = false, allowNextRunOp = false, allowAllRunOp  = false, ProhibitKillProcess = false, ProhibitCloseWindow = false;
bool allowMonitor = false, allowControl = false, allowGbTop = false, fakeFull = false, gbFullManual = false,
doNotShowVirusWindow = true, forceDisableWatchDog = false;
bool isLocked = false, gbCurrentIsTop = false, isGbFounded = false;
std::list<std::wstring> runOPWhiteList;
bool forceKill = false;
int wdCount = 0;
WCHAR mainIniPath[MAX_PATH];
WCHAR mainFullPath[MAX_PATH];
WCHAR mainDir[MAX_PATH];
WCHAR currOpCfPath[MAX_PATH];
WCHAR currOpCfPararm[MAX_PATH];
HWND gbWindow = NULL;
DWORD currentPid = 0;

fnTDAjustCreateInstance faTDAjustCreateInstance = NULL;

fnUnLockLocalInput UnLockLocalInput = NULL;
fnSetWindowPos raSetWindowPos = NULL;
fnMoveWindow raMoveWindow = NULL;
fnSetForegroundWindow raSetForegroundWindow = NULL;
fnBringWindowToTop faBringWindowToTop = NULL;
fnDeviceIoControl raDeviceIoControl = NULL;
fnCreateFileA faCreateFileA = NULL;
fnCreateFileW faCreateFileW = NULL;
fnSetWindowsHookExA faSetWindowsHookExA = NULL;
fnSetWindowsHookExA faSetWindowsHookExW = NULL;
fnDeferWindowPos faDeferWindowPos = NULL;
fnSendInput faSendInput = NULL;
fnmouse_event famouse_event = NULL;
fnChangeDisplaySettingsW faChangeDisplaySettingsW = NULL;
fnTDDeskCreateInstance faTDDeskCreateInstance = NULL;
fnSetWindowLongA faSetWindowLongA = NULL;
fnSetWindowLongW faSetWindowLongW = NULL;
fnShowWindow faShowWindow = NULL;
fnExitWindowsEx faExitWindowsEx = NULL;
fnShellExecuteW faShellExecuteW = NULL;
fnShellExecuteExW faShellExecuteExW = NULL;
fnCreateProcessA faCreateProcessA = NULL;
fnCreateProcessW faCreateProcessW = NULL;
fnDwmEnableComposition faDwmEnableComposition = NULL;
fnWinExec faWinExec = NULL;
fnCallNextHookEx faCallNextHookEx = NULL;
fnGetDesktopWindow faGetDesktopWindow = NULL;
fnGetWindowDC faGetWindowDC = NULL;
fnEncodeToJPEGBuffer faEncodeToJPEGBuffer = NULL;
fnGetForegroundWindow faGetForegroundWindow = NULL;
fnCreateDCW faCreateDCW = NULL;
fnEnableMenuItem faEnableMenuItem = NULL;
fnSetClassLongA faSetClassLongA = NULL;
fnSetClassLongW faSetClassLongW = NULL;
fnUnhookWindowsHookEx faUnhookWindowsHookEx = NULL;
fnPostMessageW  faPostMessageW = NULL;
fnSendMessageW faSendMessageW = NULL;
fnTerminateProcess faTerminateProcess = NULL;
fnFilterConnectCommunicationPort faFilterConnectCommunicationPort = NULL;


bool loaded = false;

HHOOK g_hhook = NULL;

HMODULE hLibTDMaster;
HWND vMainWndFromMsg = NULL;

BOOL hk1 = 0, hk2 = 0, hk3 = 0, hk4 = 0,
hk5 = 0, hk6 = 0, hk7 = 0, hk8 = 0,
hk9 = 0, hk10 = 0, hk11 = 0, hk12 = 0,
hk13 = 0, hk14 = 0, hk15 = 0, hk16 = 0,
hk17 = 0, hk18 = 0, hk19 = 0, hk20 = 0,
hk21 = 0, hk22 = 0, hk23 = 0, hk24 = 0,
hk25 = 0, hk26 = 0, hk27 = 0, hk28 = 0,
hk29 = 0, hk30 = 0, hk31 = 0, hk32 = 0,
hk33 = 0, hk34 = 0, hk35 = 0, hk36 = 0,
hk37 = 0, hk38 = 0, hk39 = 0, hk40 = 0;

void VUnloadAll() {

	if (loaded)
	{
		VCloseMsgCenter();
		VCloseFuckDrivers();
		jiYuWnds.clear();
		jiYuWndCanSize.clear();
		runOPWhiteList.clear();
		if (hMenuGb) DestroyMenu(hMenuGb);
		VUnInstallHooks();
		loaded = false;
		FreeLibrary(hInst);
	}
}
void VLoad()
{
	VParamInit();

	//Get main mod name
	WCHAR mainModName[MAX_PATH];
	GetModuleFileName(NULL, mainModName, MAX_PATH);

	std::wstring path(mainModName);

	int lastQ = path.find_last_of(L'\\');
	std::wstring name = path.substr(lastQ + 1, path.length() - lastQ - 1);

	if (name == L"Student.exe" || name == L"MultiRender.exe" || name == L"Multi.exe") {

		hLibTDMaster = GetModuleHandle(NULL);   //LibTDMaster check bypassed for Lenovo target
		if (hLibTDMaster == NULL) {
			//这不是联想, 混入了什么奇怪的东西？

			WCHAR buf[32];
			swprintf_s(buf, L"hkb:wtf:%d", GetCurrentProcessId());
			VSendMessageBack(buf, hWndMsgCenter);
			VUnloadAll();
			FreeLibrary(hInst);//卸载本体
		}

		//This is target, run virus

		GetModuleFileName(hInst, mainModName, MAX_PATH);
		path = std::wstring(mainModName);
		lastQ = path.find_last_of(L'\\');
		name = path.substr(lastQ + 1, path.length() - lastQ - 1);

		if (name == L"LibTDAjust.dll") { //Current is virus stub dll , load real and alloc
			VLoadRealVirus();
			VRunMain();
		}
		else if (name == L"LtsTrainerHooks.dll") {//Current is virus main dll
			VRunMain();
		}
	}
	else if (name == L"ltstrainer.exe") {
		VLoadMainProtect();
	}
	else if (name == L"MasterHelper.exe") {
		//MasterHelper.exe 搞一些事情
		VInstallHooks(VirusModeMaster);
	}
	else if (name == L"ProcHelper64.exe") {
		//ProcHelper64.exe 搞一些事情
		VInstallHooks(VirusModeMaster);
	}

	loaded = true;
}
bool allowLockDeviceOnce = false;
bool VUnlockTargetInput() {
	HMODULE hLockKbd = GetModuleHandleW(L"LockKeyboard.dll");
	if (!hLockKbd) hLockKbd = LoadLibraryW(L"LockKeyboard.dll");
	if (!hLockKbd) return false;
	typedef int(__cdecl *fnEnableKeyboard)(void);
	fnEnableKeyboard f = (fnEnableKeyboard)GetProcAddress(hLockKbd, "EnableKeyboard");
	if (!f) return false;
	allowLockDeviceOnce = true;
	f();
	allowLockDeviceOnce = false;
	VOutPutStatus(L"[V] call LockKeyboard.dll!EnableKeyboard to unlock input. ");
	return true;
}
#define TIMER_PERIODIC_FIX 0x7F01
#define TIMER_WIN_GUARD 0x7F02
#include <tlhelp32.h>
static void VLowerAscii(WCHAR* s) {
	for (int i = 0; s[i]; i++) if (s[i] >= L'A' && s[i] <= L'Z') s[i] = (WCHAR)(s[i] + 32);
}
static DWORD VFindPidByKeyword(LPCWSTR kw) {
	DWORD found = 0;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (snap == INVALID_HANDLE_VALUE) return 0;
	PROCESSENTRY32W pe; pe.dwSize = sizeof(PROCESSENTRY32W);
	if (Process32FirstW(snap, &pe)) {
		do {
			WCHAR low[260];
			wcscpy_s(low, 260, pe.szExeFile);
			VLowerAscii(low);
			if (wcsstr(low, kw)) { found = pe.th32ProcessID; break; }
		} while (Process32NextW(snap, &pe));
	}
	CloseHandle(snap);
	return found;
}
static int VCallKbdExport(LPCSTR name) {
	HMODULE h = GetModuleHandleW(L"LockKeyboard.dll");
	if (!h) h = LoadLibraryW(L"LockKeyboard.dll");
	if (!h) return -1;
	typedef int(__cdecl *fnKbd)(void);
	fnKbd f = (fnKbd)GetProcAddress(h, name);
	if (!f) return -1;
	allowLockDeviceOnce = true;
	int r = f();
	allowLockDeviceOnce = false;
	return r;
}
static bool VIsBlackWindow(HWND hWnd) {
	RECT r;
	if (!GetWindowRect(hWnd, &r)) return false;
	int w = r.right - r.left, hg = r.bottom - r.top;
	if (w < screenWidth * 2 / 5 || hg < screenHeight * 2 / 5) return false;
	HDC dc = GetDC(hWnd);
	if (!dc) return false;
	COLORREF p[5];
	p[0] = GetPixel(dc, r.left + w / 5, r.top + hg / 5);
	p[1] = GetPixel(dc, r.left + w / 2, r.top + hg / 5);
	p[2] = GetPixel(dc, r.left + w / 2, r.top + hg / 2);
	p[3] = GetPixel(dc, r.left + w / 5, r.top + hg * 4 / 5);
	p[4] = GetPixel(dc, r.left + w * 4 / 5, r.top + hg * 4 / 5);
	ReleaseDC(hWnd, dc);
	for (int i = 0; i < 5; i++) {
		if (p[i] == CLR_INVALID) return false;
		if (GetRValue(p[i]) > 24 || GetGValue(p[i]) > 24 || GetBValue(p[i]) > 24) return false;
	}
	return true;
}
static DWORD gBlackPids[3];
static int gHidCount = 0;
static BOOL CALLBACK VHideBlackWndProc(HWND hWnd, LPARAM lParam) {
	if (!IsWindowVisible(hWnd)) return TRUE;
	WCHAR cls[64];
	cls[0] = 0;
	GetClassNameW(hWnd, cls, 64);
	if (StringHlp::StrEqualW(cls, L"#32770")) return TRUE;
	DWORD pid = 0;
	GetWindowThreadProcessId(hWnd, &pid);
	bool isBlackProc = (gBlackPids[0] > 4 && gBlackPids[0] == pid);
	bool isDmt = StringHlp::StrEqualW(cls, L"DMTWnd");
	if (!isBlackProc && !isDmt) return TRUE;
	ShowWindow(hWnd, SW_HIDE);
	gHidCount++;
	return TRUE;
}
static void VKillByName(LPCWSTR kw, int* pKilled) {
	DWORD pid = VFindPidByKeyword(kw);
	if (pid <= 4) return;
	HANDLE h = OpenProcess(PROCESS_TERMINATE, FALSE, pid);
	if (!h) return;
	if (TerminateProcess(h, 0) && pKilled) (*pKilled)++;
	CloseHandle(h);
}
bool VHideBlackScreenWindows() {
	gBlackPids[0] = VFindPidByKeyword(L"blacks");
	gHidCount = 0;
	EnumWindows(VHideBlackWndProc, 0);
	return gHidCount != 0;
}
// ============================================================================
// [Lenovo] 键鼠解锁（HookLib）
// 联想用 HookLib.dll 安装底层鼠标钩子：先调用其导出 Lock(0)，再清掉模块内的 g_hHook 并结束其锁线程。
// ============================================================================
static void VCallHookLibUnlock()
{
	HMODULE h = GetModuleHandleW(L"HookLib.dll");
	if (!h) h = LoadLibraryW(L"HookLib.dll");
	if (!h) return;
	typedef int(__cdecl *fnLock)(int);
	fnLock f = (fnLock)GetProcAddress(h, "Lock");
	if (!f) return;
	DWORD esp0 = 0;
	__asm { mov esp0, esp }
	f(0);
	__asm { mov esp, esp0 }
}
typedef LONG(NTAPI* fnNtQIT)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static void VQuitHookLibThreads()
{
	HMODULE hLib = GetModuleHandleW(L"HookLib.dll");
	if (!hLib) return;
	DWORD_PTR base = (DWORD_PTR)hLib;
	MEMORY_BASIC_INFORMATION mbi;
	ZeroMemory(&mbi, sizeof(mbi));
	if (!VirtualQuery(hLib, &mbi, sizeof(mbi))) return;
	DWORD_PTR end = base + (DWORD_PTR)mbi.RegionSize;
	fnNtQIT pNt = (fnNtQIT)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQueryInformationThread");
	if (!pNt) return;
	HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
	if (snap == INVALID_HANDLE_VALUE) return;
	THREADENTRY32 te;
	te.dwSize = sizeof(te);
	if (Thread32First(snap, &te)) {
		do {
			if (te.th32OwnerProcessID != GetCurrentProcessId()) continue;
			HANDLE h = OpenThread(THREAD_QUERY_INFORMATION, FALSE, te.th32ThreadID);
			if (!h) h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID);
			if (!h) continue;
			ULONG_PTR addr = 0;
			ULONG ret = 0;
			LONG st = pNt(h, 9, &addr, sizeof(addr), &ret);
			CloseHandle(h);
			if (st >= 0 && addr >= base && addr < end) {
				PostThreadMessageW(te.th32ThreadID, WM_QUIT, 0, 0);
				VOutPutStatus(L"[V] HookLib lock thread quit requested");
			}
		} while (Thread32Next(snap, &te));
	}
	CloseHandle(snap);
}
static void VUnhookMouseInProc()
{
	HMODULE hLib = GetModuleHandleW(L"HookLib.dll");
	if (!hLib) return;
	HHOOK* pHook = (HHOOK*)((BYTE*)hLib + LTS_HOOKLIB_HHOOK_OFFSET);
	MEMORY_BASIC_INFORMATION mbi;
	ZeroMemory(&mbi, sizeof(mbi));
	if (!VirtualQuery(pHook, &mbi, sizeof(mbi))) return;
	if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return;
	HHOOK hk = NULL;
	memcpy(&hk, pHook, sizeof(HHOOK));
	if (hk) {
		UnhookWindowsHookEx(hk);
		DWORD oldProt = 0;
		if (VirtualProtect(pHook, sizeof(HHOOK), PAGE_READWRITE, &oldProt)) {
			*pHook = NULL;
			VirtualProtect(pHook, sizeof(HHOOK), oldProt, &oldProt);
		}
		VOutPutStatus(L"[V] HookLib g_hHook unhooked");
	}
	ClipCursor(NULL);
}
void VEnsureRenderWindows();
void VPeriodicFix() {
	static int lastR = 999;
	int r = VCallKbdExport("EnableKeyboard");
	if (r == 0) {
		VCallKbdExport("DisableKeyboard");
		r = VCallKbdExport("EnableKeyboard");
	}
	if (r != lastR) {
		WCHAR b[96];
		swprintf_s(b, L"[V] EnableKeyboard ret=%d", r);
		VOutPutStatus(b);
		lastR = r;
	}
	int killed = 0;
	VCallHookLibUnlock();
	VKillByName(L"pdelkeyb", &killed);
	VKillByName(L"devicecontrol", &killed);
	VKillByName(L"magnify", &killed);
	VKillByName(L"blacks", &killed);
	static int lastKilled = 0;
	if (killed != lastKilled) {
		WCHAR b2[96];
		swprintf_s(b2, L"[V] helper processes killed: %d", killed);
		VOutPutStatus(b2);
		lastKilled = killed;
	}
	VUnhookMouseInProc();
	VQuitHookLibThreads();
	VEnsureRenderWindows();
	if (VHideBlackScreenWindows())
		VOutPutStatus(L"[V] periodic fix: hid black-screen overlay. ");
}DWORD WINAPI VUnlockThread(LPVOID) {
	for (int i = 0; i < 5; i++) {
		Sleep(600);
		VUnlockTargetInput();
	}
	return 0;
}

void VRunMain() {
	desktopWindow = GetDesktopWindow();

	VCreateMsgCenter();
	VOpenFuckDrivers();
	VInstallHooks(VirusModeHook);
	CreateThread(NULL, 0, VUnlockThread, NULL, 0, NULL);
	VSendMessageBack(L"hkb:succ", hWndMsgCenter);
}
void VLoadRealVirus() {
	if (_waccess_s(L"LibTDAjust.dll.bak.dll", 0) == 0)
	{
		HMODULE hrealTDAjust = LoadLibrary(L"LibTDAjust.dll.bak.dll");
		if (!hrealTDAjust) {
			MessageBox(0, L"!hrealTDAjust ", L"ERROR!", MB_ICONERROR);
			ExitProcess(0);
		}
		faTDAjustCreateInstance = (fnTDAjustCreateInstance)GetProcAddress(hrealTDAjust, "TDAjustCreateInstance");
		if (!faTDAjustCreateInstance) {
			MessageBox(0, L"!faTDAjustCreateInstance", L"ERROR!", MB_ICONERROR);
			ExitProcess(0);
		}
	}
	else {
		MessageBox(0, L"!LibTDAjust.dll.bak.dll", L"ERROR!", MB_ICONERROR);
		ExitProcess(0);
		
	}
}
void VLoadMainProtect() {

}

DWORD WINAPI VMsgCenterRunThread(LPVOID lpThreadParameter) {

	fakeDesktopWindow = CreateDialog(hInst, MAKEINTRESOURCE(IDD_FAKEDESKTOP), desktopWindow, FakeDesktopWndProc);
	hWndMsgCenter = CreateDialog(hInst, MAKEINTRESOURCE(IDD_MSGCT), desktopWindow, MainWndProc);
	ShowWindow(hWndMsgCenter, SW_SHOW);
	UpdateWindow(hWndMsgCenter);
	ShowWindow(fakeDesktopWindow, SW_SHOW);
	UpdateWindow(fakeDesktopWindow);

	hListBoxStatus = GetDlgItem(hWndMsgCenter, IDC_STATUS_LIST);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	hThreadMain = NULL;
	return 0;
}

void VParamInit() {
	screenWidth = GetSystemMetrics(SM_CXSCREEN);
	screenHeight = GetSystemMetrics(SM_CYSCREEN);
	currentPid = GetCurrentProcessId();

	//创建广播的右键菜单

	HBITMAP hIconExit = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_EXIT));
	HBITMAP hIconHelp = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_HELP));

	hMenuGb = CreatePopupMenu();
	AppendMenu(hMenuGb, MF_STRING , IDM_HELP_GB, L"JiYuTrainer 添加的菜单");
	AppendMenu(hMenuGb, MF_STRING, IDM_HELP_GB2, L"JiYuTrainer 帮助");
	AppendMenu(hMenuGb, MF_SEPARATOR, 0, NULL);
	AppendMenu(hMenuGb, MF_STRING, IDM_FULL, L"广播窗口全屏");
	AppendMenu(hMenuGb, MF_STRING, IDM_TOPMOST, L"广播窗口置顶");
	AppendMenu(hMenuGb, MF_SEPARATOR, 0, NULL);
	AppendMenu(hMenuGb, MF_STRING, IDM_CLOSE_GB, L"关闭广播窗口");

	SetMenuItemBitmaps(hMenuGb, IDM_CLOSE_GB, MF_BITMAP, hIconExit, hIconExit);
	SetMenuItemBitmaps(hMenuGb, IDM_HELP_GB2, MF_BITMAP, hIconHelp, hIconHelp);
}
void VInitSettings()
{
	WCHAR w[32];
	GetPrivateProfileString(L"JTSettings", L"AutoForceKill", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) forceKill = true;
	else forceKill = false;
	GetPrivateProfileString(L"JTSettings", L"AllowAllRunOp", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowAllRunOp = true;
	else allowAllRunOp = false;
	GetPrivateProfileString(L"JTSettings", L"BandAllRunOp", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) bandAllRunOp = false;
	else bandAllRunOp = true;
	GetPrivateProfileString(L"JTSettings", L"ProhibitKillProcess", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) ProhibitKillProcess = false;
	else ProhibitKillProcess = true;
	GetPrivateProfileString(L"JTSettings", L"ProhibitCloseWindow", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) ProhibitCloseWindow = false;
	else ProhibitCloseWindow = true;
	
	GetPrivateProfileString(L"JTSettings", L"DoNotShowVirusWindow", L"TRUE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) doNotShowVirusWindow = false;
	else doNotShowVirusWindow = true;

	GetPrivateProfileString(L"JTSettings", L"ForceDisableWatchDog", L"FALSE", w, 32, mainIniPath);
	if (!StrEqual(w, L"TRUE") && !StrEqual(w, L"true") && !StrEqual(w, L"1")) forceDisableWatchDog = false;
	else forceDisableWatchDog = true;

	GetPrivateProfileString(L"JTSettings", L"AllowGbTop", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowGbTop = true;
	else allowGbTop = false;

	GetPrivateProfileString(L"JTSettings", L"AllowMonitor", L"TRUE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowMonitor = true;
	else allowMonitor = false;
	GetPrivateProfileString(L"JTSettings", L"AllowControl", L"FALSE", w, 32, mainIniPath);
	if (StrEqual(w, L"TRUE") || StrEqual(w, L"true") || StrEqual(w, L"1")) allowControl = true;
	else allowControl = false;
}
void VLaterInit()
{
	if (PathFileExists(mainIniPath)) 
	{
		VInitSettings();
		VLoadOpWhiteList();
	}
}
void VCreateMsgCenter() {
	hThreadMain = CreateThread(NULL, NULL, VMsgCenterRunThread, NULL, NULL, NULL);
}
void VCloseMsgCenter() {
	DestroyWindow(hWndMsgCenter);
	if (hThreadMain) {
		TerminateThread(hThreadMain, 0);
		hThreadMain = NULL;
	}
}
void VHandleMsg(LPWSTR buff) {
	wstring act(buff);
	vector<wstring> arr;
	SplitString(act, arr, L":");
	if (arr.size() >= 2) {
		if (arr[0] == L"hw")  VHookWindow(arr[1].c_str());
		else if (arr[0] == L"hwf") VHookFWindow(arr[1].c_str());
		else if (arr[0] == L"sh") {
			HWND hWnd = (HWND)_wtol(arr[1].c_str());
			if (IsWindow(hWnd)) mainWindow = hWnd;
			VOutPutStatus(L"[S] %s", buff);
		}
		else if (arr[0] == L"ss") VBoom();
		else if (arr[0] == L"ss2") {
			PostQuitMessage(0);
			ExitProcess(0);
		}
		else if (arr[0] == L"hk") {
			VOutPutStatus(L"[V] %s", buff);
			if (arr[1] == L"ckstat") {
				if(jiYuVersion == jiYuVersionsAuto) VGetStudentainVersion();
				VUnHookKeyBoard();
				VSendMessageBack(L"hkb:succ", hWndMsgCenter);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN, NULL);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
			else if (arr[1] == L"ckend") VManualQuit();
			else if (arr[1] == L"path" && arr.size() >= 4) {
				wcscpy_s(mainFullPath, arr[2].c_str());
				wcscat_s(mainFullPath, L":");
				wcscat_s(mainFullPath, arr[3].c_str());
			}
			else if (arr[1] == L"inipath" && arr.size() >= 4) {
				wcscpy_s(mainIniPath, arr[2].c_str());
				wcscat_s(mainIniPath, L":");
				wcscat_s(mainIniPath, arr[3].c_str());
				VLaterInit();
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
			else if (arr[1] == L"mhwnd" && arr.size() >= 3) {
			vMainWndFromMsg = (HWND)_wtol(arr[2].c_str());
			VOutPutStatus(L"[V] main window hwnd from msg : 0x%08x", vMainWndFromMsg);
		}
		else if (arr[1] == L"reset") {
				VInitSettings();
				VSendMessageBack(L"hkb:succ", hWndMsgCenter);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FAIL_FLASH, 0);
			}
			else if (arr[1] == L"fkfull" && arr.size() >= 3) {
				fakeFull = arr[2] == L"true";
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_FAKEFULL, NULL);
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH, 0);
			}
		}
		else if (arr[0] == L"ukt") {
			VOutPutStatus(L"[T] %s", buff);
			if (UnLockLocalInput) { UnLockLocalInput(); VSendMessageBack(L"ukt:succ", hWndMsgCenter); }
			else VSendMessageBack(VUnlockTargetInput() ? L"ukt:succ" : L"ukt:fail", hWndMsgCenter);
		}
		else if (arr[0] == L"test") {
			VOutPutStatus(L"[T] %s", buff);
			VShowOpConfirmDialog(L"test", L"test");
			VSendMessageBack(L"vback:test virus", hWndMsgCenter);
		}
		else if (arr[0] == L"test2") {
			if (arr[1] == L"f") {
				VOutPutStatus(L"test2 > f");
				SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN_FLASH, NULL);
			}
			//WCHAR str[300]; swprintf_s(str, L"vback:hk29 %s  faavcodec_encode_video : 0x%08X", hk29 ? L"TRUE" : L"FALSE", faavcodec_encode_video);
			//VSendMessageBack(str, hWndMsgCenter);
		}
	}
}
void VOutPutStatus(const wchar_t* str, ...) {
	time_t time_log = time(NULL);
	struct tm tm_log;
	localtime_s(&tm_log, &time_log);
	va_list arg;
	va_start(arg, str);
	wstring format1 = FormatString(L"[%02d:%02d:%02d] %s", tm_log.tm_hour, tm_log.tm_min, tm_log.tm_sec, str);
	wstring out = FormatString(format1.c_str(), arg);
	SendMessage(hListBoxStatus, LB_ADDSTRING, 0, (LPARAM)out.c_str());
	SendMessage(hListBoxStatus, LB_SETTOPINDEX, ListBox_GetCount(hListBoxStatus) - 1, 0);
	va_end(arg);
}
bool VWindowClassIsGb(HWND hWnd) {
	WCHAR cls[128];
	if (!GetClassNameW(hWnd, cls, 128)) return false;
	return StringHlp::StrEqualW(cls, LTS_RENDER_WND_CLASS);
}
bool VWindowTextIsGb(const wchar_t* text) {
	return StringHlp::StrContainsW(text, L"广播", nullptr) || StringHlp::StrContainsW(text, L"演示", nullptr)
		|| StringHlp::StrContainsW(text, L"共享", nullptr) || StringHlp::StrEqualW(text, L"屏幕演播室窗口")
		|| StringHlp::StrContainsW(text, L"共享屏幕", nullptr)
		|| StringHlp::StrContainsW(text, L"教师演示", nullptr) || StringHlp::StrContainsW(text, L"窗口广播", nullptr);
}

void VHookFWindow(const wchar_t* hWndStr) {
	HWND hWnd = (HWND)_wtol(hWndStr);
	if (IsWindow(hWnd)) {
		//GuangBo window fix
		if (hWnd != jiYuGBWnd) {
			WCHAR text[50];
			GetWindowText(hWnd, text, 50);
			if (VWindowTextIsGb(text) || VWindowClassIsGb(hWnd)) {
				VFixGuangBoWindow(hWnd);
				jiYuGBWnd = hWnd;
			}
		}
		if (!VIsInIllegalWindows(hWnd)) {
			jiYuWnds.push_back(hWnd);
		}
	}
}
void VHookWindow(const wchar_t* hWndStr) {
	HWND hWnd = (HWND)_wtol(hWndStr);
	if (IsWindow(hWnd)) {
		//GuangBo window fix
		if (hWnd != jiYuGBWnd) {
			WCHAR text[50];
			GetWindowText(hWnd, text, 50);
			if (VWindowTextIsGb(text) || VWindowClassIsGb(hWnd)) {
				VFixGuangBoWindow(hWnd);
				jiYuGBWnd = hWnd;
			}
		}
		//
		if (!VIsInIllegalWindows(hWnd)) {
			jiYuWnds.push_back(hWnd);
			//jiYuWndCanSize.push_back(hWnd);
		}
	}
}
void VFixGuangBoWindow(HWND hWnd)
{
	if (gbWindow != hWnd) {
		gbWindow = hWnd;
		VOutPutStatus(L"[H] Guang Bo Window : %d", hWnd);
	}
	//WNDPROC 接管
	WNDPROC oldWndProc = (WNDPROC)GetWindowLong(hWnd, GWL_WNDPROC);
	if (oldWndProc != (WNDPROC)JiYuWndProc) {
		jiYuWndProc = (WNDPROC)oldWndProc;
		SetWindowLong(hWnd, GWL_WNDPROC, (LONG)JiYuWndProc);
		VOutPutStatus(L"[J] Hooked hWnd %d (0x%08x) WNDPROC", hWnd, hWnd);
		SendMessage(hWnd, WM_SHOWWINDOW, TRUE, FALSE);
	}
	LONG style = GetWindowLong(hWnd, GWL_STYLE);
	if ((style & WS_OVERLAPPEDWINDOW) != WS_OVERLAPPEDWINDOW)
		style |= WS_OVERLAPPEDWINDOW;
	if ((style & WS_SYSMENU) != WS_SYSMENU)
		style |= WS_SYSMENU;
	SetWindowLong(hWnd, GWL_STYLE, style);
	//增加菜单
	GetSystemMenu(gbWindow, TRUE);
	HMENU hMenu = GetSystemMenu(gbWindow, FALSE);
	AppendMenu(hMenu, MF_SEPARATOR, MF_SEPARATOR, L"");
	AppendMenu(hMenu, MF_STRING, IDM_FULL, L"广播窗口全屏");
	AppendMenu(hMenu, MF_STRING, IDM_TOPMOST, L"广播窗口置顶");

	LONG oldLong = GetWindowLong(gbWindow, GWL_EXSTYLE);
	if ((oldLong & WS_EX_TOPMOST) == WS_EX_TOPMOST) {
		CheckMenuItem(hMenu, IDM_TOPMOST, MF_CHECKED);
		CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_CHECKED);
		gbCurrentIsTop = true;
	}
	else {
		CheckMenuItem(hMenu, IDM_TOPMOST, MF_UNCHECKED);
		CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_UNCHECKED);
		gbCurrentIsTop = false;
	}
	if (gbFullManual) {
		CheckMenuItem(hMenu, IDM_FULL, MF_CHECKED);
		CheckMenuItem(hMenuGb, IDM_FULL, MF_CHECKED);
	}
	else {
		CheckMenuItem(hMenu, IDM_FULL, MF_UNCHECKED);
		CheckMenuItem(hMenuGb, IDM_FULL, MF_UNCHECKED);
	}

	//类属性
	LONG oldWndClsLong = GetClassLong(gbWindow, GCL_STYLE);
	oldWndClsLong ^= CS_NOCLOSE;
	SetClassLong(gbWindow, GCL_STYLE, oldWndClsLong);

	isGbFounded = true;
}
// ============================================================================
// [Lenovo] 广播渲染窗口窗口化
// 联想用 MultiRenderWindowClass 窗口承载广播画面，这里去掉全屏样式并还原为可移动窗口。
// ============================================================================
static void VWindowizeRenderWindow(HWND hWnd)
{
	if (!IsWindow(hWnd) || gbFullManual) return;
	LONG style = GetWindowLongW(hWnd, GWL_STYLE);
	LONG ex = GetWindowLongW(hWnd, GWL_EXSTYLE);
	bool styleBad = (style & WS_CAPTION) == 0 || (style & WS_THICKFRAME) == 0 || (style & WS_CHILD) != 0;
	bool topBad = (ex & WS_EX_TOPMOST) != 0 && !allowGbTop;
	RECT wr;
	if (!GetWindowRect(hWnd, &wr)) return;
	HMONITOR mon = MonitorFromWindow(hWnd, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	if (!GetMonitorInfoW(mon, &mi)) return;
	const RECT& m = mi.rcMonitor;
	bool full = abs(wr.left - m.left) <= 2 && abs(wr.top - m.top) <= 2 &&
		abs((wr.right - wr.left) - (m.right - m.left)) <= 2 &&
		abs((wr.bottom - wr.top) - (m.bottom - m.top)) <= 2;
	if (!styleBad && !topBad && !full) return;

	if (GetParent(hWnd)) SetParent(hWnd, NULL);
	LONG ns = style;
	ns &= ~(WS_POPUP | WS_CHILD | WS_MAXIMIZE);
	ns |= WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_CLIPCHILDREN;
	LONG ne = ex & ~(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
	if (allowGbTop) ne |= WS_EX_TOPMOST;
	else ne &= ~WS_EX_TOPMOST;
	if (faSetWindowLongW) {
		if (ns != style) faSetWindowLongW(hWnd, GWL_STYLE, ns);
		if (ne != ex) faSetWindowLongW(hWnd, GWL_EXSTYLE, ne);
	}
	else {
		if (ns != style) SetWindowLongW(hWnd, GWL_STYLE, ns);
		if (ne != ex) SetWindowLongW(hWnd, GWL_EXSTYLE, ne);
	}

	if (!full) {
		if (raSetWindowPos) raSetWindowPos(hWnd, allowGbTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
			SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOSENDCHANGING);
		return;
	}
	if (IsZoomed(hWnd)) ShowWindow(hWnd, SW_RESTORE);
	int monW = m.right - m.left;
	int monH = m.bottom - m.top;
	if (monW <= 0 || monH <= 0) return;
	int wantW = monW * 3 / 4;
	int wantH = monH * 3 / 4;
	RECT cr;
	cr.left = 0; cr.top = 0; cr.right = wantW; cr.bottom = wantH;
	AdjustWindowRectEx(&cr, ns, FALSE, ne);
	int w = cr.right - cr.left;
	int h = cr.bottom - cr.top;
	RECT wa = mi.rcWork;
	int maxW = (wa.right - wa.left) * 92 / 100;
	int maxH = (wa.bottom - wa.top) * 92 / 100;
	if (w > maxW && w > 0) { h = h * maxW / w; w = maxW; }
	if (h > maxH && h > 0) { w = w * maxH / h; h = maxH; }
	int x = wa.left + ((wa.right - wa.left) - w) / 2;
	int y = wa.top + ((wa.bottom - wa.top) - h) / 2;
	if (raSetWindowPos)
		raSetWindowPos(hWnd, allowGbTop ? HWND_TOPMOST : HWND_NOTOPMOST, x, y, w, h,
			SWP_FRAMECHANGED | SWP_SHOWWINDOW | SWP_NOACTIVATE | SWP_NOSENDCHANGING);
	if (!GetPropW(hWnd, L"ltsWndized")) {
		SetPropW(hWnd, L"ltsWndized", (HANDLE)1);
		VOutPutStatus(L"[J] render window windowized 0x%08x", hWnd);
	}
}
static BOOL CALLBACK VEnumRenderWndProc(HWND hWnd, LPARAM lParam)
{
	DWORD pid = 0;
	GetWindowThreadProcessId(hWnd, &pid);
	if (pid != GetCurrentProcessId()) return TRUE;
	WCHAR cls[64];
	if (!GetClassNameW(hWnd, cls, 64)) return TRUE;
	if (!StringHlp::StrEqualW(cls, LTS_RENDER_WND_CLASS)) return TRUE;
	WNDPROC oldProc = (WNDPROC)GetWindowLongW(hWnd, GWL_WNDPROC);
	if (oldProc != (WNDPROC)JiYuWndProc) {
		VFixGuangBoWindow(hWnd);
		VOutPutStatus(L"[J] render window subclassed 0x%08x", hWnd);
	}
	VWindowizeRenderWindow(hWnd);
	return TRUE;
}
void VEnsureRenderWindows()
{
	EnumWindows(VEnumRenderWndProc, 0);
}
bool VIsInIllegalWindows(HWND hWnd) {
	list<HWND>::iterator testiterator;
	for (testiterator = jiYuWnds.begin(); testiterator != jiYuWnds.end(); testiterator++)
	{
		if ((*testiterator) == hWnd)
			return true;
	}
	return false;
}
bool VIsInIllegalCanSizeWindows(HWND hWnd) {
	list<HWND>::iterator testiterator;
	for (testiterator = jiYuWndCanSize.begin(); testiterator != jiYuWndCanSize.end(); testiterator++)
	{
		if ((*testiterator) == hWnd)
			return true;
	}
	return false;
}
bool VIsInIllegalWindowMessage(UINT msg) {
	return msg == WM_CLOSE || msg == WM_DESTROY;
}
void VBoom() {

	PostQuitMessage(0);
	ExitProcess(0);

	/*
	CHAR*P = 0;
	*P = 0;
	*/
}
static bool VIsVendorProcess(LPCWSTR lowStr)
{
	if (!lowStr) return false;
	static const WCHAR* kVendor[] = {
		L"multirender.exe", L"multiwindowsrender.exe", L"multi.exe",
		L"screensender.exe", L"audiorender.exe", L"audiosender.exe",
		L"filetransferclient.exe", L"screenpen.exe", L"screenrecord.exe",
		L"shareddesktop.exe", L"audioorvideobroadcast.exe", L"videomultistream.exe",
		L"mmcftpserver.exe", L"student.exe", L"processprotect.exe",
		L"loader.exe", L"startup.exe", nullptr
	};
	for (int i = 0; kVendor[i]; i++) {
		if (StringHlp::StrContainsW(lowStr, kVendor[i], NULL)) return true;
	}
	return false;
}
static bool VLaunchMainProgram()
{
	WCHAR dllPath[MAX_PATH];
	if (!GetModuleFileNameW(hInst, dllPath, MAX_PATH)) return false;
	WCHAR dirPath[MAX_PATH];
	wcscpy_s(dirPath, MAX_PATH, dllPath);
	PathRemoveFileSpec(dirPath);
	WCHAR exePath[MAX_PATH];
	wcscpy_s(exePath, MAX_PATH, dirPath);
	PathAppendW(exePath, L"LtsTrainer.exe");
	if (_waccess_s(exePath, 0) != 0) {
		if (!StrEmepty(mainFullPath) && _waccess_s(mainFullPath, 0) == 0)
			wcscpy_s(exePath, MAX_PATH, mainFullPath);
		else
			return false;
	}
	for (int i = 0; i < 3; i++) {
		STARTUPINFOW si;
		PROCESS_INFORMATION pi;
		ZeroMemory(&si, sizeof(si));
		ZeroMemory(&pi, sizeof(pi));
		si.cb = sizeof(si);
		si.lpDesktop = (LPWSTR)L"winsta0\\default";
		WCHAR cmd[MAX_PATH * 2];
		swprintf_s(cmd, MAX_PATH * 2, L"\"%s\"", exePath);
		if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, 0, NULL, dirPath, &si, &pi)) {
			CloseHandle(pi.hThread);
			CloseHandle(pi.hProcess);
			return true;
		}
		SHELLEXECUTEINFOW sei;
		ZeroMemory(&sei, sizeof(sei));
		sei.cbSize = sizeof(sei);
		sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_FLAG_NO_UI;
		sei.lpVerb = L"runas";
		sei.lpFile = exePath;
		sei.lpDirectory = dirPath;
		sei.nShow = SW_SHOWNORMAL;
		if (ShellExecuteExW(&sei)) { if (sei.hProcess) CloseHandle(sei.hProcess); return true; }
		Sleep(600);
	}
	return false;
}
void VSendMessageBack(LPCWSTR buff, HWND hDlg) {
	HWND receiveWindow = vMainWndFromMsg;
	if (!receiveWindow || !IsWindow(receiveWindow)) receiveWindow = FindWindow(L"LtsTrainerWindow", NULL);
	if (!receiveWindow) receiveWindow = FindWindow(NULL, L"LtsTrainer Main Window");
	if (receiveWindow) {
		COPYDATASTRUCT copyData = { 0 };
		copyData.lpData = (PVOID)buff;
		copyData.cbData = sizeof(WCHAR) * (wcslen(buff) + 1);
		SendMessageTimeout(receiveWindow, WM_COPYDATA, (WPARAM)hDlg, (LPARAM)&copyData, SMTO_NORMAL, 500, 0);
		SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FLASH_FAST, 0);
	}
	else if(!outlineEndJiy) {
		SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_MAIN_OUT, NULL);
		SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_RB_FAIL, 0);
		outlineEndJiy = true;
		if (forceKill) {
			if (_waccess_s(mainFullPath, 0) == 0)
				VLaunchMainProgram();
			VBoom();
		}
		else {
			VShowOutOfControlDlg();
			if (hWndOutOfControlConformRs == IDC_KILL) {
				PostQuitMessage(0);
				ExitProcess(0);
			}
			else if (hWndOutOfControlConformRs != IDCANCEL)
			{
				if (VLaunchMainProgram()) outlineEndJiy = false;
			}
		}
	}
}
void VManualQuit()
{
	VCloseFuckDrivers();
	VCloseMsgCenter();
	jiYuWnds.clear();
	loaded = false;
}

bool VIsWindowGbOrHp(HWND hWnd) {
	WCHAR text[50];
	GetWindowText(hWnd, text, 50);
	return VWindowTextIsGb(text) || StrEqual(text, L"BlackScreen Window");
}
bool VIsWindowGb(HWND hWnd) {
	WCHAR text[50]; GetWindowText(hWnd, text, 50);
	return VWindowTextIsGb(text);
}
bool VIsWindowHp(HWND hWnd) {
	WCHAR text[50];
	GetWindowText(hWnd, text, 50);
	return StrEqual(text, L"BlackScreen Window");
}
void VSwitchLockState(bool l) {
	if (isLocked != l) {
		isLocked = l;
		SendMessage(hWndMsgCenter, WM_COMMAND, IDC_SW_STATUS_LOCKED, NULL);
		WCHAR str[32]; swprintf_s(str, L"hkb:jyk:%s", l ? L"1" : L"0");
		VSendMessageBack(str, hWndMsgCenter);
		if (jiYuGBDeskRdWnd) {
			RECT rc, rcTool; GetWindowRect(jiYuGBDeskRdWnd, &rc);
			if (jiYuGBToolWnd) {
				GetClientRect(jiYuGBToolWnd, &rcTool);
				jiYuGBToolHeight = rcTool.bottom - rcTool.top;
			}
			raMoveWindow(jiYuGBDeskRdWnd, 0, isLocked ? 0 : jiYuGBToolHeight,
				rc.right - rc.left, rc.bottom - rc.top - (isLocked ? 0 : jiYuGBToolHeight), TRUE);
		}
	}
}
void VSwitchLockState(HWND hWnd, bool l) {
	if (l) {
		if (!isLocked && VIsWindowGbOrHp(hWnd)) {
			if (VIsWindowGb(hWnd))
				isGbFounded = true;
			VSwitchLockState(l);
		}
	}
	else {
		if (isLocked && VIsWindowGbOrHp(hWnd)) {
			if (VIsWindowGb(hWnd))
				isGbFounded = false;
			VSwitchLockState(l);
		}
	}
}
void VUnHookKeyBoard() {
	//Lenovo: LockKeyboard.dll exports DisableKeyboard / EnableKeyboard
	VUnlockTargetInput();
	VOutPutStatus(L"[V] VUnHookKeyBoard -> LockKeyboard.dll!EnableKeyboard .");
}

void VGetStudentainVersion() 
{
	//Get main mod name
	WCHAR mainModName[MAX_PATH];
	GetModuleFileName(NULL, mainModName, MAX_PATH);
	WCHAR mainModVersion[64];

	VOutPutStatus(L"[V] VGetExeInfo %s ", mainModName);
	//获取联想版本
	if (VGetExeInfo(mainModName, L"ProductVersion", mainModVersion, 64)) {

		VOutPutStatus(L"[V] JiYu Version : %s", mainModVersion);

		if (wcscmp(mainModVersion, L"5.01 Baseline") == 0) {
			jiYuVersion = jiYuVersions::jiYuVersions40;
			VOutPutStatus(L"[V] 当前是：联想 V4 2010 专业版");
		}
		else if (wcscmp(mainModVersion, L"2.07 CMPC") == 0) {
			jiYuVersion = jiYuVersions::jiYuVersions402016HH;
			VOutPutStatus(L"[V] 当前是：联想 V6.0 2016 豪华版");
		}

	}else VOutPutStatus(L"[V] VGetExeInfo err !");

}
BOOL VGetExeInfo(LPWSTR strFilePath, LPCWSTR InfoItem, LPWSTR str, int maxCount)
{
	/*
	CompanyName
	FileDescription
	FileVersion
	InternalName
	LegalCopyright
	OriginalFilename
	ProductName
	ProductVersion
	Comments
	LegalTrademarks
	PrivateBuild
	SpecialBuild
	*/

	TCHAR   szResult[256];
	TCHAR   szGetName[256];
	LPWSTR  lpVersion = { 0 };        // String pointer to Item text
	DWORD   dwVerInfoSize;    // Size of version information block
	DWORD   dwVerHnd = 0;        // An 'ignored' parameter, always '0'
	UINT    uVersionLen;
	BOOL    bRetCode;

	dwVerInfoSize = GetFileVersionInfoSize(strFilePath, &dwVerHnd);
	if (dwVerInfoSize) {
		LPSTR   lpstrVffInfo;
		HANDLE  hMem;
		hMem = GlobalAlloc(GMEM_MOVEABLE, dwVerInfoSize);
		lpstrVffInfo = (LPSTR)GlobalLock(hMem);
		GetFileVersionInfo(strFilePath, dwVerHnd, dwVerInfoSize, lpstrVffInfo);
		lstrcpy(szGetName, L"\\VarFileInfo\\Translation");
		uVersionLen = 0;
		lpVersion = NULL;
		bRetCode = VerQueryValue((LPVOID)lpstrVffInfo,
			szGetName,
			(void **)&lpVersion,
			(UINT *)&uVersionLen);
		if (bRetCode && uVersionLen && lpVersion)
			wsprintf(szResult, L"%04x%04x", (WORD)(*((DWORD *)lpVersion)),
			(WORD)(*((DWORD *)lpVersion) >> 16));
		else lstrcpy(szResult, L"041904b0");
		wsprintf(szGetName, L"\\StringFileInfo\\%s\\", szResult);
		lstrcat(szGetName, InfoItem);
		uVersionLen = 0;
		lpVersion = NULL;
		bRetCode = VerQueryValue((LPVOID)lpstrVffInfo,
			szGetName,
			(void **)&lpVersion,
			(UINT *)&uVersionLen);
		if (bRetCode && uVersionLen && lpVersion) {
			if (str) {
				wcscpy_s(str, maxCount, lpVersion);
				return TRUE;
			}
		}
	}
	return FALSE;
}

INT_PTR CALLBACK VShowOpConfirmWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT lResult = 0;
	switch (message)
	{
	case WM_INITDIALOG: {

		SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));
		SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));

		SetDlgItemText(hDlg, IDC_EDIT_OP_PATH, currOpCfPath);
		SetDlgItemText(hDlg, IDC_EDIT_OP_PARARM, currOpCfPararm);

		SetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA, (LPARAM)30);
		SetTimer(hDlg, TIMER_COUNTDOWN_TICK, 1000, NULL);

		lResult = TRUE;
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_COUNTDOWN_TICK) {
			int w = GetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA);
			if (w > 0) {
				WCHAR str[18]; swprintf_s(str, L"拒绝 (%d)", w); 
				SetWindowLong(GetDlgItem(hDlg, IDNO), GWL_USERDATA, (LPARAM)(w - 1));
				SetDlgItemText(hDlg, IDNO, str);
			}
			else SendMessage(hDlg, WM_COMMAND, IDNO, NULL);
		}
		break;
	}
	case WM_COMMAND: {
		if (wParam == IDYES || wParam == IDNO || wParam == IDCANCEL) { 
			hWndOpConformRs = wParam; 
			lResult = wParam;
			DestroyWindow(hDlg);
		} 
		if (wParam == IDC_CHECK_BANDALL) {
			bandAllRunOp = IsDlgButtonChecked(hDlg, IDC_CHECK_BANDALL);
		}
		if (wParam == IDC_CHECK_ALOW) {
			allowNextRunOp = IsDlgButtonChecked(hDlg, IDC_CHECK_ALOW);
		}
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return lResult;
}
INT_PTR CALLBACK VShowOutOfControlWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	LRESULT lResult = 0;
	switch (message)
	{
	case WM_INITDIALOG: {

		SendMessage(hDlg, WM_SETICON, ICON_SMALL, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));
		SendMessage(hDlg, WM_SETICON, ICON_BIG, (LPARAM)LoadIcon(hInst, MAKEINTRESOURCE(IDI_ICONWARN)));

		SetDlgItemText(hDlg, IDC_EDIT_OP_PATH, currOpCfPath);
		SetDlgItemText(hDlg, IDC_EDIT_OP_PARARM, currOpCfPararm);

		SetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA, (LPARAM)7);
		SetTimer(hDlg, TIMER_COUNTDOWN_TICK, 1000, NULL);

		lResult = TRUE;
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_COUNTDOWN_TICK) {
			int w = GetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA);
			if (w > 0) {
				WCHAR str[18]; swprintf_s(str, L"重启主程序 (%d)", w);
				SetWindowLong(GetDlgItem(hDlg, IDC_RESTART), GWL_USERDATA, (LPARAM)(w - 1));
				SetDlgItemText(hDlg, IDC_RESTART, str);
			}
			else SendMessage(hDlg, WM_COMMAND, IDC_RESTART, NULL);
		}
		break;
	}
	case WM_COMMAND: {
		if (wParam == IDC_RESTART || wParam == IDNO || wParam == IDC_KILL) {
			
			hWndOutOfControlConformRs = wParam;
			lResult = wParam; 
			DestroyWindow(hDlg);
		}
		break;
	}
	case WM_DESTROY: {
		PostQuitMessage(0);
		break;
	}
	}
	return lResult;
}
std::wstring VGetExtension(std::wstring path)
{
	if (path == L"")
		return nullptr;

	size_t length = path.size();
	size_t num = length;
	while (--num >= 0)
	{
		wchar_t c = (path)[num];
		if (c == L'.')
		{
			if (num != length - 1)
			{
				return std::wstring(path.substr(num, length - num));
			}
			return nullptr;
		}
		else if (c == DirectorySeparatorChar || c == AltDirectorySeparatorChar || c == VolumeSeparatorChar)
		{
			break;
		}
	}
	return nullptr;
}
BOOL VShowOutOfControlDlg() {

	hWndOutOfControlConformRs = 0;

	HWND hWnd = CreateDialog(hInst, MAKEINTRESOURCE(IDD_OUTCTL), NULL, VShowOutOfControlWndProc);
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return hWndOutOfControlConformRs == IDYES;
}
BOOL VShowOpConfirmDialog(LPCWSTR file, LPCWSTR pararm) {
	if (file) wcsncpy_s(currOpCfPath, file, MAX_PATH); else wcscpy_s(currOpCfPath, L"");
	if (pararm) wcsncpy_s(currOpCfPararm, pararm, MAX_PATH); else wcscpy_s(currOpCfPararm, L"");

	allowNextRunOp = false;
	hWndOpConformRs = 0;

	HWND hWnd = CreateDialog(hInst, MAKEINTRESOURCE(IDD_OPASK), NULL, VShowOpConfirmWndProc);
	ShowWindow(hWnd, SW_SHOW);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	if (allowNextRunOp) {

		LPCWSTR exePath = NULL;
		if (!StrEmepty(file) && _waccess_s(file, 0) == 0) exePath = file;
		else if (!StrEmepty(pararm) && _waccess_s(pararm, 0) == 0) exePath = pararm;
		else if (!StrEmepty(file)) exePath = file;
		else if (!StrEmepty(pararm)) exePath = pararm;

		VAddOpToWhiteList(exePath);
	}

	return hWndOpConformRs == IDYES;
}	

LRESULT CALLBACK VCBTProc(int nCode, WPARAM wParam, LPARAM lParam) {
	return TRUE;
}

void VLoadOpWhiteList() {
	WCHAR mainWhiteListPath[MAX_PATH];
	wcscpy_s(mainWhiteListPath, mainFullPath);
	PathRemoveFileSpec(mainWhiteListPath);
	wcscat_s(mainWhiteListPath, L"\\JiYuKillerOpWhiteList.txt");

	if (PathFileExists(mainWhiteListPath)) {
		FILE * fp;
		int linenum;
		WCHAR * p, buf[1024];

	   _wfopen_s(&fp, mainWhiteListPath, L"r");
		if (fp == NULL) {
			return;
		}
		
		for (linenum = 1; fgetws(buf, sizeof(buf), fp) != NULL; ++linenum) {
			if ((p = wcschr(buf, L'\n')) == NULL) {
				p = buf + wcslen(buf);
			}
			if (p > buf && p[-1] == L'\r') {
				--p;
			}
			*p = L'\0';
			for (p = buf; *p != L'\0' && isspace((int)*p); ++p) {
				;
			}
			if (*p == L'\0' || *p == L'#') {
				continue;
			}

			VAddOpToWhiteList(p);
		}
		fclose(fp);
	}
}
void VAddOpToWhiteList(const wchar_t* cmd) {
	wstring wcmd = wstring(cmd);
	wcmd = StringHlp::StrLoW(wcmd.data());
	if (!VIsOpInWhiteList(wcmd.c_str()))
		runOPWhiteList.push_back(wcmd);
}
bool VIsOpInWhiteList(const wchar_t* cmd) {
	wstring wcmd = wstring(cmd);
	wcmd = StringHlp::StrLoW(wcmd.data());
	std::list<std::wstring>::iterator iter;
	for (iter = runOPWhiteList.begin(); iter != runOPWhiteList.end(); iter++)
	{
		if ((*iter) == wcmd)
			return true;
	}
	return false;
}

HHOOK WINAPI hkSetWindowsHookExW(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId);
void VInstallHooks(VirusMode mode) {

	//Mhook_SetHook
	HMODULE hUser32 = GetModuleHandle(L"user32.dll");
	HMODULE hKernel32 = GetModuleHandle(L"kernel32.dll");
	HMODULE hShell32 = GetModuleHandle(L"shell32.dll");
	HMODULE hDwmApi = GetModuleHandle(L"dwmapi.dll");
	HMODULE hGdi32 = GetModuleHandle(L"gdi32.dll");
	HMODULE hLibJPEG20 = GetModuleHandle(L"LibJPEG20.dll");
	HMODULE hLibAVCodec52 = GetModuleHandle(L"LibAVCodec52.dll");
	HMODULE hFltLib = GetModuleHandle(L"FltLib.dll");


	raSetWindowPos = (fnSetWindowPos)GetProcAddress(hUser32, "SetWindowPos");
	raMoveWindow = (fnMoveWindow)GetProcAddress(hUser32, "MoveWindow");
	raSetForegroundWindow = (fnSetForegroundWindow)GetProcAddress(hUser32, "SetForegroundWindow");
	faSetWindowsHookExA = (fnSetWindowsHookExA)GetProcAddress(hUser32, "SetWindowsHookExA");
	faSetWindowsHookExW = (fnSetWindowsHookExA)GetProcAddress(hUser32, "SetWindowsHookExW");
	faDeferWindowPos = (fnDeferWindowPos)GetProcAddress(hUser32, "DeferWindowPos");
	faBringWindowToTop = (fnBringWindowToTop)GetProcAddress(hUser32, "BringWindowToTop");
	faSendInput = (fnSendInput)GetProcAddress(hUser32, "SendInput");
	faChangeDisplaySettingsW = (fnChangeDisplaySettingsW)GetProcAddress(hUser32, "ChangeDisplaySettingsW");
	famouse_event = (fnmouse_event)GetProcAddress(hUser32, "mouse_event");
	faSetWindowLongA = (fnSetWindowLongA)GetProcAddress(hUser32, "SetWindowLongA");
	faSetWindowLongW = (fnSetWindowLongW)GetProcAddress(hUser32, "SetWindowLongW");
	faShowWindow = (fnShowWindow)GetProcAddress(hUser32, "ShowWindow");
	faCallNextHookEx = (fnCallNextHookEx)GetProcAddress(hUser32, "CallNextHookEx");
	faUnhookWindowsHookEx = (fnUnhookWindowsHookEx)GetProcAddress(hUser32, "UnhookWindowsHookEx");
	faGetDesktopWindow = (fnGetDesktopWindow)GetProcAddress(hUser32, "GetDesktopWindow");
	faGetWindowDC = (fnGetWindowDC)GetProcAddress(hUser32, "GetDesktopWindow");
	faGetForegroundWindow = (fnGetForegroundWindow)GetProcAddress(hUser32, "GetForegroundWindow");
	faEnableMenuItem = (fnEnableMenuItem)GetProcAddress(hUser32, "EnableMenuItem");
	faSetClassLongA = (fnSetClassLongA)GetProcAddress(hUser32, "SetClassLongA");
	faSetClassLongW = (fnSetClassLongW)GetProcAddress(hUser32, "SetClassLongW");

	faPostMessageW = (fnPostMessageW)GetProcAddress(hUser32, "PostMessageW");
	faSendMessageW = (fnSendMessageW)GetProcAddress(hUser32, "SendMessageW");
	faTerminateProcess = (fnTerminateProcess)GetProcAddress(hKernel32, "TerminateProcess");

	raDeviceIoControl = (fnDeviceIoControl)GetProcAddress(hKernel32, "DeviceIoControl");
	faCreateFileA = (fnCreateFileA)GetProcAddress(hKernel32, "CreateFileA");
	faCreateFileW = (fnCreateFileW)GetProcAddress(hKernel32, "CreateFileW");
	faCreateProcessW = (fnCreateProcessW)GetProcAddress(hKernel32, "CreateProcessW");
	faCreateProcessA = (fnCreateProcessA)GetProcAddress(hKernel32, "CreateProcessA");
	faWinExec = (fnWinExec)GetProcAddress(hKernel32, "WinExec");

	faExitWindowsEx = (fnExitWindowsEx)GetProcAddress(hUser32, "ExitWindowsEx");
	//faShellExecuteW = (fnShellExecuteW)GetProcAddress(hShell32, "ShellExecuteW");
	//faShellExecuteExW = (fnShellExecuteExW)GetProcAddress(hShell32, "ShellExecuteExW");

	faCreateDCW = (fnCreateDCW)GetProcAddress(hGdi32, "CreateDCW");

	if (hDwmApi) faDwmEnableComposition = (fnDwmEnableComposition)GetProcAddress(hDwmApi, "DwmEnableComposition");
	if (hLibJPEG20) faEncodeToJPEGBuffer = (fnEncodeToJPEGBuffer)GetProcAddress(hLibJPEG20, "EncodeToJPEGBuffer");
	if (hFltLib) faFilterConnectCommunicationPort = (fnFilterConnectCommunicationPort)GetProcAddress(hFltLib, "FilterConnectCommunicationPort");

	//HMODULE hTDDesk2 = GetModuleHandle(L"libtddesk2.dll");
	//if (hTDDesk2) {
	//	faTDDeskCreateInstance = (fnTDDeskCreateInstance)GetProcAddress(hTDDesk2, "TDDeskCreateInstance");
	//}

	if (mode == VirusModeHook) {

		//HMODULE hTDMaster = GetModuleHandle(L"libTDMaster.dll");
		//UnHookLocalInput = (fnUnHookLocalInput)GetProcAddress(hTDMaster, "UnHookLocalInput");
		//if (UnHookLocalInput) UnHookLocalInput();

		VOutPutStatus(L"[D] Install hook in mode VirusModeHook");

		hk1 = Mhook_SetHook((PVOID*)&raSetWindowPos, hkSetWindowPos);
		hk2 = Mhook_SetHook((PVOID*)&raMoveWindow, hkMoveWindow);
		hk3 = Mhook_SetHook((PVOID*)&raSetForegroundWindow, hkSetForegroundWindow);
		hk4 = Mhook_SetHook((PVOID*)&faBringWindowToTop, hkBringWindowToTop);
		hk5 = Mhook_SetHook((PVOID*)&raDeviceIoControl, hkDeviceIoControl);
		hk6 = Mhook_SetHook((PVOID*)&faCreateFileA, hkCreateFileA);
		hk7 = Mhook_SetHook((PVOID*)&faCreateFileW, hkCreateFileW);
		hk8 = Mhook_SetHook((PVOID*)&faSetWindowsHookExA, hkSetWindowsHookExA);
		hk20 = Mhook_SetHook((PVOID*)&faSetWindowsHookExW, hkSetWindowsHookExW);
		hk9 = Mhook_SetHook((PVOID*)&faDeferWindowPos, hkDeferWindowPos);
		hk10 = Mhook_SetHook((PVOID*)&faSendInput, hkSendInput);
		hk11 = Mhook_SetHook((PVOID*)&famouse_event, hkmouse_event);

		//if(faTDDeskCreateInstance) 
		//	hk15 = Mhook_SetHook((PVOID*)&faTDDeskCreateInstance, hkTDDeskCreateInstance);

		hk16 = Mhook_SetHook((PVOID*)&faSetWindowLongA, hkSetWindowLongA);
		hk17 = Mhook_SetHook((PVOID*)&faSetWindowLongW, hkSetWindowLongW);
		hk18 = Mhook_SetHook((PVOID*)&faShowWindow, hkShowWindow);
		hk19 = Mhook_SetHook((PVOID*)&faExitWindowsEx, hkExitWindowsEx);

		//hk20 = Mhook_SetHook((PVOID*)&faShellExecuteW, hkShellExecuteW);
		//if(faShellExecuteExW) hk21 = Mhook_SetHook((PVOID*)&faShellExecuteExW, hkShellExecuteExW);

		hk22 = Mhook_SetHook((PVOID*)&faCreateProcessW, hkCreateProcessW);

		if (faDwmEnableComposition) hk23 = Mhook_SetHook((PVOID*)&faDwmEnableComposition, hkDwmEnableComposition);

		hk24 = Mhook_SetHook((PVOID*)&faWinExec, hkWinExec);
		hk25 = Mhook_SetHook((PVOID*)&faCallNextHookEx, hkCallNextHookEx);
		hk26 = Mhook_SetHook((PVOID*)&faGetWindowDC, hkGetWindowDC);
		hk27 = Mhook_SetHook((PVOID*)&faGetDesktopWindow, hkGetDesktopWindow);

		if (faEncodeToJPEGBuffer) hk28 = Mhook_SetHook((PVOID*)&faEncodeToJPEGBuffer, hkEncodeToJPEGBuffer);
		hk29 = Mhook_SetHook((PVOID*)&faUnhookWindowsHookEx, hkUnhookWindowsHookEx);

		hk30 = Mhook_SetHook((PVOID*)&faCreateProcessA, hkCreateProcessA);
		hk31 = Mhook_SetHook((PVOID*)&faGetForegroundWindow, hkGetForegroundWindow);

		hk33 = Mhook_SetHook((PVOID*)&faCreateDCW, hkCreateDCW);
		hk34 = Mhook_SetHook((PVOID*)&faEnableMenuItem, hkEnableMenuItem);

		hk35 = Mhook_SetHook((PVOID*)&faSetClassLongA, hkSetClassLongA);
		hk36 = Mhook_SetHook((PVOID*)&faSetClassLongW, hkSetClassLongW);

		hk37 = Mhook_SetHook((PVOID*)&faPostMessageW, hkPostMessageW);
		hk38 = Mhook_SetHook((PVOID*)&faSendMessageW, hkSendMessageW);
		hk39 = Mhook_SetHook((PVOID*)&faTerminateProcess, hkTerminateProcess);

		if(faFilterConnectCommunicationPort) hk40 = Mhook_SetHook((PVOID*)&faFilterConnectCommunicationPort, hkFilterConnectCommunicationPort);
	}
	if (mode == VirusModeMaster) {

		g_hhook = SetWindowsHookExA(WH_CBT, VCBTProc, hInst, GetCurrentThreadId());
		
		VOutPutStatus(L"[D] Install hook in mode VirusModeMaster");

		hk8 = Mhook_SetHook((PVOID*)&faSetWindowsHookExA, hkSetWindowsHookExA);
		hk20 = Mhook_SetHook((PVOID*)&faSetWindowsHookExW, hkSetWindowsHookExW);
		hk19 = Mhook_SetHook((PVOID*)&faExitWindowsEx, hkExitWindowsEx);
		hk22 = Mhook_SetHook((PVOID*)&faCreateProcessW, hkCreateProcessW);
	}
}
void VUnInstallHooks() {

	if (hk1) Mhook_Unhook((PVOID*)&raSetWindowPos);
	if (hk2) Mhook_Unhook((PVOID*)&raMoveWindow);
	if (hk3) Mhook_Unhook((PVOID*)&raSetForegroundWindow);
	if (hk4) Mhook_Unhook((PVOID*)&faBringWindowToTop);
	if (hk5) Mhook_Unhook((PVOID*)&raDeviceIoControl);
	if (hk6) Mhook_Unhook((PVOID*)&faCreateFileA);
	if (hk7) Mhook_Unhook((PVOID*)&faCreateFileW);
	if (hk8) Mhook_Unhook((PVOID*)&faSetWindowsHookExA);
	if (hk20) Mhook_Unhook((PVOID*)&faSetWindowsHookExW);
	if (hk9) Mhook_Unhook((PVOID*)&faDeferWindowPos);
	if (hk10) Mhook_Unhook((PVOID*)&faSendInput);
	if (hk11) Mhook_Unhook((PVOID*)&famouse_event);
	//if (hk12) Mhook_Unhook((PVOID*)&faChangeDisplaySettingsW);
	//if (hk13) Mhook_Unhook((PVOID*)&faOpenDesktopA);
	//if (hk14) Mhook_Unhook((PVOID*)&faOpenInputDesktop);
	//if (hk15) Mhook_Unhook((PVOID*)&faTDDeskCreateInstance);
	if (hk16) Mhook_Unhook((PVOID*)&faSetWindowLongA);
	if (hk17) Mhook_Unhook((PVOID*)&faSetWindowLongW);
	if (hk18) Mhook_Unhook((PVOID*)&faShowWindow);

	if (hk19) Mhook_Unhook((PVOID*)&faExitWindowsEx);
	if (hk20) Mhook_Unhook((PVOID*)&faShellExecuteW);
	if (hk21) Mhook_Unhook((PVOID*)&faShellExecuteExW);
	if (hk22) Mhook_Unhook((PVOID*)&faCreateProcessW);
	if (hk23) Mhook_Unhook((PVOID*)&faDwmEnableComposition);
	if (hk24) Mhook_Unhook((PVOID*)&faWinExec);
	if (hk25) Mhook_Unhook((PVOID*)&faCallNextHookEx);
	if (hk26) Mhook_Unhook((PVOID*)&faGetWindowDC);
	if (hk27) Mhook_Unhook((PVOID*)&faGetDesktopWindow);
	if (hk28) Mhook_Unhook((PVOID*)&faEncodeToJPEGBuffer);

	if (hk30) Mhook_Unhook((PVOID*)&faCreateProcessA);
	if (hk31) Mhook_Unhook((PVOID*)&faGetForegroundWindow);

	if (hk33) Mhook_Unhook((PVOID*)&faCreateDCW);
	if (hk34) Mhook_Unhook((PVOID*)&faEnableMenuItem);
	if (hk35) Mhook_Unhook((PVOID*)&faSetClassLongA);
	if (hk36) Mhook_Unhook((PVOID*)&faSetClassLongW);
	if (hk37) Mhook_Unhook((PVOID*)&faPostMessageW);
	if (hk38) Mhook_Unhook((PVOID*)&faSendMessageW);
	if (hk39) Mhook_Unhook((PVOID*)&faTerminateProcess);
	if (hk40) Mhook_Unhook((PVOID*)&faFilterConnectCommunicationPort);

	VOutPutStatus(L"[D] UnInstall all hook");

	if (g_hhook) {
		UnhookWindowsHookEx(g_hhook);
		g_hhook = NULL;
	}
}

//Fuck driver devices
HANDLE hDeviceTDKeybd = NULL;
HANDLE hDeviceTDProcHook = NULL;
HANDLE hDeviceTDNetFilter = NULL;

void VOpenFuckDrivers() {

	hDeviceTDNetFilter = CreateFileW(L"\\\\.\\TDNetFilter", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	hDeviceTDKeybd = CreateFileW(L"\\\\.\\TDKeybd", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	hDeviceTDProcHook = CreateFileW(L"\\\\.\\TDProcHook", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}
void VCloseFuckDrivers()
{
	if (hDeviceTDNetFilter) CloseHandle(hDeviceTDNetFilter);
	if (hDeviceTDProcHook) CloseHandle(hDeviceTDProcHook);
	if (hDeviceTDKeybd) CloseHandle(hDeviceTDKeybd);
}

//Fake hook for TDMaster


HHOOK hMouseHook;
HHOOK hKeyboardHook;

HOOKPROC lpMouseHookfn = NULL;
HOOKPROC lpKeyboardHookfn = NULL;

LRESULT WINAPI LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	LRESULT result = faCallNextHookEx(hMouseHook, nCode, wParam, lParam);
	if (lpMouseHookfn)
		lpMouseHookfn(nCode, wParam, lParam);
	return result;
}
LRESULT WINAPI LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
	LRESULT result = faCallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
	if (lpKeyboardHookfn)
		lpKeyboardHookfn(nCode, wParam, lParam);
	return result;
}

//Hook stubs

BOOL WINAPI hkSetForegroundWindow(HWND hWnd)
{
		return TRUE;
	return raSetForegroundWindow(hWnd);
}
BOOL WINAPI hkSetWindowPos(HWND hWnd, HWND hWndInsertAfter, int x, int y, int cx, int cy, UINT uFlags)
{
	if (loaded && VIsWindowGbOrHp(hWnd) && !allowGbTop && hWndInsertAfter == HWND_TOPMOST)
		hWndInsertAfter = HWND_NOTOPMOST;
	if (loaded) 
	{
		if ((uFlags & SWP_NOSIZE) == 0)
		{
			if ((x == 0 && y == 0 && cx == screenWidth && cy == screenHeight))
			{
				VSwitchLockState(hWnd, TRUE);
				if (VIsWindowGbOrHp(hWnd)) {
					if (!gbFullManual && GetPropW(hWnd, L"ltsWndized")) return TRUE;
					return raSetWindowPos(hWnd, allowGbTop ? HWND_TOPMOST : HWND_NOTOPMOST, x, y, cx, cy, uFlags);
				}
				if (VIsInIllegalCanSizeWindows(hWnd))
				{
					jiYuWndCanSize.remove(hWnd);
					raSetWindowPos(hWnd, hWndInsertAfter, x, y, cx, cy, uFlags | SWP_NOZORDER);
					SendMessage(hWnd, WM_SIZE, NULL, NULL);
					return TRUE;
				}
				return TRUE;
			}
			else {
				VSwitchLockState(hWnd, FALSE);
				if (fakeFull)
					return raSetWindowPos(hWnd, HWND_NOTOPMOST, x, y, cx, cy, uFlags);
			}
		}

		if (VIsInIllegalWindows(hWnd)) 
			return TRUE;
	}
	return raSetWindowPos(hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
}
HDWP WINAPI hkDeferWindowPos(HDWP hWinPosInfo, HWND hWnd, HWND hWndInsertAfter, int x, int y, int cx, int cy, UINT uFlags)
{
	if (loaded)
	{
		if ((uFlags & SWP_NOSIZE) == 0)
		{
			if (x == 0 && y == 0 && cx == screenWidth && cy == screenHeight) {
				VSwitchLockState(hWnd, TRUE);
				if (VIsWindowGbOrHp(hWnd)) {
					if (!gbFullManual && GetPropW(hWnd, L"ltsWndized")) return hWinPosInfo;
					return faDeferWindowPos(hWinPosInfo, hWnd, allowGbTop ? HWND_TOPMOST : HWND_NOTOPMOST, x, y, cx, cy, uFlags);
				}
				if (VIsInIllegalCanSizeWindows(hWnd)) {
					jiYuWndCanSize.remove(hWnd);
					HDWP rs = faDeferWindowPos(hWinPosInfo, hWnd, hWndInsertAfter, x, y, cx, cy, uFlags | SWP_NOZORDER);
					SendMessage(hWnd, WM_SIZE, NULL, NULL);
					return rs;
				}
				return NULL;
			}
			else {
				VSwitchLockState(hWnd, FALSE);
				if (fakeFull) {
					return faDeferWindowPos(hWinPosInfo, hWnd, HWND_NOTOPMOST, x, y, cx, cy, uFlags);
				}

			}
		}

		if (VIsInIllegalWindows(hWnd))
			return NULL;
	}
	return faDeferWindowPos(hWinPosInfo, hWnd, hWndInsertAfter, x, y, cx, cy, uFlags);
}
BOOL WINAPI hkMoveWindow(HWND hWnd, int x, int y, int cx, int cy, BOOL bRepaint)
{
	if (loaded)
	{
		if (x == 0 && y == 0 && cx == screenWidth && cy == screenHeight) {
			VSwitchLockState(hWnd, TRUE);
			if (VIsWindowGbOrHp(hWnd)) {
				if (!gbFullManual && GetPropW(hWnd, L"ltsWndized")) return TRUE;
				return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
			}
			if (VIsInIllegalCanSizeWindows(hWnd)) {
				jiYuWndCanSize.remove(hWnd);
				return raMoveWindow(hWnd,  x, y, cx, cy, bRepaint);
			}
			return TRUE;
		}
		else {
			VSwitchLockState(hWnd, FALSE);
			if (fakeFull) 
				return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
		}
		if (VIsInIllegalWindows(hWnd))
			return TRUE;
	} 
	return raMoveWindow(hWnd, x, y, cx, cy, bRepaint);
}
BOOL WINAPI hkDeviceIoControl(HANDLE hDevice, DWORD dwIoControlCode, LPVOID lpInBuffer, DWORD nInBufferSize, LPVOID lpOutBuffer, DWORD nOutBufferSize, LPDWORD lpBytesReturned,  LPOVERLAPPED lpOverlapped) {
	if (hDeviceTDKeybd) {
		if (hDevice == hDeviceTDKeybd) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	if (hDeviceTDProcHook) {
		if (hDevice == hDeviceTDProcHook) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	if (hDeviceTDNetFilter) {
		if (hDevice == hDeviceTDNetFilter) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
	}
	return raDeviceIoControl(hDevice, dwIoControlCode, lpInBuffer, nInBufferSize, lpOutBuffer, nOutBufferSize, lpBytesReturned, lpOverlapped);
}
// ============================================================================
// [Lenovo] 设备守卫
// 拒绝打开联想键盘锁/网络限制设备（Kbd、Inspect），沿用上游对 TDKeybd/TDProcHook/TDNetFilter 的拦截。
// ============================================================================
HANDLE WINAPI hkCreateFileA(LPCSTR lpFileName,  DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile ) {
	if (loaded)
	{
		if (!allowLockDeviceOnce && StringHlp::StrEqualA(lpFileName, "\\\\.\\Kbd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\Inspect")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDKeybd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDProcHook")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualA(lpFileName, "\\\\.\\TDNetFilter")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
	}
	return faCreateFileA(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}
HANDLE WINAPI hkCreateFileW(LPCWSTR lpFileName, DWORD dwDesiredAccess,  DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile) {
	if (loaded)
	{
		if (!allowLockDeviceOnce && StringHlp::StrEqualW(lpFileName, L"\\\\.\\Kbd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\Inspect")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDKeybd")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDProcHook")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
		if (StringHlp::StrEqualW(lpFileName, L"\\\\.\\TDNetFilter")) {
			SetLastError(ERROR_ACCESS_DENIED);
			return INVALID_HANDLE_VALUE;
		}
	}
	return faCreateFileW(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}
VOID WINAPI hkmouse_event(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData,  ULONG_PTR dwExtraInfo)
{
	if (allowControl) famouse_event(dwFlags, dx, dy, dwData, dwExtraInfo);
}
UINT WINAPI hkSendInput(UINT cInputs, LPINPUT pInputs, int cbSize)
{
	if (!allowControl && loaded)
		return cInputs;
	return faSendInput(cInputs, pInputs, cbSize);
}
BOOL WINAPI hkBringWindowToTop(HWND hWnd)
{
	if (loaded)
	{
		if (VIsInIllegalWindows(hWnd))
			return TRUE;
	}
	return faBringWindowToTop(hWnd);
}
BOOL WINAPI hkExitWindowsEx(UINT uFlags, DWORD dwReason) {
	const wchar_t* op = L"";
	if((uFlags & EWX_POWEROFF) == EWX_POWEROFF) op = L"关闭您的计算机";
	else if ((uFlags & EWX_REBOOT) == EWX_REBOOT) op = L"重启您的计算机";
	else if ((uFlags & EWX_LOGOFF) == EWX_LOGOFF) op = L"注销您的计算机";
	wchar_t str[37];
	swprintf_s(str, L"联想电子教室试图%s，是否允许联想继续操作？", op);
	if (MessageBox(NULL, str, L"LtsTrainer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDYES) 
		return faExitWindowsEx(uFlags, dwReason);
	SetLastError(ERROR_ACCESS_DENIED);
	return FALSE;
}
HINSTANCE WINAPI hkShellExecuteW(HWND hwnd, LPCWSTR lpOperation, LPCWSTR lpFile, LPCWSTR lpParameters, LPCWSTR lpDirectory, INT nShowCmd) {

	/*if (StrEqual(lpOperation, L"open") || StrEqual(lpOperation, L"runas")) {
		if (VGetExtension(wstring(lpFile)) == L".exe") {
			if (bandAllRunOp || !VShowOpConfirmDialog(lpFile, lpParameters))
				return hInst;
		}
	}*/
	return faShellExecuteW(hwnd, lpOperation, lpFile, lpParameters, lpDirectory, nShowCmd);
}
BOOL WINAPI hkShellExecuteExW(SHELLEXECUTEINFOW *pExecInfo) {

	/*if (StrEqual(pExecInfo->lpFile, L"open") || StrEqual(pExecInfo->lpFile, L"runas")) {
		if (bandAllRunOp || VGetExtension(wstring(pExecInfo->lpFile)) == L".exe") {
			if (!VShowOpConfirmDialog(pExecInfo->lpFile, pExecInfo->lpParameters)) 
				return TRUE;
		}
	}*/
	return faShellExecuteExW(pExecInfo);

}
BOOL WINAPI hkCreateProcessW(LPCWSTR lpApplicationName, LPWSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory, LPSTARTUPINFOW lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)
{
	bool canContinue = true;
	if(allowAllRunOp)
		return faCreateProcessW(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);

	LPCWSTR exePath = NULL;
	if (!StrEmepty(lpApplicationName) && _waccess_s(lpApplicationName, 0) == 0) exePath = lpApplicationName;
	else if (!StrEmepty(lpCommandLine) && _waccess_s(lpCommandLine, 0) == 0) exePath = lpCommandLine;
	else if(!StrEmepty(lpApplicationName)) exePath = lpApplicationName;
	else if (!StrEmepty(lpCommandLine)) exePath = lpCommandLine;

	LPCWSTR lowStr = StringHlp::StrLoW(exePath);
	if (StringHlp::StrContainsW(lowStr, L"shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"联想电子教室试图关机或重启，是否允许联想继续操作？", L"LtsTrainer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	} 
	else if (StringHlp::StrContainsW(lowStr, L"ltstrainer.exe", NULL) 
		|| StringHlp::StrContainsW(lowStr, L"explorer", NULL)
		|| StringHlp::StrContainsW(lowStr, L"sogouinput", NULL)
		|| StringHlp::StrContainsW(lowStr, L"ime", NULL)
		|| StringHlp::StrContainsW(lowStr, L"baidupinyin", NULL)
		|| VIsOpInWhiteList(lowStr) || VIsVendorProcess(lowStr)) canContinue = true;
	else if (StringHlp::StrContainsW(lowStr, L"tdchalk.exe", NULL))
		canContinue = false;
	else if (StringHlp::StrContainsW(lowStr, L"pdelkeyb", NULL) || StringHlp::StrContainsW(lowStr, L"blacksl", NULL) || StringHlp::StrContainsW(lowStr, L"devicecontrol", NULL) || StringHlp::StrContainsW(lowStr, L"mmclimitconsole", NULL))
	{
		VOutPutStatus(L"[V] deny helper spawn : %s", lowStr);
		canContinue = false;
	}
	else if (bandAllRunOp || !VShowOpConfirmDialog(lpApplicationName, lpCommandLine)) canContinue = false;

	if(canContinue) return faCreateProcessW(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);
	else return TRUE;
}
BOOL WINAPI hkCreateProcessA(LPCSTR lpApplicationName, LPSTR lpCommandLine, LPSECURITY_ATTRIBUTES lpProcessAttributes, LPSECURITY_ATTRIBUTES lpThreadAttributes, BOOL bInheritHandles, DWORD dwCreationFlags, LPVOID lpEnvironment, LPCSTR lpCurrentDirectory, LPSTARTUPINFOA lpStartupInfo, LPPROCESS_INFORMATION lpProcessInformation)
{
	bool canContinue = true;
	if (allowAllRunOp)
		return faCreateProcessA(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);

	LPCWSTR lpApplicationNameW = StringHlp::AnsiToUnicode(lpApplicationName);
	LPCWSTR lpCommandLineW = StringHlp::AnsiToUnicode(lpCommandLine);

	LPCSTR exePath = NULL;
	if (!StringHlp::StrEmeptyA(lpApplicationName) && _waccess_s(lpApplicationNameW, 0) == 0) exePath = lpApplicationName;
	else if (!StringHlp::StrEmeptyA(lpCommandLine) && _waccess_s(lpCommandLineW, 0) == 0) exePath = lpCommandLine;
	else if (!StringHlp::StrEmeptyA(lpApplicationName)) exePath = lpApplicationName;
	else if (!StringHlp::StrEmeptyA(lpCommandLine)) exePath = lpCommandLine;

	LPCSTR lowStr = StringHlp::StrLoA(exePath);
	LPCWSTR lowStrW = StringHlp::AnsiToUnicode(lowStr);

	if (StringHlp::StrContainsA(lowStr, "shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"联想电子教室试图关机或重启，是否允许联想继续操作？", L"LtsTrainer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	}
	else if (StringHlp::StrContainsA(lowStr, "ltstrainer.exe", NULL)
		|| StringHlp::StrContainsA(lowStr, "explorer", NULL)
		|| StringHlp::StrContainsA(lowStr, "sogouinput", NULL)
		|| StringHlp::StrContainsA(lowStr, "ime", NULL)
		|| StringHlp::StrContainsA(lowStr, "baidupinyin", NULL)
		|| VIsOpInWhiteList(lowStrW) || VIsVendorProcess(lowStrW)) canContinue = true;
	else if (StringHlp::StrContainsA(lowStr, "tdchalk.exe", NULL))
		canContinue = false;
	else if (StringHlp::StrContainsA(lowStr, "pdelkeyb", NULL) || StringHlp::StrContainsA(lowStr, "blacksl", NULL) || StringHlp::StrContainsA(lowStr, "devicecontrol", NULL) || StringHlp::StrContainsA(lowStr, "mmclimitconsole", NULL))
	{
		VOutPutStatus(L"[V] deny helper spawn : %s", lowStrW);
		canContinue = false;
	}
	else if (bandAllRunOp || !VShowOpConfirmDialog(lpApplicationNameW, lpCommandLineW)) canContinue = false;

	StringHlp::FreeStringPtr(lpApplicationNameW);
	StringHlp::FreeStringPtr(lpCommandLineW);
	StringHlp::FreeStringPtr(lowStrW);

	if (canContinue) return faCreateProcessA(lpApplicationName, lpCommandLine, lpProcessAttributes, lpThreadAttributes, bInheritHandles, dwCreationFlags, lpEnvironment, lpCurrentDirectory, lpStartupInfo, lpProcessInformation);
	else return TRUE;
}
UINT WINAPI hkWinExec(LPCSTR lpCmdLine, UINT uCmdShow) {
	bool canContinue = true;
	if (allowAllRunOp)
		return faWinExec(lpCmdLine, uCmdShow);

	LPCWSTR uniStr = StringHlp::AnsiToUnicode(lpCmdLine);
	LPCWSTR lowStr = StringHlp::StrLoW(uniStr);
	if (StringHlp::StrContainsW(lowStr, L"shutdown.exe", NULL)) {
		if (MessageBox(NULL, L"联想电子教室试图关机或重启，是否允许联想继续操作？", L"LtsTrainer 防护警告", MB_ICONEXCLAMATION | MB_YESNO) == IDNO) canContinue = false;
	}
	else if (StringHlp::StrContainsW(lowStr, L"ltstrainer.exe", NULL)
		|| StringHlp::StrContainsW(lowStr, L"explorer", NULL)
		|| StringHlp::StrContainsW(lowStr, L"sogouinput", NULL)
		|| StringHlp::StrContainsW(lowStr, L"baidupinyin", NULL)
		|| StringHlp::StrContainsW(lowStr, L"ime", NULL)
		|| VIsOpInWhiteList(lowStr) || VIsVendorProcess(lowStr)) canContinue = true;
	else if (StringHlp::StrContainsW(lowStr, L"tdchalk.exe", NULL)) canContinue = false;
	else if (bandAllRunOp || !VShowOpConfirmDialog(uniStr, L"")) canContinue = false;

	delete uniStr;
	if (canContinue) return faWinExec(lpCmdLine, uCmdShow);
	else return 32;
}
LONG WINAPI hkChangeDisplaySettingsW(DEVMODEW* lpDevMode, DWORD dwFlags)
{
	return DISP_CHANGE_SUCCESSFUL;
}
HDESK WINAPI hkOpenDesktopA(LPCSTR lpszDesktop, DWORD dwFlags, BOOL fInherit, ACCESS_MASK dwDesiredAccess)
{
	SetLastError(ERROR_ACCESS_DENIED);
	return NULL;
}
HDESK WINAPI hkOpenInputDesktop(DWORD dwFlags,BOOL fInherit, ACCESS_MASK dwDesiredAccess)
{
	SetLastError(ERROR_ACCESS_DENIED);
	return NULL;
}
LONG WINAPI hkSetWindowLongA(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (hWnd == mainWindow) return 0;
		if (fakeFull && VIsWindowGbOrHp(hWnd))
			return faSetWindowLongA(hWnd, nIndex, dwNewLong);
		if (VIsInIllegalWindows(hWnd))
			return GetWindowLongA(hWnd, nIndex);
	}
	return faSetWindowLongA(hWnd, nIndex, dwNewLong);
}
LONG WINAPI hkSetWindowLongW(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (hWnd == mainWindow) return 0;
		if(fakeFull && VIsWindowGbOrHp(hWnd))
			return faSetWindowLongW(hWnd, nIndex, dwNewLong);
		if (VIsInIllegalWindows(hWnd))
			return GetWindowLongW(hWnd, nIndex);
	}
	return faSetWindowLongW(hWnd, nIndex, dwNewLong);
}
BOOL WINAPI hkShowWindow(HWND hWnd, int nCmdShow)
{
	if (VIsWindowGbOrHp(hWnd)) 
	{
		if (nCmdShow == SW_SHOW || nCmdShow == SW_SHOWNORMAL  || nCmdShow == SW_MAXIMIZE || nCmdShow == SW_MAX || nCmdShow == SW_SHOWNA
			|| nCmdShow ==  SW_SHOWMAXIMIZED || nCmdShow == SW_SHOWNOACTIVATE || nCmdShow == SW_SHOWDEFAULT) {
			if(VIsWindowHp(hWnd))
				VSwitchLockState(hWnd, TRUE);
			if (VIsWindowGb(hWnd)) isGbFounded = true;
			VSendMessageBack(L"hkb:immck", hWndMsgCenter);
		}
		else if (nCmdShow == SW_HIDE) {
			if (VIsWindowGb(hWnd)) isGbFounded = false;
			VSwitchLockState(hWnd, FALSE);
		}
	}
	return faShowWindow(hWnd, nCmdShow);
}
HRESULT WINAPI hkDwmEnableComposition(UINT uCompositionAction)
{
	if(!allowMonitor && uCompositionAction == DWM_EC_DISABLECOMPOSITION)
		return  S_OK;
	return faDwmEnableComposition(uCompositionAction);
}
HHOOK WINAPI hkSetWindowsHookExA(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)
{
	if (loaded)
	{
		if (idHook == WH_CBT) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
		if (idHook == WH_MOUSE_LL || idHook == WH_MOUSE || idHook == WH_KEYBOARD_LL) {
			if (hmod == hLibTDMaster) {
				switch (idHook)
				{
				case WH_MOUSE_LL:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExA(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_MOUSE_LL hooked 0x%08x", hMouseHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_MOUSE:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExA(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_MOUSE hooked 0x%08x", hMouseHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_KEYBOARD_LL:
					lpKeyboardHookfn = lpfn;
					hKeyboardHook = faSetWindowsHookExA(idHook, LowLevelKeyboardProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] hMouseHook WH_KEYBOARD_LL hooked 0x%08x", hKeyboardHook);
					VOutPutStatus(L"[K] lpfn : 0x%08x hmod :  0x%08x dwThreadId : %d", hMouseHook, hmod, dwThreadId);
					return (HHOOK)INVALID_HHOOK_KEYBOARD;
				}
			}
			return FALSE;
		}
	}
	return faSetWindowsHookExA(idHook, lpfn, hmod, dwThreadId);
}
HHOOK WINAPI hkSetWindowsHookExW(int idHook, HOOKPROC lpfn, HINSTANCE hmod, DWORD dwThreadId)
{
	if (loaded)
	{
		if (idHook == WH_CBT) {
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}
		if (idHook == WH_MOUSE_LL || idHook == WH_MOUSE || idHook == WH_KEYBOARD_LL) {
			if (hmod == hLibTDMaster) {
				switch (idHook)
				{
				case WH_MOUSE_LL:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExW(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] WH_MOUSE_LL(W) -> 0x%08x", hMouseHook);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_MOUSE:
					lpMouseHookfn = lpfn;
					hMouseHook = faSetWindowsHookExW(idHook, LowLevelMouseProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] WH_MOUSE(W) -> 0x%08x", hMouseHook);
					return (HHOOK)INVALID_HHOOK_MOUSE;
				case WH_KEYBOARD_LL:
					lpKeyboardHookfn = lpfn;
					hKeyboardHook = faSetWindowsHookExW(idHook, LowLevelKeyboardProc, hmod, dwThreadId);
					VOutPutStatus(L"[K] WH_KEYBOARD_LL(W) -> 0x%08x", hKeyboardHook);
					return (HHOOK)INVALID_HHOOK_KEYBOARD;
				}
			}
			return FALSE;
		}
	}
	return faSetWindowsHookExW(idHook, lpfn, hmod, dwThreadId);
}

LRESULT WINAPI hkCallNextHookEx(HHOOK hhk, int nCode, WPARAM wParam, LPARAM lParam) 
{
	if (hhk == (HHOOK)INVALID_HHOOK_MOUSE) return 0;
	if (hhk == (HHOOK)INVALID_HHOOK_KEYBOARD) return 0;
	return faCallNextHookEx(hhk, nCode, wParam, lParam);
}
BOOL WINAPI hkUnhookWindowsHookEx(HHOOK hhk)
{
	if (hhk == (HHOOK)INVALID_HHOOK_MOUSE) {
		BOOL rs = faUnhookWindowsHookEx(hMouseHook);
		hMouseHook = NULL;
		VOutPutStatus(L"[K] hMouseHook Unkooked !");
		return rs;
	}
	if (hhk == (HHOOK)INVALID_HHOOK_KEYBOARD) {
		BOOL rs = faUnhookWindowsHookEx(hKeyboardHook);
		hMouseHook = hKeyboardHook;
		VOutPutStatus(L"[K] hKeyboardHook Unkooked !");
		return rs;
	}
	return faUnhookWindowsHookEx(hhk);
}
BOOL WINAPI hkPostMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	if (loaded && hWnd == mainWindow) return 0;
	if (loaded && VIsInIllegalWindowMessage(Msg)  && ProhibitCloseWindow) {
		DWORD pid;
		GetWindowThreadProcessId(hWnd, &pid);
		if(pid != currentPid)
			return 0;
	}
	return faPostMessageW(hWnd, Msg, wParam, lParam);
}
LRESULT WINAPI hkSendMessageW(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	if (loaded && hWnd == mainWindow) return 0;
	if (loaded && VIsInIllegalWindowMessage(Msg) && ProhibitCloseWindow) {
		DWORD pid;
		GetWindowThreadProcessId(hWnd, &pid);
		if (pid != currentPid)
			return 0;
	}
	return faSendMessageW(hWnd, Msg,  wParam,  lParam);
}
BOOL WINAPI hkTerminateProcess(HANDLE hProcess, UINT uExitCode)
{
	if (loaded && ProhibitKillProcess  && hProcess != GetCurrentProcess()) {
		SetLastError(ERROR_ACCESS_DENIED);
		return FALSE;
	}
	return faTerminateProcess(hProcess, uExitCode);
}
HRESULT WINAPI hkFilterConnectCommunicationPort(LPCWSTR lpPortName, DWORD dwOptions, LPCVOID lpContext, WORD wSizeOfContext, LPSECURITY_ATTRIBUTES lpSecurityAttributes, HANDLE * hPort)
{
	if (loaded && StrEqual(lpPortName, L"\\TDFileFilterPort"))
		return S_FALSE;
	return faFilterConnectCommunicationPort(lpPortName, dwOptions, lpContext, wSizeOfContext, lpSecurityAttributes,  hPort);
}
HWND WINAPI hkGetDesktopWindow(VOID)
{
	if (loaded)
		return allowMonitor ? desktopWindow : fakeDesktopWindow;
	return desktopWindow;
}
HDC WINAPI hkGetWindowDC(__in_opt HWND hWnd) {
	if (loaded && hWnd == desktopWindow && !allowMonitor)
		return faGetWindowDC(fakeDesktopWindow);
	return faGetWindowDC(hWnd);
}
BOOL __cdecl hkEncodeToJPEGBuffer(int a1, int a2, int a3, int a4, int a5, DWORD * a6, int a7, int a8, int a9)
{
	if (!allowMonitor) return FALSE;
	return faEncodeToJPEGBuffer(a1, a2, a3, a4, a5, a6, a7, a8, a9);
}
HWND WINAPI hkGetForegroundWindow(VOID)
{
	return allowAllRunOp ? faGetForegroundWindow() : NULL;
}
HDC WINAPI hkCreateDCW(LPCWSTR pwszDriver, LPCWSTR pwszDevice, LPCWSTR pszPort, const DEVMODEW * pdm)
{
	if (isGbFounded)
		return faCreateDCW(pwszDriver, pwszDevice, pszPort, pdm);
	if (!allowMonitor)
	{
		if (StrEqual(pwszDriver, L"DISPLAY"))
			return NULL;
	}
	return faCreateDCW(pwszDriver, pwszDevice, pszPort, pdm);
}
BOOL WINAPI hkEnableMenuItem(HMENU hMenu, UINT uIDEnableItem, UINT uEnable)
{
	if(uIDEnableItem == SC_CLOSE)
		return 0;
	return faEnableMenuItem(hMenu, uIDEnableItem, uEnable);
}
DWORD WINAPI hkSetClassLongA(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if (nIndex == GCL_STYLE && (dwNewLong & CS_NOCLOSE) == CS_NOCLOSE)
			return faSetClassLongA(hWnd, nIndex, dwNewLong ^ CS_NOCLOSE);
	}
	return faSetClassLongA(hWnd, nIndex, dwNewLong);
}
DWORD WINAPI hkSetClassLongW(HWND hWnd, int nIndex, LONG dwNewLong)
{
	if (loaded) {
		if(nIndex == GCL_STYLE && (dwNewLong & CS_NOCLOSE) == CS_NOCLOSE)
			return faSetClassLongA(hWnd, nIndex, dwNewLong ^ CS_NOCLOSE);
	}
	return faSetClassLongA(hWnd, nIndex, dwNewLong);
}

//HOOK Virus stub
EXTERN_C HRESULT __declspec(dllexport) __cdecl TDAjustCreateInstance(CLSID *rclsid, LPUNKNOWN pUnkOuter, DWORD dwClsContext, IID *riid, LPVOID *ppv)
{
	return faTDAjustCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv);
}

HBITMAP hIconRed, hIconGreen, hIconGrey;
HWND hStatusFakeFull, hStatusMain, hStatusLock;


INT_PTR CALLBACK FakeDesktopWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message)
	{
	case WM_INITDIALOG: {
		if(raSetWindowPos) raSetWindowPos(hDlg, HWND_BOTTOM, -screenWidth, -screenHeight, screenWidth, screenHeight, SWP_NOACTIVATE);
		else SetWindowPos(hDlg, HWND_BOTTOM, -screenWidth, -screenHeight, screenWidth, screenHeight, SWP_NOACTIVATE);
		return TRUE;
	}
	case WM_DESTROY: {

		break;
	}
	case WM_DISPLAYCHANGE: {
		VParamInit();
		SendMessage(hDlg, WM_INITDIALOG, NULL, NULL);
		break;
	}
	case WM_QUERYENDSESSION: {
		DestroyWindow(hDlg);
		break;
	}
	default:
		break;
	}
	return 0;
}
INT_PTR CALLBACK MainWndProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG: {
		SetWindowText(hDlg, L"LtsTrainer Virus Window");

		hIconRed = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_RED));
		hIconGreen = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_GREEN));
		hIconGrey = LoadBitmap(hInst, MAKEINTRESOURCE(IDB_BITMAP_GRRY));

		hStatusMain = GetDlgItem(hDlg, IDC_STATUS_RUNNING);
		hStatusLock = GetDlgItem(hDlg, IDC_STATUS_LOCK);
		hStatusFakeFull = GetDlgItem(hDlg, IDC_STATUS_FAKEFULL);

		SetTimer(hDlg, TIMER_WATCH_DOG_SRV, 6666, NULL);
		SetTimer(hDlg, TIMER_PERIODIC_FIX, LTS_PERIODIC_FIX_MS, NULL);
		SetTimer(hDlg, TIMER_WIN_GUARD, LTS_WIN_GUARD_MS, NULL);
		SetTimer(hDlg, TIMER_AUTO_HIDE, 2600, NULL);
		break;
	}
	case WM_DESTROY: {
		KillTimer(hDlg, TIMER_PERIODIC_FIX);
		KillTimer(hDlg, TIMER_WIN_GUARD);
		DeleteBitmap(hIconRed);
		DeleteBitmap(hIconGreen);
		DeleteBitmap(hIconGrey);
		KillTimer(hDlg, TIMER_WATCH_DOG_SRV);
		PostQuitMessage(0);
		break;
	}
	case WM_SYSCOMMAND: {
		if (wParam == SC_CLOSE)
			DestroyWindow(hWndMsgCenter);
		break;
	}
	case WM_DISPLAYCHANGE: {
		VParamInit();
		break;
	}
	case WM_COMMAND: {
		switch (wParam)
		{
		case IDC_KILL: {
			PostQuitMessage(0);
			ExitProcess(0);
			break;
		}
		case IDC_SMINSIZE: {
			ShowWindow(hDlg, SW_MINIMIZE);
			break;
		}
		case IDC_SHIDE: {
			RECT rc; GetWindowRect(hDlg, &rc);
			SetWindowPos(hDlg, 0, rc.left, -(rc.bottom - rc.top - 8), 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
			break;
		}
		case IDC_SW_STATUS_FAKEFULL:
		case IDC_SW_STATUS_LOCKED: {
			if (isLocked) {
				if (fakeFull) SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
				else SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			}
			else SendMessage(hStatusLock, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_MAIN_FLASH: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY1, 1000, NULL);
			break;
		}
		case IDC_SW_STATUS_MAIN: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_MAIN_OUT: {
			SendMessage(hStatusMain, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			break;
		}
		case IDC_SW_STATUS_RB_FLASH: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 500, NULL);
			break;
		}
		case IDC_SW_STATUS_RB: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGrey);
			break;
		}
		case IDC_SW_STATUS_RB_FAIL: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			break;
		}
		case IDC_SW_STATUS_RB_FAIL_FLASH: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconRed);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 500, NULL);
			break;
		}
		case IDC_SW_STATUS_RB_FLASH_FAST: {
			SendMessage(hStatusFakeFull, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hIconGreen);
			SetTimer(hDlg, TIMER_LIGNT_DELAY2, 200, NULL);
		}
		default:
			break;
		}
		break;
	}
	case WM_COPYDATA: {
		PCOPYDATASTRUCT  pCopyDataStruct = (PCOPYDATASTRUCT)lParam;
		if (pCopyDataStruct->cbData > 0)
		{
			WCHAR recvData[256] = { 0 };
			wcsncpy_s(recvData, (WCHAR *)pCopyDataStruct->lpData, pCopyDataStruct->cbData);
			VHandleMsg(recvData);
		}
		break;
	}
	case WM_LBUTTONDOWN: {
		RECT rc; GetWindowRect(hDlg, &rc);
		if (rc.top < 0) {
			SetWindowPos(hDlg, 0, rc.left, 0, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
		}
		else {
			ReleaseCapture();
			SendMessage(hDlg, WM_NCLBUTTONDOWN, HTCAPTION, 0);
		}
		break;
	}
	case WM_TIMER: {
		if (wParam == TIMER_AUTO_HIDE) {
			KillTimer(hDlg, TIMER_AUTO_HIDE);
			SendMessage(hDlg, WM_COMMAND, IDC_SHIDE, NULL);
			if (doNotShowVirusWindow)
				ShowWindow(hDlg, SW_HIDE);
			if (forceDisableWatchDog)
				KillTimer(hDlg, TIMER_WATCH_DOG_SRV);
		}
		if (wParam == TIMER_PERIODIC_FIX) { VPeriodicFix(); }
		if (wParam == TIMER_WIN_GUARD) { VEnsureRenderWindows(); VUnhookMouseInProc(); }
		if (wParam == TIMER_WATCH_DOG_SRV) {
			if (wdCount < 32768)  wdCount++;
			else wdCount = 0;
			WCHAR str[21];
			swprintf_s(str, L"wcd:%d", wdCount);
			VSendMessageBack(str, hDlg);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_MAIN_FLASH, NULL);
		}
		if (wParam == TIMER_LIGNT_DELAY1) {
			KillTimer(hDlg, TIMER_LIGNT_DELAY1);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_MAIN, NULL);
		}
		if (wParam == TIMER_LIGNT_DELAY2) {
			KillTimer(hDlg, TIMER_LIGNT_DELAY2);
			SendMessage(hDlg, WM_COMMAND, IDC_SW_STATUS_RB, NULL);
		}
		break;
	}
	case WM_QUERYENDSESSION: {
		VCloseMsgCenter();
		break;
	}
	default:
		break;
	}
	return 0;
}
INT_PTR CALLBACK JiYuWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	/*
	if (message == WM_TIMER) {
		KillTimer(hWnd, wParam);
		return 0;
	}
	*/
	if (message == WM_NCCALCSIZE) {
		if (wParam) return DefWindowProcW(hWnd, message, wParam, lParam);
	}
	else if (message == WM_SETCURSOR) {
		int cursorCount = ShowCursor(TRUE);
		if (cursorCount > 0) ShowCursor(FALSE);
		SetCursor(LoadCursorW(NULL, IDC_ARROW));
		return TRUE;
	}
	else if (message == WM_MOVING) {
		RECT reqRect;
		RECT* rc = (RECT*)lParam;
		if (rc) reqRect = *rc;
		LRESULT mr = jiYuWndProc ? jiYuWndProc(hWnd, message, wParam, lParam) : DefWindowProcW(hWnd, message, wParam, lParam);
		if (rc) *rc = reqRect;
		return mr;
	}
	else if (message == WM_WINDOWPOSCHANGING) {
		WINDOWPOS* wp = (WINDOWPOS*)lParam;
		bool moves = wp && (wp->flags & SWP_NOMOVE) == 0;
		int reqX = wp ? wp->x : 0;
		int reqY = wp ? wp->y : 0;
		LRESULT wr = jiYuWndProc ? jiYuWndProc(hWnd, message, wParam, lParam) : DefWindowProcW(hWnd, message, wParam, lParam);
		if (wp) {
			if (!allowGbTop && !gbFullManual && wp->hwndInsertAfter == HWND_TOPMOST) wp->hwndInsertAfter = HWND_NOTOPMOST;
			if (moves && (wp->x != reqX || wp->y != reqY)) { wp->x = reqX; wp->y = reqY; }
		}
		return wr;
	}
	else if (message == WM_STYLECHANGING) {
		STYLESTRUCT* st = (STYLESTRUCT*)lParam;
		if (st && wParam == GWL_STYLE) {
			st->styleNew &= ~(DWORD)(WS_POPUP | WS_CHILD);
			st->styleNew |= WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
		}
		else if (st && wParam == GWL_EXSTYLE) {
			st->styleNew &= ~(DWORD)WS_EX_TOOLWINDOW;
			if (!allowGbTop) st->styleNew &= ~(DWORD)WS_EX_TOPMOST;
		}
	}
	if (message == WM_GETMINMAXINFO) {
		PMINMAXINFO pMinMaxInfo = (PMINMAXINFO)lParam;
		pMinMaxInfo->ptMinTrackSize.x = 0;
		pMinMaxInfo->ptMinTrackSize.y = 0;
		return 0;
	}
	else if (message == WM_SIZE) {
		RECT rcWindow;
		RECT rcClient;
		GetWindowRect(hWnd, &rcWindow);
		GetClientRect(hWnd, &rcClient);
	REGIET:
		if (jiYuGBDeskRdWnd == NULL) {
			jiYuGBDeskRdWnd = FindWindowExW(hWnd, NULL, NULL, L"TDDesk Render Window");
			if (jiYuGBDeskRdWnd == NULL) goto JOUT;

			//处理新版联想的广播工具栏
			if (jiYuVersion == jiYuVersions::jiYuVersions402016HH) {
				jiYuGBToolWnd = FindWindowExW(hWnd, jiYuGBDeskRdWnd, NULL, L"");
				if (jiYuGBToolWnd != NULL) {
					RECT rcTool; GetClientRect(jiYuGBToolWnd, &rcTool);
					jiYuGBToolHeight = rcTool.bottom - rcTool.top;
					VOutPutStatus(L"[D] jiYuGBToolWnd : 0x%08x", jiYuGBToolWnd);
					VOutPutStatus(L"[D] jiYuGBToolHeight : %d", jiYuGBToolHeight);
					//Find tool bar window
					//HWND hBtnTop = GetDlgItem(jiYuGBToolWnd, 0x07E5);
					//HWND hBtnFull = GetDlgItem(jiYuGBToolWnd, 0x03EC);
					//EnableWindow(hBtnFull, FALSE);
				}
			}

			//HOOK TDDesk Render Window for WM_SIZE
			WNDPROC oldWndProc = (WNDPROC)GetWindowLong(jiYuGBDeskRdWnd, GWL_WNDPROC);
			if (oldWndProc != (WNDPROC)JiYuTDDeskWndProc) {
				jiYuTDDeskWndProc = (WNDPROC)oldWndProc;
				SetWindowLong(jiYuGBDeskRdWnd, GWL_WNDPROC, (LONG)JiYuTDDeskWndProc);
				VOutPutStatus(L"[J] Hooked jiYuGBDeskRdWnd %d (0x%08x) WNDPROC", jiYuGBDeskRdWnd, jiYuGBDeskRdWnd);
			}
		}
		if (!IsWindow(jiYuGBDeskRdWnd) || GetParent(jiYuGBDeskRdWnd) != hWnd) {
			jiYuGBDeskRdWnd = NULL;
			goto REGIET;
		}
		if (jiYuGBDeskRdWnd != NULL) {
			ShowWindow(jiYuGBDeskRdWnd, SW_SHOW);
			raMoveWindow(jiYuGBDeskRdWnd, 0, isLocked ? 0 : jiYuGBToolHeight, rcClient.right - rcClient.left,
				rcClient.bottom - rcClient.top - (isLocked ? 0 : jiYuGBToolHeight), TRUE);
		}
	}
	else if (message == WM_SHOWWINDOW)
	{
		if (wParam)
		{
			SendMessage(hWnd, WM_SIZE, NULL, NULL);
			int w = (int)((double)screenWidth * (3.0 / 4.0)), h = (int)((double)screenHeight * (double)(4.0 / 5.0));
			if (raSetWindowPos) raSetWindowPos(hWnd, 0, (screenWidth - w) / 2, (screenHeight - h) / 2, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
			else SetWindowPos(hWnd, 0, (screenWidth - w) / 2, (screenHeight - h) / 2, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
		}
		else jiYuWndCanSize.push_back(hWnd);
	}
	else if (message == WM_DESTROY)
	{
		jiYuWnds.remove(hWnd);
		jiYuWndCanSize.remove(hWnd);
		VSwitchLockState(false);
		isGbFounded = false;
	}
	else if (message == WM_COMMAND) {
		switch (wParam)
		{
		case IDM_FULL:
		case IDM_TOPMOST: return SendMessage(hWnd, WM_SYSCOMMAND, wParam, NULL);
		case IDM_HELP_GB: {
			MessageBox(hWnd, L"这个右键菜单是 JiYuTrainer 为方便您控制广播全屏和窗口添加的。\n如果您需要打开联想的右键菜单，请在窗口中心右键。\n关于更多帮助，请查看 JiYuTrainer 帮助文档。 ", L"JiYuTrainer 提示", MB_ICONINFORMATION);
			return 0;
		}
		case IDM_HELP_GB2: {
			VSendMessageBack(L"hkb:showhelp", hWndMsgCenter);
			return 0;
		}
		case IDM_CLOSE_GB: return SendMessage(hWnd, WM_SYSCOMMAND, SC_CLOSE, NULL);
		}
		if (jiYuVersion == jiYuVersions::jiYuVersions402016HH) {
			switch (wParam)
			{
			case 0x07E5://Top
				return SendMessage(hWnd, WM_SYSCOMMAND, IDM_TOPMOST, (LPARAM)-1);
			case 0x03EC://Full
				return SendMessage(hWnd, WM_SYSCOMMAND, IDM_FULL, NULL);
			default: break;
			}
		}
	}
	else if (message == WM_SYSCOMMAND) {
		switch (wParam)
		{
		case IDM_TOPMOST: {
			LONG oldLong = GetWindowLong(hWnd, GWL_EXSTYLE);
			if ((oldLong & WS_EX_TOPMOST) == WS_EX_TOPMOST)
			{
				gbCurrentIsTop = false;

				CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_UNCHECKED);
				CheckMenuItem(GetSystemMenu(hWnd, FALSE), IDM_TOPMOST, MF_UNCHECKED);
				VSendMessageBack(L"hkb:gbuntop", hWndMsgCenter);
			}
			else {
				//通知允许置顶设置
				if (!allowGbTop) VSendMessageBack(L"hkb:algbtop", hWndMsgCenter);
				gbCurrentIsTop = true;

				CheckMenuItem(hMenuGb, IDM_TOPMOST, MF_CHECKED);
				CheckMenuItem(GetSystemMenu(hWnd, FALSE), IDM_TOPMOST, MF_CHECKED);
				VSendMessageBack(L"hkb:gbtop", hWndMsgCenter);
			}
			if (jiYuVersion == jiYuVersions::jiYuVersions402016HH)
				CheckDlgButton(jiYuGBToolWnd, 0x07E5, gbCurrentIsTop);
			break;
		}
		case IDM_FULL: {
			HMENU hMenu = GetSystemMenu(hWnd, FALSE);
			gbFullManual = !gbFullManual;
			if (gbFullManual) {
				CheckMenuItem(hMenuGb, IDM_FULL, MF_CHECKED);
				CheckMenuItem(hMenu, IDM_FULL, MF_CHECKED);
				VSendMessageBack(L"hkb:gbmfull", hWndMsgCenter);
			}
			else {
				CheckMenuItem(hMenuGb, IDM_FULL, MF_UNCHECKED);
				CheckMenuItem(hMenu, IDM_FULL, MF_UNCHECKED);
				VSendMessageBack(L"hkb:gbmnofull", hWndMsgCenter);
			}
			break;
		}
		case SC_CLOSE: {
			if (MessageBox(hWnd, L"您真的要关闭广播窗口吗？", L"LtsTrainer - 提示", MB_YESNO | MB_ICONEXCLAMATION) == IDYES)
			{
				CloseWindow(hWnd);
				DestroyWindow(hWnd);
			}
			break;
		}
		default: break;
		}
	}
	else if (message == WM_KEYUP) {
		if (wParam == VK_ESCAPE && fakeFull)
			SendMessage(hWnd, WM_SYSCOMMAND, IDM_FULL, NULL);
	}
	else if (message == WM_RBUTTONUP) {

		bool showMenu = true;
		POINT pos;
		pos.x = GET_X_LPARAM(lParam);
		pos.y = GET_Y_LPARAM(lParam);

		if (jiYuVersion == jiYuVersions::jiYuVersions40 && (pos.x > 60 || pos.y > 20)) 
			showMenu = false;
		if (showMenu) {
			ClientToScreen(hWnd, &pos);
			int id = TrackPopupMenu(hMenuGb, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pos.x + 10, pos.y + 10, NULL, hWnd, NULL);
			SendMessage(hWnd, WM_COMMAND, id, NULL);
		}
	}
JOUT:
	if (jiYuWndProc) return jiYuWndProc(hWnd, message, wParam, lParam);
	else return DefWindowProc(hWnd, message, wParam, lParam);
}
INT_PTR CALLBACK JiYuTDDeskWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_SIZE) {
		RECT rcParent;
		GetClientRect(GetParent(hWnd), &rcParent);
		int w = LOWORD(lParam), h = HIWORD(lParam),
			rw = rcParent.right - rcParent.left, rh = rcParent.bottom - rcParent.top - (isLocked ? 0 : jiYuGBToolHeight);
		if (w != rw || h != rh) 
			raMoveWindow(hWnd, 0, isLocked ? 0 : jiYuGBToolHeight, rw, rh, TRUE);
	}
	else if (message == WM_RBUTTONUP) SendMessage(GetParent(hWnd), message, wParam, lParam);
	else if (message == WM_KEYUP) SendMessage(GetParent(hWnd), message, wParam, lParam);
	if (jiYuTDDeskWndProc) return jiYuTDDeskWndProc(hWnd, message, wParam, lParam);
	else return DefWindowProc(hWnd, message, wParam, lParam);
}


