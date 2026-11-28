#include "ScriptManager.h"
#include "ScriptEngine.h"
#include "..\Utility\Log.h"
#include "..\Utility\General.h"
#include "..\Utility\GameImage.h"
#include "..\DirectXHook\DirectXHook.h"
#include "..\DirectXHook\DX12Hook.h"
#include "..\Utility\PEImage.h"
#include "Types.h"
#include "..\Input\InputHook.h"

#include <intrin.h>

using namespace Utility;

#pragma comment(lib, "winmm.lib")
#define DLL_EXPORT __declspec( dllexport )

enum eGameVersion;

ScriptManagerThread g_ScriptManagerThread;

// The game can run its script update on more than one thread, so each ticking thread has its own return fiber.
static thread_local HANDLE	mainFiber;
static Script *				currentScript;

std::mutex mutex;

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

	else if (ScriptEngine::GetGameState() == GameStatePlaying) {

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
		std::unique_lock<std::mutex> lock(mutex);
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

				PEImage pluginImage;
				if ( !pluginImage.Load( pluginPath ) ) {

					LOG_ERROR( "\tFailed to load image" );
					continue;
				}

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
	if ( GetGameImage().id == GameId::GTAVI ) {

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

	scriptMap tempScripts;
	{
		std::unique_lock<std::mutex> lock(mutex);
		tempScripts = m_scripts;
	}

	// Present callbacks and textures are released here, outside the loader lock FreeLibrary holds while the plugin detaches.
	for (auto && pair : tempScripts) {
		g_D3D12Hook.ReleaseModule( pair.first );
		FreeLibrary( pair.first );
	}

	std::unique_lock<std::mutex> lock(mutex);
	m_scripts.clear();
	m_scriptNames.clear();
}

size_t ScriptManagerThread::Count()
{
	return m_scriptNames.size();
}

void ScriptManagerThread::AddScript( HMODULE module, void( *fn )( ) ) {
	
	std::unique_lock<std::mutex> lock(mutex); 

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
		std::unique_lock<std::mutex> lock(mutex);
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

	std::unique_lock<std::mutex> lock(mutex);

	auto pair = m_scripts.find( module );
	if ( pair == m_scripts.end() ) {

		LOG_ERROR( "Could not find script for module 0x%p", module );
		return;
	}

	LOG_PRINT( "Unregistered script '%s'", GetModuleNameWithoutExtension( module ).c_str() );
	m_scripts.erase( pair );
}

void DLL_EXPORT scriptWait( unsigned long waitTime ) {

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

	return (eGameVersion)gameVersion;
}

static ScriptManagerContext g_context;
static uint64_t g_hash;

void DLL_EXPORT nativeInit( uint64_t hash ) {

	g_context.Reset();
	g_hash = hash;
}

void DLL_EXPORT nativePush64( uint64_t value ) {

	g_context.Push( value );
}

#if _DEBUG
uint64_t* nativeCallWithLog()
{
	// copy args, which will be overwritten by result
	auto args = new uint64_t[g_context.GetArgumentCount()];
	for (int i = 0; i < g_context.GetArgumentCount(); i++)
	{
		args[i] = g_context.GetArgument<uint64_t>(i);
	}
	bool has_exception = false;
	uint64_t result = 0;

	auto fn = ScriptEngine::GetNativeHandler( g_hash );

	if ( fn != 0 ) {

		__try {

			result = *ScriptEngine::CallNative( fn, &g_context );
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			has_exception = true;
			// zero result on exception so we can possibly handle it in script
			g_context.ClearResult();
		}
	}
	
	char logData[1024]{};
	int loglen =snprintf(logData, sizeof(logData), "nativeCall: oldHash:0x%016llX, Exception:%d, Result:0x%016llX, Args: ", g_hash, has_exception, result);
	for (int i = 0; i<g_context.GetArgumentCount(); i++)
	{
		int extra_len = snprintf(logData + loglen, sizeof(logData) - loglen, "%llu, ", args[i]);
		loglen += extra_len;
	}
	delete[] args;
	LOG_FILE(logData);

	return reinterpret_cast<uint64_t*>( g_context.GetResultPointer() );
}
#endif

DLL_EXPORT uint64_t * nativeCall() {

#if _DEBUG && 0
	return nativeCallWithLog();
#endif

	auto fn = ScriptEngine::GetNativeHandler( g_hash );

	if ( fn != 0 ) {

		__try {

			return ScriptEngine::CallNative( fn, &g_context );
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			LOG_ERROR( "Error in nativeCall: oldHash=>handler(a1, ...): %p=>%p(%x)", g_hash, fn, g_context.GetArgument<uint64_t>(0));
			
			// zero result on exception so we can possibly handle it in script
			g_context.ClearResult();
		}
	}

	return reinterpret_cast<uint64_t*>( g_context.GetResultPointer() );
}

typedef void( *TKeyboardFn )( DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow );

static std::set<TKeyboardFn> g_keyboardFunctions;

void DLL_EXPORT keyboardHandlerRegister( TKeyboardFn function ) {

	g_keyboardFunctions.insert( function );
}

void DLL_EXPORT keyboardHandlerUnregister( TKeyboardFn function ) {

	g_keyboardFunctions.erase( function );
}

void ScriptManager::HandleKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow) {

	auto functions = g_keyboardFunctions;

	for (auto & function : functions) {
		function(key, repeats, scanCode, isExtended, isWithAlt, wasDownBefore, isUpNow);
	}
}

