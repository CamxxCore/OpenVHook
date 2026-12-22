#include "InputHook.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include "..\Utility\Log.h"
#include "..\Utility\CallbackList.h"
#include "..\Utility\Hooking.h"

using namespace Utility;

WNDPROC	g_originalWndProc;

static CallbackList<TWndProcFn> g_wndProcHandlers;
static CallbackList<KeyboardHandler> g_keyboardHandlers;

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

static std::mutex g_deviceLock;
static bool g_messageDown[256];
static uint16_t g_presses[256];
static uint16_t g_releases[256];
static uint32_t g_wheelUp;
static uint32_t g_wheelDown;

// A cursor moved by raw mouse input, in client pixels, for while the title holds the system cursor at the window centre.
static float g_pointerX = -1.0f;
static float g_pointerY = -1.0f;

// Mouse movement since the hook attached, in the mouse's own counts.
static int64_t g_movedX = 0;
static int64_t g_movedY = 0;
static LONG g_absoluteX = 0;
static LONG g_absoluteY = 0;
static bool g_absoluteKnown = false;

// The WM_INPUT message this thread is handling, whose event is already tracked when the title reads it.
static thread_local HRAWINPUT t_trackedMessage = NULL;

// A script renews its lock every frame; a lock left alone for this long has lapsed.
static constexpr ULONGLONG LookLockMilliseconds = 250;
static std::atomic<ULONGLONG> g_lookLockedAt = 0;

// Raw input, window messages and the asynchronous key state report the same click at different moments, so once raw
// input arrives it alone says when a mouse button goes down or up.
static bool g_rawMouse = false;

// Call with g_deviceLock held.
static void MarkDown( WPARAM key, bool down ) {

	bool & held = g_messageDown[key & 0xFF];
	if ( held != down ) {
		( down ? g_presses : g_releases )[key & 0xFF]++;
	}
	held = down;
}

// Call with g_deviceLock held.
static void MarkRawButtons( USHORT flags, bool focused ) {

	static const struct { USHORT down; USHORT up; WPARAM key; } buttons[] = {
		{ RI_MOUSE_LEFT_BUTTON_DOWN, RI_MOUSE_LEFT_BUTTON_UP, VK_LBUTTON },
		{ RI_MOUSE_RIGHT_BUTTON_DOWN, RI_MOUSE_RIGHT_BUTTON_UP, VK_RBUTTON },
		{ RI_MOUSE_MIDDLE_BUTTON_DOWN, RI_MOUSE_MIDDLE_BUTTON_UP, VK_MBUTTON } };

	for ( const auto & button : buttons ) {
		if ( ( flags & button.down ) && focused ) {
			MarkDown( button.key, true );
		}
		if ( flags & button.up ) {
			MarkDown( button.key, false );
		}
	}
}

static decltype( &GetRawInputData ) g_getRawInputData = GetRawInputData;

static void TrackRawMouse( const RAWMOUSE & mouse ) {

	const HWND window = g_hookedWindow;
	RECT client;
	if ( window == NULL || !GetClientRect( window, &client ) || client.right <= 0 || client.bottom <= 0 ) {
		return;
	}

	std::lock_guard lock( g_deviceLock );
	g_rawMouse = true;
	MarkRawButtons( mouse.usButtonFlags, GetForegroundWindow() == window );

	if ( g_pointerX < 0.0f ) {
		g_pointerX = client.right * 0.5f;
		g_pointerY = client.bottom * 0.5f;
	}

	if ( mouse.usFlags & MOUSE_MOVE_ABSOLUTE ) {
		const bool desktop = ( mouse.usFlags & MOUSE_VIRTUAL_DESKTOP ) != 0;
		POINT point = {
			GetSystemMetrics( desktop ? SM_XVIRTUALSCREEN : 0 ) * desktop + MulDiv( mouse.lLastX, GetSystemMetrics( desktop ? SM_CXVIRTUALSCREEN : SM_CXSCREEN ), 65535 ),
			GetSystemMetrics( desktop ? SM_YVIRTUALSCREEN : 0 ) * desktop + MulDiv( mouse.lLastY, GetSystemMetrics( desktop ? SM_CYVIRTUALSCREEN : SM_CYSCREEN ), 65535 ) };
		if ( ScreenToClient( window, &point ) ) {
			g_movedX += g_absoluteKnown ? point.x - g_absoluteX : 0;
			g_movedY += g_absoluteKnown ? point.y - g_absoluteY : 0;
			g_absoluteX = point.x;
			g_absoluteY = point.y;
			g_absoluteKnown = true;
			g_pointerX = static_cast<float>( point.x );
			g_pointerY = static_cast<float>( point.y );
		}
	} else {
		g_movedX += mouse.lLastX;
		g_movedY += mouse.lLastY;
		g_pointerX += mouse.lLastX;
		g_pointerY += mouse.lLastY;
	}

	g_pointerX = std::clamp( g_pointerX, 0.0f, static_cast<float>( client.right ) );
	g_pointerY = std::clamp( g_pointerY, 0.0f, static_cast<float>( client.bottom ) );
}

