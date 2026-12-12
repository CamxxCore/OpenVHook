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

extern KeyState				g_keyboardState[];

namespace InputHook {

	bool					Initialize();

	void					Remove();

	void					RegisterWndProcHandler( TWndProcFn function );
	void					UnregisterWndProcHandler( TWndProcFn function );

	// Drops the handlers that live in the module; call before unloading it.
	void					ReleaseModule( HMODULE module );

	static LRESULT APIENTRY WndProc( HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

	void WndKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
}
