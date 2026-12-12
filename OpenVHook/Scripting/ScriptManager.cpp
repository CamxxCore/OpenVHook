#include "ScriptManager.h"
#include "ScriptEngine.h"
#include "..\Utility\Log.h"
#include "..\Utility\General.h"
#include "..\Utility\GameImage.h"
#include "..\Input\InputHook.h"

#include <intrin.h>

using namespace Utility;

#define DLL_EXPORT __declspec( dllexport )

// Declared by the SDK; named here only for the exported signature of getGameVersion.
enum eGameVersion : int;

ScriptManagerThread g_ScriptManagerThread;

// The game can run its script update on more than one thread, so each ticking thread has its own return fiber.
static thread_local HANDLE	mainFiber;
static Script *				currentScript;

// Guards the script registry.
static std::mutex registryMutex;

// Held for a whole tick and for plugin reloads, so a plugin is never unloaded while one of its fibers can run. Scripts
// never take it, so they can still register and unregister scripts through the registry mutex.
static std::mutex tickMutex;

static uint64_t NowMilliseconds() {

	static const LONGLONG ticksPerMillisecond = [] { LARGE_INTEGER frequency; QueryPerformanceFrequency( &frequency ); return frequency.QuadPart / 1000; }();

	LARGE_INTEGER counter;
	QueryPerformanceCounter( &counter );
	return static_cast<uint64_t>( counter.QuadPart / ticksPerMillisecond );
}