// Shows a reader a mouse that stays where it was when the look was locked. A host can steer the camera from its own
// raw input, past the title's controls and past the natives that disable them.
static void HoldMouse( RAWMOUSE & mouse ) {

	static thread_local LONG heldX = 0;
	static thread_local LONG heldY = 0;

	const bool locked = GetTickCount64() - g_lookLockedAt < LookLockMilliseconds;
	if ( mouse.usFlags & MOUSE_MOVE_ABSOLUTE ) {
		if ( locked ) {
			mouse.lLastX = heldX;
			mouse.lLastY = heldY;
		}
		heldX = mouse.lLastX;
		heldY = mouse.lLastY;
	} else if ( locked ) {
		mouse.lLastX = 0;
		mouse.lLastY = 0;
	}
}

void InputHook::LockLook() {

	g_lookLockedAt = GetTickCount64();
}

// Raw mouse input goes to the one window a process registers for it, which can belong to a host's own input thread,
// so movement is taken from whichever thread reads it.
static UINT WINAPI ReadRawInputData( HRAWINPUT handle, UINT command, LPVOID data, PUINT size, UINT headerSize ) {

	const UINT read = g_getRawInputData( handle, command, data, size, headerSize );

	if ( command == RID_INPUT && data != NULL && read != static_cast<UINT>( -1 ) && read >= sizeof( RAWINPUTHEADER ) + sizeof( RAWMOUSE ) ) {
		RAWINPUT & input = *static_cast<RAWINPUT *>( data );
		if ( input.header.dwType == RIM_TYPEMOUSE ) {
			if ( handle != t_trackedMessage ) {
				TrackRawMouse( input.data.mouse );
			}
			HoldMouse( input.data.mouse );
		}
	}

	return read;
}

static void ReadRawMessage( LPARAM lParam ) {

	RAWINPUT input;
	UINT size = sizeof( input );
	ReadRawInputData( reinterpret_cast<HRAWINPUT>( lParam ), RID_INPUT, &input, &size, sizeof( RAWINPUTHEADER ) );
}

static void SetDown( WPARAM key, bool down ) {

	std::lock_guard lock( g_deviceLock );
	MarkDown( key, down );
}

static void SetButtonDown( WPARAM key, bool down ) {

	std::lock_guard lock( g_deviceLock );
	if ( !g_rawMouse ) {
		MarkDown( key, down );
	}
}

static void TrackDevices( UINT uMsg, WPARAM wParam, LPARAM lParam ) {

	switch ( uMsg ) {

		case WM_KEYDOWN:
		case WM_SYSKEYDOWN:		SetDown( wParam, true ); break;
		case WM_KEYUP:
		case WM_SYSKEYUP:		SetDown( wParam, false ); break;
		case WM_LBUTTONDOWN:	SetButtonDown( VK_LBUTTON, true ); break;
		case WM_LBUTTONUP:		SetButtonDown( VK_LBUTTON, false ); break;
		case WM_RBUTTONDOWN:	SetButtonDown( VK_RBUTTON, true ); break;
		case WM_RBUTTONUP:		SetButtonDown( VK_RBUTTON, false ); break;
		case WM_MBUTTONDOWN:	SetButtonDown( VK_MBUTTON, true ); break;
		case WM_MBUTTONUP:		SetButtonDown( VK_MBUTTON, false ); break;

		case WM_MOUSEWHEEL: {
			std::lock_guard lock( g_deviceLock );
			( GET_WHEEL_DELTA_WPARAM( wParam ) > 0 ? g_wheelUp : g_wheelDown )++;
			break;
		}

		// A key released while another window has the focus sends no message here.
		case WM_KILLFOCUS: {
			std::lock_guard lock( g_deviceLock );
			std::fill( std::begin( g_messageDown ), std::end( g_messageDown ), false );
			break;
		}
	}
}

