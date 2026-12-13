#include "ScriptEngine.h"
#include "ScriptManager.h"
#include "..\Utility\Game.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\DirectXHook\DX11Hook.h"

#include <algorithm>

using namespace Utility;
using namespace rage::five;

// The script thread Grand Theft Auto V runs for OpenVHook. It is laid out as the title's GtaThread so the engine can
// keep it in its own thread collection, and it passes each run on to ScriptManager.
class ScriptThread final : public rage::five::scrThread {
private:

	// Reserve the largest verified GtaThread tail. Its members move together
	// when the game changes the name fields preceding the script handler.
	alignas( 8 ) unsigned char m_extension[0x90]{};

	// GtaThread's network-safe flag, as a distance from its script handler pointer. The title ends a thread without
	// it when a network session starts.
	static constexpr size_t NetworkSafeFromHandler = 0x31;

	using UpdateFn = State ( * )( ScriptThread *, uint32_t );
	using ThreadFn = void ( * )( ScriptThread * );

	static UpdateFn	s_update;
	static ThreadFn	s_kill;
	static ThreadFn	s_initialise;
	static size_t	s_handlerOffset;

	void *			GetScriptHandler() const;

public:

	// Finds the GtaThread methods this thread forwards to; false when they are missing or disagree on the layout.
	static bool		Initialize();

	void			Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) override;
	State			Run( uint32_t opsToExecute ) override;
	State			Update( uint32_t opsToExecute ) override;
	void			Kill() override;
};

static_assert( sizeof( rage::five::scrThread ) == 0xD0 && sizeof( ScriptThread ) == 0x160 );

// RAGE as Grand Theft Auto V ships it: plugin scripts run as a thread in the engine's own script thread collection,
// and natives are looked up in its registration table after translating the SDK's hash to the running build's.
class ScriptEngine_V final : public ScriptEngine {
public:

	static ScriptEngine_V &		Instance();

	bool						IsPlaying() const override;
	int							GetGameVersion() const override { return m_build.version; }
	uint64_t *					GetGlobal( int index ) override;
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }
	Overlay &					GetOverlay() override;

	// For the ScriptThread while the engine runs it.
	void						RegisterScript( rage::five::scrThread * thread ) { m_scriptHandlerMgr->RegisterScript( thread ); }
	rage::five::scrThread *&	ActiveThread();

protected:

	bool						Initialize() override;
	bool						IsRuntimeReady() override;
	bool						Attach() override;
	uint8_t *					FindEntity( int handle ) override { return m_pools.FindObject( handle ); }
	int							FindHandle( uint8_t * address ) override { return m_pools.FindHandle( address ); }

private:

	ScriptEngine_V();

	const GameBuild::Identity						m_build;

	rage::five::atArray<ScriptThread *> *			m_threads = nullptr;
	uint32_t *										m_threadId = nullptr;
	uint32_t *										m_programRefs = nullptr;
	const uint32_t *								m_activeThreadTlsOffset = nullptr;
	rage::five::scriptHandlerMgr *					m_scriptHandlerMgr = nullptr;
	rage::five::scrCommandHash *					m_registrations = nullptr;
	rage::five::NativeHandlerFunction				m_setVectorResults = nullptr;
	rage::five::GameState *							m_gameState = nullptr;
	__int64 **										m_globals = nullptr;

	EntityPools										m_pools;
	ScriptThread									m_thread;
	uint64_t										m_populatedSince = 0;
};

ScriptThread::UpdateFn ScriptThread::s_update;
ScriptThread::ThreadFn ScriptThread::s_kill;
ScriptThread::ThreadFn ScriptThread::s_initialise;
size_t ScriptThread::s_handlerOffset;

namespace {

