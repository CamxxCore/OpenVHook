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

// The one place OpenVHook waits. Each pass moves on whatever is still pending: the title appearing, the engine's
// startup steps, and the plugin reload key.
static DWORD WINAPI UpdateThread( LPVOID ) {

	bool titleIdentified = false;

	for ( ;; ) {

		const GameImage image = TryGetGameImage();
		if ( image.id == GameId::Unknown ) {
			Sleep( 100 );
			continue;
		}

		if ( !titleIdentified ) {
			titleIdentified = true;
			OnTitleIdentified( image );
		}

		ScriptEngine::Get().Update();
		g_scriptManager.Update();

		// Well inside the 100 ms window the reload key test allows.
		Sleep( 22 );
	}
}

// Plugins import OpenVHook, so unloading them during hot reload would otherwise unload it too. Pinned, it stays mapped
// for the life of the process and only detaches at process exit, when the hooked threads are already gone.
BOOL APIENTRY DllMain( HINSTANCE hModule, DWORD dwReason, LPVOID ) {

	if ( dwReason == DLL_PROCESS_ATTACH ) {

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
