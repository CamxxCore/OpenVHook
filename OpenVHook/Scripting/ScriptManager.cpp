#include "ScriptManager.h"
#include "ScriptEngine.h"
#include "ScriptExtension.h"
#include "..\Utility\Log.h"
#include "..\Utility\General.h"
#include "..\Utility\Game.h"
#include "..\..\ASILoader\Core\LoadFailure.h"
#include "..\Input\InputHook.h"

#include <algorithm>
#include <atomic>

using namespace Utility;

ScriptManager g_scriptManager;

// The game can run its script update on more than one thread, so each ticking thread has its own return fiber.
static thread_local HANDLE	g_mainFiber;
static thread_local Script *	g_currentScript;

// Guards the script registry.
static std::mutex g_registryMutex;

// Held for a whole tick and for plugin reloads, so a plugin is never unloaded while one of its fibers can run. Scripts
// never take it, so they can still register and unregister scripts through the registry mutex.
static std::mutex g_tickMutex;

static uint64_t NowMilliseconds() {

	static const LONGLONG ticksPerMillisecond = [] { LARGE_INTEGER frequency; QueryPerformanceFrequency( &frequency ); return frequency.QuadPart / 1000; }();

	LARGE_INTEGER counter;
	QueryPerformanceCounter( &counter );
	return static_cast<uint64_t>( counter.QuadPart / ticksPerMillisecond );
}

void Script::Reset() {

	if ( m_fiber ) {
		DeleteFiber( m_fiber );
		m_fiber = nullptr;
	}
	m_wakeTime = 0;
	m_sleepingForever = false;
}

const Script * Script::Current() {

	return g_currentScript;
}

void Script::Tick() {

	ScriptExtension * const extension = ScriptExtension::Installed();

	if ( m_sleepingForever || NowMilliseconds() < m_wakeTime ) {
		if ( extension ) extension->OnScriptTicked( this, false );
		return;
	}

	// The engine may enter this tick on a different fiber of the same worker.
	g_mainFiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber( nullptr );
	if ( !g_mainFiber ) {
		return;
	}

	if ( m_fiber ) {

		g_currentScript = this;
		SwitchToFiber( m_fiber );
		g_currentScript = nullptr;

		if ( extension ) extension->OnScriptTicked( this, true );
	}

	else if (ScriptEngine::Get().IsPlaying()) {

		m_fiber = CreateFiber(NULL, [](LPVOID handler) {
			Script * script = reinterpret_cast<Script*>( handler );
			const char* script_name = "";
			__try {
				script_name = script->name.c_str();
				LOG_PRINT("Launching script %s", script_name);
				script->Run();
			} __except (EXCEPTION_EXECUTE_HANDLER) {
				// here we can not easily break & debug.
				// check dump at C:\Users\<UserName>\AppData\Local\CrashDumps\<game executable>.<PID>.dmp
				LOG_ERROR("Error in script->Run %s", script_name);
			}

			// A fiber's start routine must not return: that exits the game thread running it.
			for ( ;; ) {
				script->Yield( MAXDWORD );
			}
		}, this );
	}
}

void Script::Run() {

	m_callback();
}

void Script::Yield( uint32_t time ) {

	m_sleepingForever = time == MAXDWORD;
	m_wakeTime = NowMilliseconds() + time;
	SwitchToFiber( g_mainFiber );
}

size_t ScriptManager::RegistrationCount() {

	std::lock_guard lock( g_registryMutex );
	size_t count = 0;
	for ( const auto & pair : m_scripts ) count += pair.second.size();
	return count;
}

void ScriptManager::VisitScripts( void ( *visit )( const ScriptMap & ) ) {

	std::lock_guard tick( g_tickMutex );
	ScriptMap scripts;
	{
		std::lock_guard lock( g_registryMutex );
		scripts = m_scripts;
	}
	visit( scripts );
}

