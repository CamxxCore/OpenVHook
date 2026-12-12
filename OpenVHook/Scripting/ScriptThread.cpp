#include "ScriptThread.h"
#include "RageV.h"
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

eThreadState ScriptThread::Tick( uint32_t opsToExecute ) {

	typedef eThreadState( __thiscall * ScriptThreadTick_t )( ScriptThread * ScriptThread, uint32_t opsToExecute );
	static ScriptThreadTick_t threadTickGta = RequireGameFunction<ScriptThreadTick_t>( Utility::pattern( "80 B9 46 01 00 00 00 8B  FA 48 8B D9 74 05" ).count( 1 ).get( 0 ).get<void>( -0xF ), "scrThread::Tick" );

	return threadTickGta ? threadTickGta( this, opsToExecute ) : m_Context.m_State;
}

void ScriptThread::Kill() {

	typedef void( __thiscall * ScriptThreadKill_t )( ScriptThread * ScriptThread );
	static ScriptThreadKill_t killScriptThread = RequireGameFunction<ScriptThreadKill_t>( Utility::pattern( "48 83 EC 20 48 83 B9 10 01 00 00 00 48 8B D9 74 14" ).count( 1 ).get( 0 ).get<void>( -6 ), "scrThread::Kill" );

	if ( killScriptThread ) {
		killScriptThread( this );
	}
}

eThreadState ScriptThread::Run( uint32_t opsToExecute ) {

	RageV & engine = RageV::Instance();

	if ( GetScriptHandler() == nullptr ) {

		engine.AttachScript( this );
		this->m_bNetworkFlag = true;
	}

	// Set the current thread
	scrThread *& activeThread = engine.ActiveThread();
	scrThread * previousThread = activeThread;
	activeThread = this;

	// Invoke the running thing if we're not dead
	if ( m_Context.m_State != ThreadStateKilled ) {
		DoRun();
	}

	activeThread = previousThread;

	return m_Context.m_State;
}

void ScriptThreadInit( ScriptThread * thread ) {

	typedef void( __thiscall * ScriptThreadInit_t )( ScriptThread * ScriptThread );
	static ScriptThreadInit_t ScriptThreadInit = RequireGameFunction<ScriptThreadInit_t>( Utility::pattern( "83 89 38 01 00 00 FF 83 A1 50 01 00 00 F0" ).count( 1 ).get( 0 ).get<void>(), "scrThread::Init" );

	if ( ScriptThreadInit ) {
		ScriptThreadInit( thread );
	}
}

eThreadState ScriptThread::Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) {

	memset( &m_Context, 0, sizeof( m_Context ) );

	m_Context.m_State = ThreadStateIdle;
	m_Context.m_iScriptHash = scriptHash;
	m_Context.m_iUnk1 = -1;
	m_Context.m_iUnk2 = -1;
	m_Context.m_iSet1 = 1;

	ScriptThreadInit( this );

	m_pszExitMessage = "Normal exit";

	return m_Context.m_State;
}