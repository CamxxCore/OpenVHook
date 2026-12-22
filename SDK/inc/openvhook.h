/*
	OpenVHook extensions to the Script Hook V SDK. Script Hook V does not export these, so a plugin that also runs
	under it looks them up with GetProcAddress on ScriptHookV.dll.
*/

#pragma once

#include <windows.h>
#include <cstdint>

#ifndef OPENVHOOK_API
#define OPENVHOOK_API __declspec( dllimport )
#endif

enum OpenVHookGame : int32_t {
	OPENVHOOK_GAME_UNKNOWN	= 0,
	OPENVHOOK_GAME_GTAV		= 1,
	OPENVHOOK_GAME_GTAVI	= 2,
};

// The caller sets size to sizeof( OpenVHookGameInfo ). OpenVHook fills at most that many bytes, so a caller built
// against an older, shorter layout keeps working.
struct OpenVHookGameInfo {
	uint32_t	size;
	int32_t		game;			// OpenVHookGame
	uint64_t	imageBase;		// The title's image, which a host program can map under another module name.
	uint64_t	imageSize;
	uint64_t	codeBegin;
	uint64_t	codeEnd;
	int32_t		gameVersion;	// eGameVersion; -1 when the SDK does not list the build.
	int32_t		build;			// File version 1.0.<build>.<patch>; 0 when the image carries none.
	int32_t		patch;
	int32_t		reserved;
	uint64_t	tlsAccessor;	// char ** ( * )( ) the title reads its TLS array through; 0 when it reads gs:[58h].
};

// FALSE until the title has been identified.
extern "C" OPENVHOOK_API BOOL OpenVHook_GetGameInfo( OpenVHookGameInfo * info );

// For a plugin that calls natives on threads of its own while its script fiber is blocked. A native that needs the
// game to advance calls the function on such a thread; it returns on that thread once the game ran for at least the
// given milliseconds. Null removes it.
extern "C" OPENVHOOK_API void OpenVHook_SetThreadWait( void ( *wait )( uint32_t milliseconds ) );

// Grand Theft Auto VI names an entity by a two-slot reference; a script built for Grand Theft Auto V holds an int
// handle for it. These convert between the two, for a plugin that calls natives of both games. FALSE and 0 for an
// entity that is gone, and on Grand Theft Auto V.
extern "C" OPENVHOOK_API BOOL OpenVHook_GetEntityReference( int handle, uint64_t * reference );
extern "C" OPENVHOOK_API int OpenVHook_GetEntityHandle( const uint64_t * reference );