DLL_EXPORT uint64_t* getGlobalPtr(int index)
{
	if (globalTable.GlobalBasePtr == nullptr) {
		return nullptr;
	}

	return (uint64_t*)globalTable.AddressOf(index);
}

BYTE DLL_EXPORT *getScriptHandleBaseAddress(int handle) {

	if (GetGameImage().id == GameId::GTAVI) {
		return handle != -1 ? pools.FindSlotPoolObject(handle) : nullptr;
	}

	if (!pools.IsReady()) {
		return nullptr;
	}

	if (handle != -1)
	{
		int index = handle >> 8;

		auto entityPool = pools.GetEntityPool();

		if (index < entityPool->m_count && entityPool->m_bitMap[index] == (handle & 0xFF))
		{
			auto result = entityPool->m_pData[index];

			return (BYTE*)result.m_pEntity;
		}
	}

	return NULL;
}

int DLL_EXPORT worldGetAllVehicles(int* array, int arraySize) {

	if (GetGameImage().id == GameId::GTAVI) {
		return pools.CollectSlotPoolHandles(SlotPoolId::Vehicles, ScriptHandleGTA::TypeVehicle, array, arraySize);
	}

	if (!pools.IsReady()) {
		return 0;
	}

	int index = 0;

	auto vehiclePool = pools.GetVehiclePool();

	for (auto i = 0; i < vehiclePool->m_count; i++)
	{
		if (i >= arraySize) break;

		if (uint64_t addr = vehiclePool->getAddress(i))
		{
			if (int entity = pools.AddressToEntity(addr))
			{
				array[index++] = entity;
			}
		}
	}

	return index;
}

int DLL_EXPORT worldGetAllPeds(int* array, int arraySize) {

	if (GetGameImage().id == GameId::GTAVI) {
		return pools.CollectSlotPoolHandles(SlotPoolId::Peds, ScriptHandleGTA::TypePed, array, arraySize);
	}

	if (!pools.IsReady()) {
		return 0;
	}

	int index = 0;

	auto pedPool = pools.GetPedPool();

	for (auto i = 0; i < pedPool->m_count; i++)
	{
		if (i >= arraySize) break;
		
		if (uint64_t addr = pedPool->getAddress(i))
		{
			if (int entity = pools.AddressToEntity(addr))
			{
				array[index++] = entity;
			}
		}
	}

	return index;
}

