#include "ScriptManager.h"
#include "ScriptEngine.h"
#include "..\Utility\Log.h"
#include "..\Utility\General.h"
#include "..\Utility\CallbackList.h"
#include "..\Utility\GameImage.h"
#include "..\Input\InputHook.h"

#include <intrin.h>

using namespace Utility;

#define DLL_EXPORT __declspec( dllexport )

// Declared by the SDK; named here only for the exported signature of getGameVersion.
enum eGameVersion : int;

ScriptManagerThread g_scriptManagerThread;

// The game can run its script update on more than one thread, so each ticking thread has its own return fiber.
static thread_local HANDLE	g_mainFiber;
static thread_local Script *	g_currentScript;

typedef void( *KeyboardHandler )( DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow );

static CallbackList<KeyboardHandler> g_keyboardHandlers;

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

void Script::Tick() {

	if ( g_mainFiber == nullptr ) {
		g_mainFiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber( nullptr );
	}

	if ( m_sleepingForever || NowMilliseconds() < m_wakeTime ) {
		return;
	}

	if ( m_fiber ) {

		g_currentScript = this;
		SwitchToFiber( m_fiber );
		g_currentScript = nullptr;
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

void ScriptManagerThread::DoRun() {

	std::unique_lock<std::mutex> tick(g_tickMutex);

	ScriptMap scripts;
	{
		std::unique_lock<std::mutex> lock(g_registryMutex);
		scripts = m_scripts;
	}

	for ( auto & pair : scripts ) {
		for ( auto & script : pair.second ) {
			script->Tick();
		}	
	}
}

void ScriptManagerThread::Reset( uint32_t scriptHash, void * pArgs, uint32_t argCount ) {

	// Collect all scripts
	ScriptMap scripts;

	for ( auto && pair : m_scripts ) {
		scripts[pair.first] = pair.second;
	}

	// Clear the scripts
	m_scripts.clear();

	// Start all scripts
	for ( auto && pair : scripts ) {
		for ( auto & script : pair.second ) {
			AddScript( pair.first, script->GetCallbackFunction() );
		}
	}

	ScriptThread::Reset( scriptHash, pArgs, argCount );
}

size_t ScriptManagerThread::LoadScripts() {
	// A plugin's DllMain can come back here through the ASI loader; the flag is set first so that call returns at once.
	std::unique_lock<std::recursive_mutex> loadLock( m_loadMutex );
	if ( m_pluginsLoaded ) {
		return m_scriptNames.size();
	}
	m_pluginsLoaded = true;

	LOG_PRINT( "Loading *.asi plugins" );

	const auto loadPlugins = [&]( const std::string& asiFolder, const char * pattern ) {

		const std::string asiSearchQuery = asiFolder + "\\" + pattern;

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
					DWORD errorMessageID = ::GetLastError();
					if ( errorMessageID == 0 )
						LOG_ERROR( "\tFailed to load" );

					LPSTR messageBuffer = nullptr;
					size_t size = FormatMessageA( FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
												  NULL, errorMessageID, MAKELANGID( LANG_NEUTRAL, SUBLANG_DEFAULT ), ( LPSTR )&messageBuffer, 0, NULL );

					std::string message( messageBuffer, size );

					//Free the buffer.
					LocalFree( messageBuffer );
					LOG_ERROR( "\tFailed to load: %s", message.c_str() );
				}

			} while ( FindNextFileA( fileHandle, &fileData ) );

			FindClose( fileHandle );
		}
	};

	// On Grand Theft Auto VI plugins live in the scripts folder next to OpenVHook.
	if ( TryGetGameImage().id != GameId::GTAV ) {

		const std::string scriptsFolder = GetOurModuleFolder() + "\\scripts";
		loadPlugins( scriptsFolder, "*.asi" );
		loadPlugins( scriptsFolder, "*.dll" );
	} else {

		// The ASI loader's own first choice of folder.
		char configured[MAX_PATH] = {};
		const DWORD length = GetEnvironmentVariableA( "OPENVHOOK_ASI_DIR", configured, sizeof( configured ) );
		const std::string pluginFolder = length != 0 && length < sizeof( configured ) ? configured : GetRunningExecutableFolder();
		loadPlugins( pluginFolder, "*.asi" );
		loadPlugins( pluginFolder + "\\asi", "*.asi" );
	}

	LOG_PRINT( "Finished loading *.asi plugins" );

	return m_scripts.size();
}

void ScriptManagerThread::ReloadScripts() {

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

void ScriptManagerThread::FreeScripts() {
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
		g_keyboardHandlers.ReleaseModule( pair.first );
		FreeLibrary( pair.first );
	}

	std::unique_lock<std::mutex> lock(g_registryMutex);
	m_scripts.clear();
	m_scriptNames.clear();
	m_pluginsLoaded = false;
}

size_t ScriptManagerThread::Count()
{
	return m_scriptNames.size();
}

void ScriptManagerThread::AddScript( HMODULE module, void( *fn )( ) ) {
	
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
}

