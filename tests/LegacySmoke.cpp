// Read-only Story Mode check. A load alone never produces a PASS.
#include "../SDK/inc/natives.h"
#include <cstdio>
#include <string>

static HMODULE plugin;

static void ScriptMain() {
	wchar_t path[MAX_PATH];
	const DWORD size = GetModuleFileNameW( plugin, path, MAX_PATH );
	if ( !size || size >= MAX_PATH ) return;
	const std::wstring name = std::wstring( path, size ) + L".log";
	FILE * log = nullptr;
	if ( _wfopen_s( &log, name.c_str(), L"a" ) ) return;
	fprintf( log, "ENTER pid=%lu\n", GetCurrentProcessId() );
	fclose( log );

	const int version = getGameVersion();
	const unsigned start = GAMEPLAY::GET_GAME_TIMER();
	const int first = GAMEPLAY::GET_FRAME_COUNT();
	if ( _wfopen_s( &log, name.c_str(), L"a" ) ) return;
	fprintf( log, "START pid=%lu version=%d frame=%d timer=%u\n", GetCurrentProcessId(), version, first, start );
	fclose( log );

	scriptWait( 250 );
	const unsigned end = GAMEPLAY::GET_GAME_TIMER();
	const int last = GAMEPLAY::GET_FRAME_COUNT();
	const int hour = TIME::GET_CLOCK_HOURS();
	const bool ok = version >= 0 && version < VER_SIZE && version == getGameVersion()
		&& first > 0 && last > first && start != 0 && end > start && hour >= 0 && hour < 24;
	if ( _wfopen_s( &log, name.c_str(), L"a" ) ) return;
	fprintf( log, "%s pid=%lu version=%d frame=%d timer=%u hour=%d\n",
		ok ? "PASS" : "FAIL", GetCurrentProcessId(), version, last, end, hour );
	fclose( log );
}

BOOL APIENTRY DllMain( HMODULE module, DWORD reason, LPVOID ) {
	if ( reason == DLL_PROCESS_ATTACH ) {
		plugin = module;
		scriptRegister( module, ScriptMain );
	} else if ( reason == DLL_PROCESS_DETACH ) {
		scriptUnregister( module );
	}
	return TRUE;
}
