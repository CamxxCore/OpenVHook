#include "Input\InputHook.h"
#include "Scripting\ScriptEngine.h"
#include "Scripting\ScriptManager.h"
#include "Utility\Console.h"
#include "Utility\General.h"
#include "Utility\GameImage.h"
#include "Utility\Pattern.h"
#include "Utility\Thread.h"

using namespace Utility;

static std::atomic<bool> g_pluginLoadDeferred;

// The ASI loader calls this and loads the plugins itself when it returns FALSE. Until the title is known the load is left
// to the initialization thread: a plugin that calls back from its DllMain would otherwise wait here for the title.
extern "C" __declspec( dllexport ) BOOL OpenVHook_EnsureASILoaded() {

	switch ( TryGetGameImage().id ) {
		case GameId::GTAV:		return FALSE;
		case GameId::Unknown:	g_pluginLoadDeferred = true; break;
		default:				g_scriptManagerThread.LoadScripts(); break;
	}
	return TRUE;
}

static Thread reloadPluginThread = Thread([](ThreadState*) {

	if (GetTickCount64() - g_keyboardState[VK_CONTROL].lastEventTime < 5000 && !g_keyboardState[VK_CONTROL].isUpNow &&
		GetTickCount64() - g_keyboardState['R'].lastEventTime < 100 && g_keyboardState['R'].isUpNow)
	{
		g_keyboardState[0x52].lastEventTime = 0;

		const bool unloading = g_scriptManagerThread.Count() != 0;
		g_scriptManagerThread.ReloadScripts();

		for (int i = 0; i < ( unloading ? 1 : 3 ); i++) {
			MessageBeep(0);
			Sleep(200);
		}
	}

	// Well inside the 100 ms window the key test above allows.
	Sleep( 22 );
});

static Thread initThread = Thread([](ThreadState* ts) {
	ts->shouldExit = 1;

#ifdef _DEBUG
	GetConsole()->Allocate();
#endif

	LOG_PRINT( "Initializing..." );

	const GameImage & image = GetGameImage();
	LOG_PRINT( "Game image: %s at 0x%p", GameIdToString( image.id ), reinterpret_cast<void *>( image.base ) );

	// On Grand Theft Auto VI plugins load before anything waits on the game.
	const bool loadPluginsFirst = image.id == GameId::GTAVI || g_pluginLoadDeferred;
	if ( loadPluginsFirst ) {
		g_scriptManagerThread.LoadScripts();
	}

	if ( !InputHook::Initialize() ) {

		LOG_ERROR( "Failed to initialize InputHook" );
		return;
	}

	ScriptEngine & engine = ScriptEngine::Get();
	if ( !engine.Initialize() ) {

		LOG_ERROR( "Failed to initialize ScriptEngine" );

		if ( loadPluginsFirst ) {
			reloadPluginThread.Run();
		}
		return;
	}

	engine.AttachThread( &g_scriptManagerThread );

	LOG_PRINT( "Initialization finished" );

	reloadPluginThread.Run();
});

// Plugins import OpenVHook, so unloading them during hot reload would otherwise unload it too. Pinned, it stays mapped
// for the life of the process and only detaches at process exit, when the hooked threads are already gone.
BOOL APIENTRY DllMain( HINSTANCE hModule, DWORD dwReason, LPVOID ) {

	if ( dwReason == DLL_PROCESS_ATTACH ) {

		HMODULE pinned = NULL;
		GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCSTR>( &DllMain ), &pinned );
		SetOurModuleHandle( hModule );

		// The title and its engine are established here when the title is already present, and by the
		// initialization thread once it appears otherwise.
		if ( TryGetGameImage().id != GameId::Unknown ) {
			ScriptEngine::Get();
		}

		initThread.Run();
	}

	return TRUE;
}
