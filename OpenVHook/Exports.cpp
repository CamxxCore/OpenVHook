#include "Input\InputHook.h"
#include "Scripting\ScriptEngine.h"
#include "Scripting\ScriptManager.h"
#include "Utility\Game.h"
#include "Utility\PEImage.h"

#define OPENVHOOK_API __declspec( dllexport )
#include "..\SDK\inc\openvhook.h"

#include <algorithm>
#include <cstring>
#include <intrin.h>

// The functions the SDK declares in SDK\inc\main.h. Each one hands its call to the part of OpenVHook that owns it.

#define DLL_EXPORT __declspec( dllexport )

// Declared by the SDK; named here only for the exported signature of getGameVersion.
enum eGameVersion : int;

void DLL_EXPORT scriptWait( unsigned long waitTime ) {

	ScriptManager::Wait( waitTime );
}

void DLL_EXPORT scriptRegister( HMODULE module, void( *function )( ) ) {

	g_scriptManager.AddScript( module, function );
}

void DLL_EXPORT scriptRegisterAdditionalThread(HMODULE module, void(*function)()) {

	g_scriptManager.AddScript(module, function);
}

void DLL_EXPORT scriptUnregister( void( *function )( ) ) {

	g_scriptManager.RemoveScript( function );
}

void DLL_EXPORT scriptUnregister( HMODULE module ) {
	
	g_scriptManager.RemoveScript( module );
}

eGameVersion DLL_EXPORT getGameVersion() {

	return static_cast<eGameVersion>( ScriptEngine::Get().GetGameVersion() );
}

// A native call is nativeInit, any number of nativePush64, then nativeCall.
static NativeContext g_nativeContext;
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

	InputHook::RegisterKeyboardHandler( function );
}

void DLL_EXPORT keyboardHandlerUnregister( KeyboardHandler function ) {

	InputHook::UnregisterKeyboardHandler( function );
}

DLL_EXPORT uint64_t* getGlobalPtr(int index)
{
	return ScriptEngine::Get().GetGlobal(index);
}

BYTE DLL_EXPORT *getScriptHandleBaseAddress(int handle) {

	return ScriptEngine::Get().GetEntityAddress(handle);
}

int DLL_EXPORT getScriptHandleFromAddress(BYTE* address) {

	return ScriptEngine::Get().GetEntityHandle(address);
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

DLL_EXPORT bool showNotification(const char* text, float seconds)
{
	return ScriptEngine::Get().ShowNotification(text, seconds);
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

extern "C" OPENVHOOK_API void OpenVHook_SetThreadWait( void ( *wait )( uint32_t milliseconds ) ) {

	ScriptManager::SetThreadWait( wait );
}

extern "C" OPENVHOOK_API BOOL OpenVHook_GetEntityReference( int handle, uint64_t * reference ) {

	return reference != nullptr && ScriptEngine::Get().GetEntityReference( handle, reference );
}

extern "C" OPENVHOOK_API int OpenVHook_GetEntityHandle( const uint64_t * reference ) {

	return reference != nullptr ? ScriptEngine::Get().GetEntityHandle( reference ) : 0;
}

extern "C" OPENVHOOK_API BOOL OpenVHook_GetGameInfo( OpenVHookGameInfo * info ) {

	using namespace Utility;

	if ( !info || info->size < offsetof( OpenVHookGameInfo, imageBase ) ) {
		return FALSE;
	}

	const GameImage image = TryGetGameImage();
	if ( image.id == GameId::Unknown ) {
		return FALSE;
	}

	const GameBuild::Identity build = image.id == GameId::GTAV ? GameBuild::Detect( image.base ) : GameBuild::Unknown;

	OpenVHookGameInfo result = {};
	result.size = std::min<uint32_t>( info->size, sizeof( result ) );
	result.game = image.id == GameId::GTAVI ? OPENVHOOK_GAME_GTAVI : OPENVHOOK_GAME_GTAV;
	result.imageBase = image.base;
	result.imageSize = PEImage( image.base ).SizeOfImage();
	result.codeBegin = image.codeBegin;
	result.codeEnd = image.codeEnd;
	result.gameVersion = build.version;
	result.build = build.build;
	result.patch = build.patch;
	result.tlsAccessor = reinterpret_cast<uint64_t>( ThreadLocalStorage::GetAccessor() );

	memcpy( info, &result, result.size );
	return TRUE;
}
