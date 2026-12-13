#include "ScriptThread.h"
#include "ScriptEngine_V.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\Log.h"

using namespace rage::five;
using namespace Utility;

ScriptThread::UpdateFn ScriptThread::s_update;
ScriptThread::ThreadFn ScriptThread::s_kill;
ScriptThread::ThreadFn ScriptThread::s_initialise;
size_t ScriptThread::s_handlerOffset;

namespace {

	uint32_t FieldOffset( pattern_match site, int operand ) {

		uint32_t offset;
		memcpy( &offset, site.get<void>( operand ), sizeof( offset ) );
		return offset;
	}

	constexpr bool ValidLayout( uint32_t handler, uint32_t updateFlag, uint32_t firstInit, uint32_t flags, uint32_t lastInit ) {

		return handler >= sizeof( scrThread ) && handler <= sizeof( ScriptThread ) - 0x48 &&
			handler % alignof( void * ) == 0 && updateFlag == handler + 0x36 &&
			firstInit == handler + 0x28 && flags == handler + 0x40 && lastInit == handler + 0x44;
	}

	static_assert( ValidLayout( 0x110, 0x146, 0x138, 0x150, 0x154 ) );
	static_assert( ValidLayout( 0x118, 0x14E, 0x140, 0x158, 0x15C ) );
	static_assert( !ValidLayout( 0x118, 0x146, 0x140, 0x158, 0x15C ) );
}

bool ScriptThread::LocateMethods() {

	auto update = pattern( "80 B9 ? 01 00 00 00 8B FA 48 8B D9 74 05" ).count( 1 ).get( 0 );
	auto kill = pattern( "48 83 EC 20 48 83 B9 ? 01 00 00 00 48 8B D9 74 14" ).count( 1 ).get( 0 );
	auto init = pattern( "83 89 ? 01 00 00 FF 83 A1 ? 01 00 00 F0 80 A1 ? 01 00 00" ).count( 1 ).get( 0 );
	if ( !update.get<void>() || !kill.get<void>() || !init.get<void>() ) {
		LOG_ERROR( "Unable to locate GtaThread methods (Update %p, Kill %p, Initialise %p)", update.get<void>(), kill.get<void>(), init.get<void>() );
		return false;
	}

	// Kill checks the handler pointer. Update and Initialise must agree on
	// the placement of the following fields before we use this layout.
	const uint32_t handler = FieldOffset( kill, 7 );
	if ( !ValidLayout( handler, FieldOffset( update, 2 ), FieldOffset( init, 2 ), FieldOffset( init, 9 ), FieldOffset( init, 16 ) ) ) {
		LOG_ERROR( "Inconsistent GtaThread layout" );
		return false;
	}

	s_update = reinterpret_cast<UpdateFn>( update.get<void>( -15 ) );
	s_kill = reinterpret_cast<ThreadFn>( kill.get<void>( -6 ) );
	s_initialise = reinterpret_cast<ThreadFn>( init.get<void>() );
	s_handlerOffset = handler - sizeof( scrThread );
	return true;
}

scrThread::State ScriptThread::Update( uint32_t opsToExecute ) {

	return s_update( this, opsToExecute );
}

void ScriptThread::Kill() {

	s_kill( this );
}

void * ScriptThread::GetScriptHandler() const {

	void * handler;
	memcpy( &handler, m_extension + s_handlerOffset, sizeof( handler ) );
	return handler;
}

scrThread::State ScriptThread::Run( uint32_t opsToExecute ) {

	ScriptEngine_V & engine = ScriptEngine_V::Instance();
	if ( !GetScriptHandler() ) {
		engine.RegisterScript( this );
	}

	scrThread *& activeThread = engine.ActiveThread();
	scrThread * previousThread = activeThread;
	activeThread = this;

	if ( m_Serialized.m_State != ABORTED ) {
		DoRun();
	}

	activeThread = previousThread;

	return m_Serialized.m_State;
}

void ScriptThread::Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) {

	memset( &m_Serialized, 0, sizeof( m_Serialized ) );

	m_Serialized.m_State = RUNNING;
	m_Serialized.m_Prog = scriptHash;
	m_Serialized.m_MinPC = -1;
	m_Serialized.m_MaxPC = -1;
	m_Serialized.m_Priority = THREAD_PRIO_NORMAL;

	memset( m_extension, 0, sizeof( m_extension ) );
	s_initialise( this );

	m_AbortReason = "Normal exit";
}