void ScriptManager::Tick() {

	VisitScripts( []( const ScriptMap & scripts ) {
		for ( const auto & pair : scripts ) {
			for ( const auto & script : pair.second ) {
				script->Tick();
			}
		}
	} );
}

bool ScriptManager::TickOne( const std::weak_ptr<Script> & registered ) {

	std::lock_guard tick( g_tickMutex );
	if ( auto script = registered.lock() ) {
		script->Tick();
		return !script->Finished();
	}
	return false;
}

void ScriptManager::Restart() {

	std::unique_lock<std::mutex> lock(g_registryMutex);

	for ( auto & pair : m_scripts ) {
		for ( auto & script : pair.second ) {
			script = std::make_shared<Script>( script->GetCallbackFunction(), script->name );
		}
	}
	m_scriptsChanged = true;
}

void ScriptManager::Update() {

	const ULONGLONG now = GetTickCount64();
	const KeyState & control = g_keyboardState[VK_CONTROL];
	KeyState & reloadKey = g_keyboardState['R'];

	if ( now - control.lastEventTime >= 5000 || control.isUpNow || now - reloadKey.lastEventTime >= 100 || !reloadKey.isUpNow ) {
		return;
	}
	reloadKey.lastEventTime = 0;

	const bool unloading = Count() != 0;
	ReloadScripts();

	// One beep for unloaded, three for loaded.
	for ( int i = 0; i < ( unloading ? 1 : 3 ); i++ ) {
		MessageBeep( 0 );
		Sleep( 200 );
	}
}

size_t ScriptManager::LoadScripts() {
	// A plugin's DllMain can come back here through the ASI loader; the flag is set first so that call returns at once.
	std::unique_lock<std::recursive_mutex> loadLock( m_loadMutex );
	if ( m_pluginsLoaded ) {
		return m_scriptNames.size();
	}
	m_pluginsLoaded = true;

	LOG_PRINT( "Loading *.asi plugins" );

	const auto loadPlugins = [&]( const std::string& asiFolder ) {

		const std::string asiSearchQuery = asiFolder + "\\*.asi";

		WIN32_FIND_DATAA fileData;
		HANDLE fileHandle = FindFirstFileA( asiSearchQuery.c_str(), &fileData );
		if ( fileHandle != INVALID_HANDLE_VALUE ) {

			do {

				const std::string pluginPath = asiFolder + "\\" + fileData.cFileName;

				LOG_PRINT( "Loading \"%s\"", pluginPath.c_str() );

				if (std::find(m_scriptNames.begin(), m_scriptNames.end(), fileData.cFileName) != m_scriptNames.end()) {
					LOG_DEBUG("\tSkip \"%s\"", fileData.cFileName);
					continue;
				}

				HMODULE module = LoadLibraryA( pluginPath.c_str() );
				if ( module ) {
					LOG_PRINT( "\tLoaded \"%s\" => 0x%p", fileData.cFileName, module );
				} else {
					const DWORD error = GetLastError();
					wchar_t reason[1024];
					LoadFailure::Describe( error, pluginPath.c_str(), reason, ARRAYSIZE( reason ) );
					LOG_ERROR( "\tFailed to load: error %lu, %ls", error, reason );
				}

			} while ( FindNextFileA( fileHandle, &fileData ) );

			FindClose( fileHandle );
		}
	};

	// Plugins sit beside OpenVHook or in its asi or plugins folder on every title; the ASI loader searches the same
	// places, starting from OPENVHOOK_ASI_DIR when that is set.
	char configured[MAX_PATH] = {};
	const DWORD length = GetEnvironmentVariableA( "OPENVHOOK_ASI_DIR", configured, sizeof( configured ) );
	const std::string pluginFolder = length != 0 && length < sizeof( configured ) ? configured : GetOurModuleFolder();
	loadPlugins( pluginFolder );
	loadPlugins( pluginFolder + "\\asi" );
	loadPlugins( pluginFolder + "\\plugins" );

	LOG_PRINT( "Finished loading *.asi plugins" );

	return m_scripts.size();
}

