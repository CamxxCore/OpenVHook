#include "ScriptThread.h"
#include "ScriptEngine_V.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

// A game function this build cannot locate is reported once and then skipped by its caller.
template<typename T>
static T RequireGameFunction( void * address, const char * name ) {

	using namespace Utility;

	if ( address == nullptr ) {
		LOG_ERROR( "Unable to find %s", name );
	}
	return reinterpret_cast<T>( address );
}

using namespace rage::five;

scrThread::State ScriptThread::Update( uint32_t opsToExecute ) {

	typedef State( __thiscall * GtaThreadUpdate_t )( ScriptThread * ScriptThread, uint32_t opsToExecute );
	static GtaThreadUpdate_t gtaThreadUpdate = RequireGameFunction<GtaThreadUpdate_t>( Utility::pattern( "80 B9 46 01 00 00 00 8B  FA 48 8B D9 74 05" ).count( 1 ).get( 0 ).get<void>( -0xF ), "GtaThread::Update" );

	return gtaThreadUpdate ? gtaThreadUpdate( this, opsToExecute ) : m_Serialized.m_State;
}

void ScriptThread::Kill() {

	typedef void( __thiscall * ScriptThreadKill_t )( ScriptThread * ScriptThread );
	static ScriptThreadKill_t killScriptThread = RequireGameFunction<ScriptThreadKill_t>( Utility::pattern( "48 83 EC 20 48 83 B9 10 01 00 00 00 48 8B D9 74 14" ).count( 1 ).get( 0 ).get<void>( -6 ), "GtaThread::Kill" );

	if ( killScriptThread ) {
		killScriptThread( this );
	}
}

scrThread::State ScriptThread::Run( uint32_t opsToExecute ) {

	ScriptEngine_V & engine = ScriptEngine_V::Instance();

	if ( GetScriptHandler() == nullptr ) {

		engine.RegisterScript( this );
		this->bSafeForNetworkGame = true;
	}

	// Set the current thread
	scrThread *& activeThread = engine.ActiveThread();
	scrThread * previousThread = activeThread;
	activeThread = this;

	// Invoke the running thing if we're not dead
	if ( m_Serialized.m_State != ABORTED ) {
		DoRun();
	}

	activeThread = previousThread;

	return m_Serialized.m_State;
}

void ScriptThreadInit( ScriptThread * thread ) {

	typedef void( __thiscall * ScriptThreadInit_t )( ScriptThread * ScriptThread );
	static ScriptThreadInit_t ScriptThreadInit = RequireGameFunction<ScriptThreadInit_t>( Utility::pattern( "83 89 38 01 00 00 FF 83 A1 50 01 00 00 F0" ).count( 1 ).get( 0 ).get<void>(), "GtaThread::Initialise" );

	if ( ScriptThreadInit ) {
		ScriptThreadInit( thread );
	}
}

void ScriptThread::Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) {

	memset( &m_Serialized, 0, sizeof( m_Serialized ) );

	m_Serialized.m_State = RUNNING;
	m_Serialized.m_Prog = scriptHash;
	m_Serialized.m_MinPC = -1;
	m_Serialized.m_MaxPC = -1;
	m_Serialized.m_Priority = THREAD_PRIO_NORMAL;

	ScriptThreadInit( this );

	m_AbortReason = "Normal exit";
}