void InputHook::ReadDevices( DeviceState & state ) {

	const bool focused = g_hookedWindow != NULL && GetForegroundWindow() == g_hookedWindow;

	{
		std::lock_guard lock( g_deviceLock );

		// The title can read its mouse as raw input unseen here and get no button messages.
		if ( focused && !g_rawMouse ) {
			for ( int key : { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON } ) {
				MarkDown( key, ( GetAsyncKeyState( key ) & 0x8000 ) != 0 );
			}
		}

		for ( int key = 0; key < 256; key++ ) {
			state.down[key] = g_messageDown[key];
			state.presses[key] = g_presses[key];
			state.releases[key] = g_releases[key];
		}
		state.movedX = g_movedX;
		state.movedY = g_movedY;
		state.wheelUp = g_wheelUp;
		state.wheelDown = g_wheelDown;
	}

	state.cursorX = 0.5f;
	state.cursorY = 0.5f;

	POINT cursor;
	RECT client;
	if ( g_hookedWindow != NULL && GetCursorPos( &cursor ) && ScreenToClient( g_hookedWindow, &cursor ) && GetClientRect( g_hookedWindow, &client )
		&& client.right > 0 && client.bottom > 0 ) {
		// While it plays, the title hides the system cursor and keeps pulling it back to the centre, where its place
		// says nothing; the pointer then moves by raw mouse input alone.
		CURSORINFO info = { sizeof( info ) };
		const bool hidden = GetCursorInfo( &info ) && ( ( info.flags & CURSOR_SHOWING ) == 0 || info.hCursor == NULL );

		std::lock_guard lock( g_deviceLock );
		if ( !hidden || g_pointerX < 0.0f ) {
			g_pointerX = static_cast<float>( cursor.x );
			g_pointerY = static_cast<float>( cursor.y );
		}
		state.cursorX = std::clamp( g_pointerX / client.right, 0.0f, 1.0f );
		state.cursorY = std::clamp( g_pointerY / client.bottom, 0.0f, 1.0f );
	}
}

LRESULT APIENTRY InputHook::WndProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam ) {

	if ( uMsg == WM_INPUT ) {
		ReadRawMessage( lParam );
		t_trackedMessage = reinterpret_cast<HRAWINPUT>( lParam );
	}

	g_wndProcHandlers.Dispatch( [&]( TWndProcFn handler ) { handler( uMsg, wParam, lParam ); } );

	TrackDevices( uMsg, wParam, lParam );

	if (uMsg == WM_KEYDOWN || uMsg == WM_KEYUP || uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP) {

		WndKeyEvent((DWORD)wParam, lParam & 0xFFFF, lParam >> 16 & 0xFF, lParam >> 24 & 1,
			uMsg == WM_SYSKEYDOWN || uMsg == WM_SYSKEYUP, lParam >> 30 & 1, uMsg == WM_SYSKEYUP || uMsg == WM_KEYUP);
	}

	const LRESULT result = CallWindowProc( g_originalWndProc, hwnd, uMsg, wParam, lParam );
	if ( uMsg == WM_INPUT ) {
		t_trackedMessage = NULL;
	}
	return result;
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

	g_keyboardHandlers.Dispatch( [&]( KeyboardHandler handler ) {
		handler( key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow );
	} );
}

StartupStatus InputHook::Attach() {

	const HWND windowHandle = FindGameWindow();
	if ( windowHandle == NULL ) {
		return StartupStatus::Pending;
	}

	g_originalWndProc = (WNDPROC)SetWindowLongPtr( windowHandle, GWLP_WNDPROC, (LONG_PTR)WndProc );
	if ( g_originalWndProc == NULL ) {

		LOG_ERROR( "Failed to attach input hook" );
		return StartupStatus::Failed;
	}

	g_hookedWindow = windowHandle;

	if ( !Utility::CreateHook( g_getRawInputData, &ReadRawInputData ) || !Utility::ApplyHooks() ) {
		LOG_WARNING( "Mouse movement is read from the title's window messages alone" );
	}

	char className[64] = {}, title[128] = {};
	GetClassNameA( windowHandle, className, sizeof( className ) );
	GetWindowTextA( windowHandle, title, sizeof( title ) );
	LOG_PRINT( "Input hook attached: window 0x%p class \"%s\" title \"%s\", WndProc 0x%p", windowHandle, className, title, (DWORD_PTR)g_originalWndProc );
	return StartupStatus::Done;
}

void InputHook::RegisterWndProcHandler( TWndProcFn function ) {

	g_wndProcHandlers.Add( function );
}

void InputHook::UnregisterWndProcHandler( TWndProcFn function ) {

	g_wndProcHandlers.Remove( function );
}

void InputHook::RegisterKeyboardHandler( KeyboardHandler function ) {

	g_keyboardHandlers.Add( function );
}

void InputHook::UnregisterKeyboardHandler( KeyboardHandler function ) {

	g_keyboardHandlers.Remove( function );
}

void InputHook::ReleaseModule( HMODULE module ) {

	g_wndProcHandlers.ReleaseModule( module );
	g_keyboardHandlers.ReleaseModule( module );
}

void InputHook::Remove() {

	if ( g_hookedWindow == NULL ) {
		return;
	}

	SetWindowLongPtr( g_hookedWindow, GWLP_WNDPROC, (LONG_PTR)g_originalWndProc );
	g_hookedWindow = NULL;
	LOG_DEBUG( "Removed input hook" );
}