void ScriptManager::ReloadScripts() {

	std::unique_lock<std::mutex> tick(g_tickMutex);

	if ( Count() ) {
		LOG_PRINT( "Unloading .asi plugins..." );
		FreeScripts();
	} else {
		LOG_PRINT( "Reloading .asi plugins..." );
		std::unique_lock<std::recursive_mutex> loadLock( m_loadMutex );
		m_pluginsLoaded = false;
		LoadScripts();
	}
}

void ScriptManager::FreeScripts() {
	std::unique_lock<std::recursive_mutex> loadLock( m_loadMutex );

	ScriptMap scripts;
	{
		std::unique_lock<std::mutex> lock(g_registryMutex);
		scripts = m_scripts;
	}

	// Everything a plugin registered is released here, outside the loader lock FreeLibrary holds while the plugin detaches.
	for (auto && pair : scripts) {
		ScriptEngine::Get().GetOverlay().ReleaseModule( pair.first );
		InputHook::ReleaseModule( pair.first );
		FreeLibrary( pair.first );
	}

	std::unique_lock<std::mutex> lock(g_registryMutex);
	m_scripts.clear();
	m_scriptsChanged = true;
	m_scriptNames.clear();
	m_pluginsLoaded = false;
}

size_t ScriptManager::Count()
{
	return m_scriptNames.size();
}

void ScriptManager::AddScript( HMODULE module, void( *fn )( ) ) {
	
	std::unique_lock<std::mutex> lock(g_registryMutex); 

	const std::string moduleName = GetModuleFullName( module );
	const std::string shortName = GetFilename(moduleName);

	if (m_scripts.find( module ) == m_scripts.end())	
		LOG_PRINT("Registering script '%s' (0x%p!0x%p)", shortName.c_str(), module, fn);
	else 
		LOG_PRINT("Registering additional script thread '%s' (0x%p!0x%p)", shortName.c_str(), module, fn);

	if ( find(m_scriptNames.begin(), m_scriptNames.end(), 
		shortName ) == m_scriptNames.end() )
	{
		m_scriptNames.push_back( shortName );
	}

	m_scripts[module].push_back(std::make_shared<Script>( fn, shortName ));
	m_scriptsChanged = true;
}

void ScriptManager::RemoveScript( void( *fn )( ) ) {

	HMODULE module = NULL;
	{
		std::unique_lock<std::mutex> lock(g_registryMutex);
		for (auto & pair : m_scripts) {
			for (auto & script : pair.second) {
				if (script->GetCallbackFunction() == fn) {
					module = pair.first;
				}
			}
		}
	}

	if (module != NULL) {
		RemoveScript(module);
	}
}

void ScriptManager::RemoveScript( HMODULE module ) {

	std::unique_lock<std::mutex> lock(g_registryMutex);

	auto pair = m_scripts.find( module );
	if ( pair == m_scripts.end() ) {

		LOG_ERROR( "Could not find script for module 0x%p", module );
		return;
	}

	LOG_PRINT( "Unregistered script '%s'", GetModuleNameWithoutExtension( module ).c_str() );
	m_scripts.erase( pair );
	m_scriptsChanged = true;
}

static std::atomic<void ( * )( uint32_t )> g_threadWait;

void ScriptManager::SetThreadWait( void ( *wait )( uint32_t time ) ) {

	g_threadWait = wait;
}

void ScriptManager::Wait( uint32_t time ) {

	// A plugin thread can carry the game thread's thread-local storage, so the thread itself says whether it can
	// switch fibers.
	if ( !IsThreadAFiber() ) {
		if ( const auto wait = g_threadWait.load() ) {
			wait( time );
		} else {
			Sleep( time );
		}
		return;
	}

	// Off a script fiber there is nothing to yield to, so the calling thread waits instead.
	if ( g_currentScript == nullptr ) {
		Sleep( time );
		return;
	}

	g_currentScript->Yield( time );
}
