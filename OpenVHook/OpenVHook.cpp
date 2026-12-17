#include "Input\InputHook.h"
#include "Scripting\ScriptEngine.h"
#include "Scripting\ScriptManager.h"
#include "Utility\Game.h"
#include "Utility\General.h"
#include "Utility\Log.h"

#include <atomic>

using namespace Utility;

static std::atomic<bool> g_pluginLoadDeferred;

// The ASI loader calls this and loads the plugins itself when it returns FALSE. Until the title is known the load is left
// to the update thread: a plugin that calls back from its DllMain would otherwise wait here for the title.
extern "C" __declspec( dllexport ) BOOL OpenVHook_EnsureASILoaded() {

	switch ( TryGetGameImage().id ) {
		case GameId::GTAV:		return FALSE;
		case GameId::Unknown:	g_pluginLoadDeferred = true; break;
		default:				g_scriptManager.LoadScripts(); break;
	}
	return TRUE;
}

static void OnTitleIdentified( const GameImage & image ) {

#ifdef _DEBUG
	GetConsole()->Allocate();
#endif

	LOG_PRINT( "Game image: %s at 0x%p", GameIdToString( image.id ), reinterpret_cast<void *>( image.base ) );

	// On Grand Theft Auto VI plugins load before anything waits on the game.
	if ( image.id == GameId::GTAVI || g_pluginLoadDeferred ) {
		g_scriptManager.LoadScripts();
	}
}

// The one place OpenVHook waits: for the title to appear, then on each pass for whatever is still pending of the
// engine's startup steps and the plugin reload key.
static DWORD WINAPI UpdateThread( LPVOID ) {

	OnTitleIdentified( GetGameImage() );
	ScriptEngine::Get().PrepareScriptPool();

	for ( ;; ) {

		ScriptEngine::Get().Update();
		g_scriptManager.Update();

		// Well inside the 100 ms window the reload key test allows.
		Sleep( 22 );
	}
}

// One copy serves the process. The name holds the process id, and the handle stays open for the life of the process.
static bool IsFirstCopy() {

	char name[64];
	sprintf_s( name, "Local\\OpenVHook-%lu", GetCurrentProcessId() );
	const HANDLE marker = CreateMutexA( NULL, FALSE, name );
	const DWORD error = GetLastError();
	if ( marker != NULL && error == ERROR_ALREADY_EXISTS ) {
		CloseHandle( marker );
	}

	// Access is denied only to a marker that exists.
	return error != ERROR_ALREADY_EXISTS && error != ERROR_ACCESS_DENIED;
}

// Plugins import OpenVHook, so unloading them during hot reload would otherwise unload it too. Pinned, it stays mapped
// for the life of the process and only detaches at process exit, when the hooked threads are already gone.
BOOL APIENTRY DllMain( HINSTANCE hModule, DWORD dwReason, LPVOID ) {

	if ( dwReason == DLL_PROCESS_ATTACH ) {

		// Refusing the load keeps a second copy from hooking what the first has hooked.
		if ( !IsFirstCopy() ) {
			OutputDebugStringA( "OpenVHook: another copy is already loaded in this process; this one does not load\n" );
			return FALSE;
		}

		HMODULE pinned = NULL;
		GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCSTR>( &DllMain ), &pinned );
		SetOurModuleHandle( hModule );

		// The title and its engine are established here when the title is already present, and by the update thread
		// once it appears otherwise.
		if ( TryGetGameImage().id != GameId::Unknown ) {
			ScriptEngine::Get();
		}

		const HANDLE updateThread = CreateThread( NULL, 0, &UpdateThread, NULL, 0, NULL );
		if ( updateThread != NULL ) {
			SetThreadPriorityBoost( updateThread, TRUE );
			CloseHandle( updateThread );
		}
	}

	return TRUE;
}
