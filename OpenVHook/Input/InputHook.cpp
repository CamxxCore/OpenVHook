#include "InputHook.h"
#include "..\Utility\Log.h"
#include "..\Utility\CallbackList.h"
#include "..\Scripting\ScriptManager.h"

using namespace Utility;

WNDPROC	g_originalWndProc;

static CallbackList<TWndProcFn> g_wndProcHandlers;

static HWND g_hookedWindow = NULL;

// A console window is owned by conhost but reports the attached process, and it cannot be subclassed from here.
static bool IsConsoleWindow( HWND hwnd ) {

	if ( hwnd == GetConsoleWindow() ) {
		return true;
	}

	char className[64] = {};
	GetClassNameA( hwnd, className, sizeof( className ) );
	return strcmp( className, "ConsoleWindowClass" ) == 0 || strcmp( className, "PseudoConsoleWindow" ) == 0;
}

static BOOL CALLBACK FindProcessWindow( HWND hwnd, LPARAM lParam ) {

	DWORD processId = 0;
	GetWindowThreadProcessId( hwnd, &processId );

	if ( processId != GetCurrentProcessId() || !IsWindowVisible( hwnd ) || GetWindow( hwnd, GW_OWNER ) != NULL || IsConsoleWindow( hwnd ) ) {
		return TRUE;
	}

	*reinterpret_cast<HWND *>( lParam ) = hwnd;
	return FALSE;
}

// Without a grcWindow, the game window is this process's visible top-level window.
static HWND FindGameWindow() {

	HWND windowHandle = FindWindow( "grcWindow", NULL );
	if ( windowHandle == NULL ) {
		EnumWindows( FindProcessWindow, reinterpret_cast<LPARAM>( &windowHandle ) );
	}

	return windowHandle;
}

KeyState g_keyboardState[0xFF];

LRESULT APIENTRY InputHook::WndProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {

	g_wndProcHandlers.Dispatch( [&]( TWndProcFn handler ) { handler( uMsg, wParam, lParam ); } );

	if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {

		WndKeyEvent((DWORD)wParam, lParam & 0xFFFF, lParam >> 16 & 0xFF, lParam >> 24 & 1,
			uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP, lParam >> 30 & 1, uMsg == WM_SYSKEYUP || uMsg == WM_KEYUP);
	}

	return CallWindowProc( g_originalWndProc, hwnd, uMsg, wParam, lParam );
}

void InputHook::WndKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow)
{
	if (key < 0xFF)
	{
		g_keyboardState[key].lastEventTime = GetTickCount64();
		g_keyboardState[key].isWithAlt = isWithAlt;
		g_keyboardState[key].wasDownBefore = wasDownBefore;
		g_keyboardState[key].isUpNow = isUpNow;
	}

	ScriptManager::HandleKeyEvent(key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow);
}

bool InputHook::Initialize() {

	HWND windowHandle = NULL;
	while ( windowHandle == NULL ) {

		windowHandle = FindGameWindow();
		Sleep( 100 );
	}

	g_originalWndProc = (WNDPROC)SetWindowLongPtr( windowHandle, GWLP_WNDPROC, (LONG_PTR)WndProc );
	if ( g_originalWndProc == NULL ) {

		LOG_ERROR( "Failed to attach input hook" );
		return false;
	}

	g_hookedWindow = windowHandle;

	char className[64] = {}, title[128] = {};
	GetClassNameA( windowHandle, className, sizeof( className ) );
	GetWindowTextA( windowHandle, title, sizeof( title ) );
	LOG_PRINT( "Input hook attached: window 0x%p class \"%s\" title \"%s\", WndProc 0x%p", windowHandle, className, title, (DWORD_PTR)g_originalWndProc );
	return true;
}

void InputHook::RegisterWndProcHandler( TWndProcFn function ) {

	g_wndProcHandlers.Add( function );
}

void InputHook::UnregisterWndProcHandler( TWndProcFn function ) {

	g_wndProcHandlers.Remove( function );
}

void InputHook::ReleaseModule( HMODULE module ) {

	g_wndProcHandlers.ReleaseModule( module );
}

void InputHook::Remove() {

	if ( g_hookedWindow == NULL ) {
		return;
	}

	SetWindowLongPtr( g_hookedWindow, GWLP_WNDPROC, (LONG_PTR)g_originalWndProc );
	g_hookedWindow = NULL;
	LOG_DEBUG( "Removed input hook" );
}