void Script::Tick() {

	if ( mainFiber == nullptr ) {
		mainFiber = IsThreadAFiber() ? GetCurrentFiber() : ConvertThreadToFiber( nullptr );
	}

	if ( sleepingForever || NowMilliseconds() < wakedAt ) {
		return;
	}

	if ( scriptFiber ) {

		currentScript = this;
		SwitchToFiber( scriptFiber );
		currentScript = nullptr;
	}

	else if (ScriptEngine::Get().IsPlaying()) {

		scriptFiber = CreateFiber(NULL, [](LPVOID handler) {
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

	callbackFunction();
}

void Script::Yield( uint32_t time ) {

	sleepingForever = time == MAXDWORD;
	wakedAt = NowMilliseconds() + time;
	SwitchToFiber( mainFiber );
}

void ScriptManagerThread::DoRun() {

	std::unique_lock<std::mutex> tick(tickMutex);

	scriptMap thisIterScripts;
	{
		std::unique_lock<std::mutex> lock(registryMutex);
		thisIterScripts = m_scripts;
	}

	for ( auto & pair : thisIterScripts ) {
		for ( auto & script : pair.second ) {
			script->Tick();
		}	
	}
}

eThreadState ScriptManagerThread::Reset( uint32_t scriptHash, void * pArgs, uint32_t argCount ) {

	// Collect all scripts
	scriptMap tempScripts;

	for ( auto && pair : m_scripts ) {
		tempScripts[pair.first] = pair.second;
	}

	// Clear the scripts
	m_scripts.clear();

	// Start all scripts
	for ( auto && pair : tempScripts ) {
		for ( auto & script : pair.second ) {
			AddScript( pair.first, script->GetCallbackFunction() );
		}
	}

	return ScriptThread::Reset( scriptHash, pArgs, argCount );
}

size_t ScriptManagerThread::LoadScripts() {
	std::unique_lock<std::mutex> loadLock( m_loadMutex );
	if ( m_pluginsLoaded ) {
		return m_scriptNames.size();
	}
	
	assert(m_scripts.empty());
	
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

		const std::string currentFolder = GetRunningExecutableFolder();
		loadPlugins( currentFolder, "*.asi" );
		loadPlugins( currentFolder + "\\asi", "*.asi" );
	}

	LOG_PRINT( "Finished loading *.asi plugins" );

	assert(m_scripts.size() == m_scriptNames.size());
	m_pluginsLoaded = true;

	return m_scripts.size();
}

void ScriptManagerThread::ReloadScripts() {

	std::unique_lock<std::mutex> tick(tickMutex);

	if ( Count() ) {
		LOG_PRINT( "Unloading .asi plugins..." );
		FreeScripts();
	} else {
		LOG_PRINT( "Reloading .asi plugins..." );
		LoadScripts();
	}
}

void ScriptManagerThread::FreeScripts() {
	std::unique_lock<std::mutex> loadLock( m_loadMutex );

	scriptMap tempScripts;
	{
		std::unique_lock<std::mutex> lock(registryMutex);
		tempScripts = m_scripts;
	}

	// Present callbacks and textures are released here, outside the loader lock FreeLibrary holds while the plugin detaches.
	for (auto && pair : tempScripts) {
		ScriptEngine::Get().GetOverlay().ReleaseModule( pair.first );
		FreeLibrary( pair.first );
	}

	std::unique_lock<std::mutex> lock(registryMutex);
	m_scripts.clear();
	m_scriptNames.clear();
	m_pluginsLoaded = false;
}

size_t ScriptManagerThread::Count()
{
	return m_scriptNames.size();
}

void ScriptManagerThread::AddScript( HMODULE module, void( *fn )( ) ) {
	
	std::unique_lock<std::mutex> lock(registryMutex); 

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
		std::unique_lock<std::mutex> lock(registryMutex);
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

	std::unique_lock<std::mutex> lock(registryMutex);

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
	if ( currentScript == nullptr ) {
		Sleep( waitTime );
		return;
	}

	currentScript->Yield( waitTime );
}

void DLL_EXPORT scriptRegister( HMODULE module, void( *function )( ) ) {

	g_ScriptManagerThread.AddScript( module, function );
}

void DLL_EXPORT scriptRegisterAdditionalThread(HMODULE module, void(*LP_SCRIPT_MAIN)()) {

	g_ScriptManagerThread.AddScript(module, LP_SCRIPT_MAIN);
}

void DLL_EXPORT scriptUnregister( void( *function )( ) ) {

	g_ScriptManagerThread.RemoveScript( function );
}

void DLL_EXPORT scriptUnregister( HMODULE module ) {
	
	g_ScriptManagerThread.RemoveScript( module );
}

eGameVersion DLL_EXPORT getGameVersion() {

	return static_cast<eGameVersion>( ScriptEngine::Get().GetGameVersion() );
}

// A native call is nativeInit, any number of nativePush64, then nativeCall.
static ScriptManagerContext g_context;
static uint64_t g_hash;

void DLL_EXPORT nativeInit( uint64_t hash ) {

	g_context.Reset();
	g_hash = hash;
}

void DLL_EXPORT nativePush64( uint64_t value ) {

	g_context.Push( value );
}

// A native the running engine version lacks, or one that faults, yields a zeroed result.
DLL_EXPORT uint64_t * nativeCall() {

	ScriptEngine & engine = ScriptEngine::Get();
	const ScriptEngine::NativeHandler handler = engine.GetNativeHandler( g_hash );

	if ( handler != nullptr ) {

		__try {

			return engine.CallNative( handler, &g_context );
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			LOG_ERROR( "Error in nativeCall: hash=>handler(a1, ...): %p=>%p(%x)", g_hash, handler, g_context.GetArgument<uint64_t>(0));
		}
	}

	g_context.ClearResult();
	return reinterpret_cast<uint64_t*>( g_context.GetResultPointer() );
}

typedef void( *TKeyboardFn )( DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow );

// Plugins register and unregister from their own threads while the window thread dispatches.
static std::mutex g_keyboardLock;
static std::set<TKeyboardFn> g_keyboardFunctions;

void DLL_EXPORT keyboardHandlerRegister( TKeyboardFn function ) {

	std::lock_guard<std::mutex> lock( g_keyboardLock );
	g_keyboardFunctions.insert( function );
}

void DLL_EXPORT keyboardHandlerUnregister( TKeyboardFn function ) {

	std::lock_guard<std::mutex> lock( g_keyboardLock );
	g_keyboardFunctions.erase( function );
}

void ScriptManager::HandleKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow) {

	std::vector<TKeyboardFn> functions;
	{
		std::lock_guard<std::mutex> lock( g_keyboardLock );
		functions.assign( g_keyboardFunctions.begin(), g_keyboardFunctions.end() );
	}

	for (auto & function : functions) {
		function(key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow);
	}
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

// A texture belongs to the module that created it and is released with it.
DLL_EXPORT int createTexture(const char* fileName)
{
	HMODULE caller = NULL;
	GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(_ReturnAddress()), &caller);
	return ScriptEngine::Get().GetOverlay().CreateTexture(fileName, caller);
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