int DLL_EXPORT worldGetAllObjects(int* array, int arraySize) {

	if (GetGameImage().id == GameId::GTAVI) {
		return pools.CollectSlotPoolHandles(SlotPoolId::Objects, ScriptHandleGTA::TypeObject, array, arraySize);
	}

	if (!pools.IsReady()) {
		return 0;
	}

	int index = 0;

	auto objectPool = pools.GetObjectsPool();

	for (auto i = 0; i < objectPool->m_count; i++)
	{
		if (i >= arraySize) break;
		
		if (uint64_t addr = objectPool->getAddress(i))
		{
			if (int entity = pools.AddressToEntity(addr))
			{
				array[index++] = entity;
			}
		}
	}

	return index;
}

int DLL_EXPORT worldGetAllPickups(int* array, int arraySize) {

	if (!pools.IsReady()) {
		return 0;
	}

	int index = 0;

	auto pickupPool = pools.GetPickupsPool();

	for (auto i = 0; i < pickupPool->m_count; i++)
	{
		if (i >= arraySize) break;
		
		if (uint64_t addr = pickupPool->getAddress(i))
		{
			if (int entity = pools.AddressToEntity(addr))
			{
				array[index++] = entity;
			}
		}
	}

	return index;
}

static bool UsesD3D12() {

	return GetGameImage().id == GameId::GTAVI;
}

static HMODULE CallerModule(void* returnAddress) {

	HMODULE caller = NULL;
	GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>(returnAddress), &caller);
	return caller;
}

DLL_EXPORT int createTexture(const char* fileName)
{
	if (UsesD3D12()) {
		return g_D3D12Hook.CreateTexture(fileName, CallerModule(_ReturnAddress()));
	}

	return g_D3DHook.CreateTexture(fileName);
}

DLL_EXPORT int createTextureFromMemory(const void* rgba, int width, int height)
{
	if (!UsesD3D12()) {
		LOG_ERROR("createTextureFromMemory is available on Direct3D 12 only");
		return -1;
	}

	return g_D3D12Hook.CreateTexture(rgba, width, height, CallerModule(_ReturnAddress()));
}

DLL_EXPORT bool updateTexture(int id, const void* rgba, int width, int height)
{
	if (!UsesD3D12()) {
		LOG_ERROR("updateTexture is available on Direct3D 12 only");
		return false;
	}

	return g_D3D12Hook.UpdateTexture(id, rgba, width, height, CallerModule(_ReturnAddress()));
}

DLL_EXPORT void drawTexture(int id, int index, int level, int time,
	float sizeX, float sizeY, float centerX, float centerY,
	float posX, float posY, float rotation, float screenHeightScaleFactor,
	float r, float g, float b, float a)
{
	if (UsesD3D12()) {
		g_D3D12Hook.DrawTexture(id, index, level, time, sizeX, sizeY, centerX, centerY,
			posX, posY, rotation, screenHeightScaleFactor, r, g, b, a);
		return;
	}

	g_D3DHook.DrawTexture(id, index, level, time,
		sizeX, sizeY, centerX, centerY,
		posX, posY, rotation, screenHeightScaleFactor,
		r, g, b, a);
}

/*Input*/
DLL_EXPORT void WndProcHandlerRegister(TWndProcFn function) 
{
	std::lock_guard<std::mutex> lock( g_WndProcCbMutex );
	g_WndProcCb.insert(function);
}

DLL_EXPORT void WndProcHandlerUnregister(TWndProcFn function) 
{
	std::lock_guard<std::mutex> lock( g_WndProcCbMutex );
	g_WndProcCb.erase(function);
}

/* D3d SwapChain */
DLL_EXPORT void presentCallbackRegister(PresentCallback cb)
{
	if (UsesD3D12()) {
		g_D3D12Hook.AddCallback(cb);
		return;
	}

	g_D3DHook.AddCallback(cb);
}

DLL_EXPORT void presentCallbackUnregister(PresentCallback cb)
{
	if (UsesD3D12()) {
		g_D3D12Hook.RemoveCallback(cb);
		return;
	}

	g_D3DHook.RemoveCallback(cb);
}
