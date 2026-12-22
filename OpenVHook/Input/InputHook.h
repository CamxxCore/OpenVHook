#pragma once

#include "..\OpenVHook.h"

struct KeyState
{
	ULONGLONG lastEventTime;
	BOOL isWithAlt;
	BOOL wasDownBefore;
	BOOL isUpNow;
};

typedef void(*TWndProcFn)(UINT, WPARAM, LPARAM);
typedef void(*KeyboardHandler)(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);

extern KeyState				g_keyboardState[];

namespace InputHook {

	// Subclasses the title's window; Pending until the title has made one.
	StartupStatus			Attach();

	void					Remove();

	void					RegisterWndProcHandler( TWndProcFn function );
	void					UnregisterWndProcHandler( TWndProcFn function );
	void					RegisterKeyboardHandler( KeyboardHandler function );
	void					UnregisterKeyboardHandler( KeyboardHandler function );

	// Drops the handlers that live in the module; call before unloading it.
	void					ReleaseModule( HMODULE module );

	static LRESULT APIENTRY WndProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	// The keyboard and mouse as the title's window sees them.
	struct DeviceState {
		bool		down[256];		// keys and mouse buttons, by virtual key
		uint16_t	presses[256];	// how often each has gone down since the hook attached, so a tap between two reads counts
		uint16_t	releases[256];	// and come up
		float		cursorX;		// the cursor in the client area, 0 to 1 from the left
		float		cursorY;		// and from the top
		uint32_t	wheelUp;		// wheel notches away from the user since the hook attached
		uint32_t	wheelDown;		// and towards the user
	};

	void					ReadDevices( DeviceState & state );

	void WndKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
}