	uint32_t FieldOffset( const uint8_t * operand ) {

		uint32_t offset;
		memcpy( &offset, operand, sizeof( offset ) );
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

ScriptEngine & ScriptEngine::GetVersionV() {

	return ScriptEngine_V::Instance();
}

ScriptEngine_V & ScriptEngine_V::Instance() {

	static ScriptEngine_V engine;
	return engine;
}

ScriptEngine_V::ScriptEngine_V()
	: m_build( GameBuild::Detect( GetGameImage().base ) ) {
}

bool ScriptEngine_V::Initialize() {

	// CreateThread loads the array after incrementing the program reference count.
	m_threads				= FindPatternDispl<atArray<ScriptThread *>>( "scrThreadCollection", "FF 40 5C 48 8B 05 ? ? ? ? 48 8B 0C", 6 );
	m_programRefs			= FindPatternDispl<uint32_t>( "scrProgramRefs", "FF 05 ? ? ? ? FF 40 5C 48 8B 05", 2 );
	// The ID store is followed by the same ID going to thread + 8.
	m_threadId				= FindPatternDispl<uint32_t>( "scrThreadId", "89 15 ? ? ? ? 48 8B 0C ? 89 51 08 8B 05", 2 );
	// CLoadingScreens checks whether the state is in [1, 3]. Shutdown writes zero.
	m_gameState				= FindPatternDispl<GameState>( "gameState", "8B 05 ? ? ? ? FF C8 83 F8 02 0F 96 C0 C3", 2 );
	// Program binding checks the native count (+0x2C), loads the native list (+0x40), then takes the table address.
	m_registrations			= FindPatternDispl<scrCommandHash>( "registrationTable", "39 ? 2C 76 ? ? 8B ? 40 48 8D 0D ? ? ? ? ? 8B", 12 );
	m_scriptHandlerMgr		= FindPatternDispl<scriptHandlerMgr>( "scriptHandlerMgr", "74 17 48 8B C8 E8 ? ? ? ? 48 8D 0D", 13 );
	m_globals				= FindPatternDispl<__int64 *>( "globals", "4C 8D 05 ? ? ? ? 4D 8B 08 4D 85 C9 74 11", 3 );
	m_activeThreadTlsOffset	= FindPattern<uint32_t>( "activeThreadTlsOffset", "48 8B 04 D0 4A 8B 14 00 48 8B 01 F3 44 0F 2C 42 20", -4 );
	m_setVectorResults		= FindPattern<void( scrThread::Info * )>( "setVectorResults", "83 79 18 ? 48 8B D1 74 4A FF 4A 18" );

	const bool threadFound	= ScriptThread::Initialize();
	m_pools.Initialize();

	return m_threads && m_programRefs && m_threadId && m_gameState && m_registrations && m_scriptHandlerMgr && m_globals && m_activeThreadTlsOffset && threadFound;
}

// The collection can empty again while the title fills it, so it has to stay populated for five seconds.
bool ScriptEngine_V::IsRuntimeReady() {

	if ( !m_threads->IsPopulated() ) {
		m_populatedSince = 0;
		return false;
	}

	if ( m_populatedSince == 0 ) {
		m_populatedSince = GetTickCount64();
		LOG_PRINT( "GtaThread collection populated, waiting 5 seconds" );
	}

	return GetTickCount64() - m_populatedSince >= 5000;
}

bool ScriptEngine_V::Attach() {

	const int revision = NativeInvoker::RevisionForBuild( m_build.build );
	LOG_PRINT( "Game version is %s (%d), native revision %d, %u script threads", m_build.name, m_build.version, revision, unsigned( m_threads->GetCount() ) );

	if ( !m_natives.Bind( *m_registrations, revision, m_setVectorResults ) ) {
		LOG_ERROR( "Unrecognized native registration layout" );
		return false;
	}

	const auto end = m_threads->end();
	const auto slot = std::find_if( m_threads->begin(), end, []( ScriptThread * candidate ) {
		return candidate && candidate->GetId() == 0;
	} );
	if ( slot == end ) {
		LOG_ERROR( "No free script thread slot" );
		return false;
	}

	m_thread.Reset( *m_programRefs + 1, nullptr, 0 );

	// The counter holds the last ID issued by the game.
	m_thread.GetSerialized()->m_ThreadId = ++*m_threadId;
	++*m_programRefs;

	*slot = &m_thread;

	LOG_DEBUG( "Created thread, id %d", m_thread.GetId() );
	return true;
}

scrThread *& ScriptEngine_V::ActiveThread() {

	return ThreadLocalStorage::Get<scrThread *>( *m_activeThreadTlsOffset );
}

bool ScriptEngine_V::IsPlaying() const {

	return m_gameState == nullptr || *m_gameState == GameStatePlaying;
}

uint64_t * ScriptEngine_V::GetGlobal( int index ) {

	if ( m_globals == nullptr ) {
		return nullptr;
	}

	return reinterpret_cast<uint64_t *>( &m_globals[index >> 18 & 0x3F][index & 0x3FFFF] );
}

Overlay & ScriptEngine_V::GetOverlay() {

	return g_dx11Hook;
}

bool ScriptThread::Initialize() {

	const uint8_t * update	= FindPattern<uint8_t>( "GtaThread::Update", "80 B9 ? 01 00 00 00 8B FA 48 8B D9 74 05" );
	const uint8_t * kill	= FindPattern<uint8_t>( "GtaThread::Kill", "48 83 EC 20 48 83 B9 ? 01 00 00 00 48 8B D9 74 14" );
	const uint8_t * init	= FindPattern<uint8_t>( "GtaThread::Initialise", "83 89 ? 01 00 00 FF 83 A1 ? 01 00 00 F0 80 A1 ? 01 00 00" );
	if ( !update || !kill || !init ) {
		return false;
	}

	// Kill checks the handler pointer. Update and Initialise must agree on
	// the placement of the following fields before we use this layout.
	const uint32_t handler = FieldOffset( kill + 7 );
	if ( !ValidLayout( handler, FieldOffset( update + 2 ), FieldOffset( init + 2 ), FieldOffset( init + 9 ), FieldOffset( init + 16 ) ) ) {
		LOG_ERROR( "Inconsistent GtaThread layout" );
		return false;
	}

	s_update = reinterpret_cast<UpdateFn>( update - 15 );
	s_kill = reinterpret_cast<ThreadFn>( kill - 6 );
	s_initialise = reinterpret_cast<ThreadFn>( init );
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
		m_extension[s_handlerOffset + NetworkSafeFromHandler] = 1;
	}

	scrThread *& activeThread = engine.ActiveThread();
	scrThread * previousThread = activeThread;
	activeThread = this;

	if ( m_Serialized.m_State != ABORTED ) {
		g_scriptManager.Tick();
	}

	activeThread = previousThread;

	return m_Serialized.m_State;
}

// The title resets its script threads when a session starts over, and plugin scripts start over with them.
void ScriptThread::Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount ) {

	g_scriptManager.Restart();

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
