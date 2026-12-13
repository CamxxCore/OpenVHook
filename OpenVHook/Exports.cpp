#include "Input\InputHook.h"
#include "Scripting\ScriptEngine.h"
#include "Scripting\ScriptManager.h"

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
