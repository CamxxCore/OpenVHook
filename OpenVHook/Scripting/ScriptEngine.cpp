#include "ScriptEngine.h"
#include "ScriptEngine_V.h"
#include "ScriptEngine_VI.h"
#include "..\Input\InputHook.h"
#include "..\Utility\GameImage.h"
#include "..\Utility\Log.h"

using namespace Utility;

ScriptEngine & ScriptEngine::For( GameId game ) {

	switch ( game ) {
		case GameId::GTAVI:	return ScriptEngine_VI::Instance();
		default:			return ScriptEngine_V::Instance();
	}
}

ScriptEngine & ScriptEngine::Get() {

	static ScriptEngine & engine = For( GetGameImage().id );
	return engine;
}

bool ScriptEngine::Initialize() {

	if ( !InputHook::Initialize() ) {
		return false;
	}

	if ( !GetOverlay().InitializeHooks() ) {
		LOG_ERROR( "Failed to initialize the overlay hooks" );
	}

	m_located = Locate();
	return m_located;
}

bool ScriptEngine::AttachThread( ScriptThread * thread ) {

	if ( !m_located || !InstallThread( thread ) ) {
		LOG_ERROR( "Unable to attach the plugin script thread" );
		return false;
	}
	return true;
}

ScriptEngine::NativeHandler ScriptEngine::GetNativeHandler( uint64_t hash ) {

	if ( !m_located ) {
		return nullptr;
	}

	auto known = m_natives.find( hash );
	if ( known != m_natives.end() ) {
		return known->second;
	}

	const NativeHandler handler = FindNative( hash );
	m_natives.emplace( hash, handler );
	return handler;
}

uint64_t * ScriptEngine::CallNative( uint64_t hash, NativeContext & context ) {

	const NativeHandler handler = GetNativeHandler( hash );

	if ( handler != nullptr ) {

		__try {

			return InvokeNative( handler, context );
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			LOG_ERROR( "Native %p faulted in handler %p (first argument %x)", hash, handler, context.GetArgument<uint64_t>( 0 ) );
		}
	}

	context.ClearResult();
	return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
}

uint8_t * ScriptEngine::GetEntityAddress( int handle ) {

	return handle != -1 ? FindEntity( handle ) : nullptr;
}
