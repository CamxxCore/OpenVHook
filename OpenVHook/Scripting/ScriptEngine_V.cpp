#include "ScriptEngine_V.h"
#include "..\Utility\GameImage.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\ThreadLocalStorage.h"
#include "..\DirectXHook\DirectXHook.h"

using namespace Utility;
using namespace rage::five;

ScriptEngine_V & ScriptEngine_V::Instance() {

	static ScriptEngine_V engine;
	return engine;
}

ScriptEngine_V::ScriptEngine_V()
	: m_build( GameBuild::Detect( GetGameImage().base ) ) {
}

bool ScriptEngine_V::Initialize() {

	LOG_PRINT( "Game version is %s (%d)", m_build.name, m_build.version );

	// CreateThread loads the array after incrementing the program reference count.
	m_threads = FindPattern<atArray<ScriptThread *>>( "scrThreadCollection", "FF 40 5C 48 8B 05 ? ? ? ? 48 8B 0C", 6 );
	if ( !m_threads ) {
		return false;
	}

	// Match ScriptHookV's startup worker. The collection can disappear again
	// while the game is filling the slots, so recheck it after the delay.
	LOG_PRINT( "Waiting for GtaThread collection" );
	for ( ;; Sleep( 1000 ) ) {
		if ( !m_threads->IsPopulated() ) {
			continue;
		}
		LOG_PRINT( "GtaThread collection populated, waiting 5 seconds" );
		Sleep( 5000 );
		if ( m_threads->IsPopulated() ) {
			break;
		}
	}
	LOG_PRINT( "GtaThread collection ready (%u)", unsigned( m_threads->GetCount() ) );
	return ScriptEngine::Initialize();
}

bool ScriptEngine_V::Locate() {

	// The ID store is followed by the same ID going to thread + 8.
	m_threadId = FindPattern<uint32_t>( "scrThreadId", "89 15 ? ? ? ? 48 8B 0C ? 89 51 08 8B 05", 2 );
	m_programRefs = FindPattern<uint32_t>( "scrProgramRefs", "FF 05 ? ? ? ? FF 40 5C 48 8B 05", 2 );
	// CLoadingScreens checks whether the state is in [1, 3]. Shutdown writes zero.
	m_gameState = FindPattern<GameState>( "gameState", "8B 05 ? ? ? ? FF C8 83 F8 02 0F 96 C0 C3", 2 );

	// Program binding checks the native count (+0x2C), loads the native list
	// (+0x40), then takes the table address. The lookup itself may be inlined.
	const auto registrations = FindPattern<scrCommandHash>( "registrationTable", "39 ? 2C 76 ? ? 8B ? 40 48 8D 0D ? ? ? ? ? 8B", 12 );
	m_scriptHandlerMgr = FindPattern<scriptHandlerMgr>( "scriptHandlerMgr", "74 17 48 8B C8 E8 ? ? ? ? 48 8D 0D", 13 );
	m_globals = FindPattern<__int64 *>( "globals", "4C 8D 05 ? ? ? ? 4D 8B 08 4D 85 C9 74 11", 3 );

	const uint32_t * tlsOffset = pattern( "48 8B 04 D0 4A 8B 14 00 48 8B 01 F3 44 0F 2C 42 20" ).count( 1 ).get( 0 ).get<uint32_t>( -4 );
	if ( tlsOffset == nullptr ) {
		LOG_ERROR( "Unable to find activeThreadTlsOffset" );
	}

	if ( !m_threadId || !m_programRefs || !registrations || !m_scriptHandlerMgr || !m_gameState || !m_globals || !tlsOffset ) {
		return false;
	}

	const auto setVectorResults = pattern( "83 79 18 ? 48 8B D1 74 4A FF 4A 18" ).count( 1 ).get( 0 ).get<void( scrThread::Info * )>();
	const int revision = NativeInvoker::RevisionForBuild( m_build.build );
	LOG_PRINT( "Native revision %d, binding table RVA 0x%X", revision, unsigned( reinterpret_cast<uintptr_t>( registrations ) - GetGameImage().base ) );
	if ( !m_invoker.Initialize( *registrations, revision, setVectorResults ) ) {
		LOG_ERROR( "Unrecognized native registration layout" );
		return false;
	}

	m_activeThreadTlsOffset = *tlsOffset;
	LOG_DEBUG( "activeThreadTlsOffset 0x%.8X", m_activeThreadTlsOffset );

	if ( !ScriptThread::LocateMethods() ) {
		return false;
	}
	m_pools.Initialize();

	return true;
}

bool ScriptEngine_V::InstallThread( ScriptThread * thread ) {

	if ( !m_threads->IsPopulated() ) {
		LOG_ERROR( "GtaThread collection emptied before attachment" );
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

	thread->Reset( *m_programRefs + 1, nullptr, 0 );

	// The counter holds the last ID issued by the game.
	thread->GetSerialized()->m_ThreadId = ++*m_threadId;
	++*m_programRefs;

	*slot = thread;

	LOG_DEBUG( "Created thread, id %d", thread->GetId() );
	return true;
}

scrThread *& ScriptEngine_V::ActiveThread() {

	return ThreadLocalStorage::Get<scrThread *>( m_activeThreadTlsOffset );
}

bool ScriptEngine_V::IsPlaying() const {

	return m_gameState == nullptr || *m_gameState == GameStatePlaying;
}

ScriptEngine::NativeHandler ScriptEngine_V::FindNative( uint64_t oldHash ) {

	return reinterpret_cast<NativeHandler>( m_invoker.Find( oldHash ) );
}

uint64_t * ScriptEngine_V::InvokeNative( NativeHandler handler, NativeContext & context ) {

	return m_invoker.Invoke( reinterpret_cast<NativeHandlerFunction>( handler ), context );
}

uint64_t * ScriptEngine_V::GetGlobal( int index ) {

	if ( m_globals == nullptr ) {
		return nullptr;
	}

	return reinterpret_cast<uint64_t *>( &m_globals[index >> 18 & 0x3F][index & 0x3FFFF] );
}

Overlay & ScriptEngine_V::GetOverlay() {

	return g_d3d11Hook;
}