void ScriptManagerThread::RemoveScript( void( *fn )( ) ) {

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

void ScriptManagerThread::RemoveScript( HMODULE module ) {

	std::unique_lock<std::mutex> lock(g_registryMutex);

	auto pair = m_scripts.find( module );
	if ( pair == m_scripts.end() ) {

		LOG_ERROR( "Could not find script for module 0x%p", module );
		return;
	}

	LOG_PRINT( "Unregistered script '%s'", GetModuleNameWithoutExtension( module ).c_str() );
	m_scripts.erase( pair );
}

void DLL_EXPORT scriptWait( unsigned long waitTime ) {

	// Off a script fiber there is nothing to yield to, so the calling thread waits instead.
	if ( g_currentScript == nullptr ) {
		Sleep( waitTime );
		return;
	}

	g_currentScript->Yield( waitTime );
}

void DLL_EXPORT scriptRegister( HMODULE module, void( *function )( ) ) {

	g_scriptManagerThread.AddScript( module, function );
}

void DLL_EXPORT scriptRegisterAdditionalThread(HMODULE module, void(*function)()) {

	g_scriptManagerThread.AddScript(module, function);
}

void DLL_EXPORT scriptUnregister( void( *function )( ) ) {

	g_scriptManagerThread.RemoveScript( function );
}

void DLL_EXPORT scriptUnregister( HMODULE module ) {
	
	g_scriptManagerThread.RemoveScript( module );
}

eGameVersion DLL_EXPORT getGameVersion() {

	return static_cast<eGameVersion>( ScriptEngine::Get().GetGameVersion() );
}

// A native call is nativeInit, any number of nativePush64, then nativeCall.
static ScriptManagerContext g_nativeContext;
static uint64_t g_nativeHash;

void DLL_EXPORT nativeInit( uint64_t hash ) {

	g_nativeContext.Reset();
	g_nativeHash = hash;
}

void DLL_EXPORT nativePush64( uint64_t value ) {

	g_nativeContext.Push( value );
}

DLL_EXPORT uint64_t * nativeCall() {

	return ScriptEngine::Get().CallNative( g_nativeHash, g_nativeContext );
}

void DLL_EXPORT keyboardHandlerRegister( KeyboardHandler function ) {

	g_keyboardHandlers.Add( function );
}

void DLL_EXPORT keyboardHandlerUnregister( KeyboardHandler function ) {

	g_keyboardHandlers.Remove( function );
}

void ScriptManager::HandleKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow) {

	g_keyboardHandlers.Dispatch( [&]( KeyboardHandler handler ) {
		handler( key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow );
	} );
}

DLL_EXPORT uint64_t* getGlobalPtr(int index)
{
	return ScriptEngine::Get().GetGlobal(index);
}

BYTE DLL_EXPORT *getScriptHandleBaseAddress(int handle) {

	return ScriptEngine::Get().GetEntityAddress(handle);
}

int DLL_EXPORT worldGetAllVehicles(int* array, int arraySize) {

	return ScriptEngine::Get().GetEntities(EntityKind::Vehicle, array, arraySize);
}

int DLL_EXPORT worldGetAllPeds(int* array, int arraySize) {

	return ScriptEngine::Get().GetEntities(EntityKind::Ped, array, arraySize);
}

int DLL_EXPORT worldGetAllObjects(int* array, int arraySize) {

	return ScriptEngine::Get().GetEntities(EntityKind::Object, array, arraySize);
}

int DLL_EXPORT worldGetAllPickups(int* array, int arraySize) {

	return ScriptEngine::Get().GetEntities(EntityKind::Pickup, array, arraySize);
}

static HMODULE CallerModule(void* returnAddress) {

	HMODULE caller = NULL;
	GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(returnAddress), &caller);
	return caller;
}

// A texture belongs to the module that created it and is released with it.
DLL_EXPORT int createTexture(const char* fileName)
{
	return ScriptEngine::Get().GetOverlay().CreateTexture(fileName, CallerModule(_ReturnAddress()));
}

DLL_EXPORT int createTextureFromMemory(const void* rgba, int width, int height)
{
	return ScriptEngine::Get().GetOverlay().CreateTexture(rgba, width, height, CallerModule(_ReturnAddress()));
}

DLL_EXPORT bool updateTexture(int id, const void* rgba, int width, int height)
{
	return ScriptEngine::Get().GetOverlay().UpdateTexture(id, rgba, width, height, CallerModule(_ReturnAddress()));
}

DLL_EXPORT void drawTexture(int id, int index, int level, int time,
	float sizeX, float sizeY, float centerX, float centerY,
	float posX, float posY, float rotation, float screenHeightScaleFactor,
	float r, float g, float b, float a)
{
	ScriptEngine::Get().GetOverlay().DrawTexture(id, index, level, time,
		sizeX, sizeY, centerX, centerY,
		posX, posY, rotation, screenHeightScaleFactor,
		r, g, b, a);
}

DLL_EXPORT void WndProcHandlerRegister(TWndProcFn function)
{
	InputHook::RegisterWndProcHandler(function);
}

DLL_EXPORT void WndProcHandlerUnregister(TWndProcFn function)
{
	InputHook::UnregisterWndProcHandler(function);
}

DLL_EXPORT void presentCallbackRegister(PresentCallback cb)
{
	ScriptEngine::Get().GetOverlay().AddCallback(cb);
}

DLL_EXPORT void presentCallbackUnregister(PresentCallback cb)
{
	ScriptEngine::Get().GetOverlay().RemoveCallback(cb);
}
