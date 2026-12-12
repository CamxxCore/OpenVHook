#include "RageV.h"
#include "GameBuild.h"
#include "NativeHashMap.h"
#include "..\Utility\GameImage.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\ThreadLocalStorage.h"
#include "..\DirectXHook\DirectXHook.h"

using namespace Utility;

namespace {

	void FillWithNops( const std::string & signature, size_t length ) {

		if ( char * code = pattern( signature ).count( 1 ).get( 0 ).get<char>() ) {
			memset( code, 0x90, length );
		}
	}
}

RageV & RageV::Instance() {

	static RageV engine;
	return engine;
}

RageV::RageV()
	: m_version( GameBuild::Detect( GetGameImage().base ) )
	, m_hashMapDepth( GameBuild::HashMapDepth( m_version ) ) {
}

bool RageV::Initialize() {

	if ( !g_D3DHook.InitializeHooks() ) {
		LOG_ERROR( "Failed to Initialize Direct3d Hooks" );
		return false;
	}

	// The launcher check and the legal notice.
	FillWithNops( "E8 ? ? ? ? 84 C0 75 0C B2 01 B9 2F", 21 );
	FillWithNops( "72 1F E8 ? ? ? ? 8B 0D", 2 );

	m_threads = LocateOperand<pgPtrCollection<ScriptThread>>( "scrThreadCollection", "48 8B C8 EB 03 48 8B CB 48 8B 05", 11 );
	m_threadId = LocateOperand<uint32_t>( "scrThreadId", "89 15 ? ? ? ? 48 8B 0C D8", 2 );
	m_threadCount = LocateOperand<uint32_t>( "scrThreadCount", "FF 0D ? ? ? ? 48 8B F9", 2 );
	m_registrations = LocateOperand<NativeRegistration *>( "registrationTable", "76 32 48 8B 53 40", 9 );
	m_scriptHandlerMgr = LocateOperand<scriptHandlerMgr>( "g_scriptHandlerMgr", "74 17 48 8B C8 E8 ? ? ? ? 48 8D 0D", 13 );
	m_gameState = LocateOperand<eGameState>( "gameState", "83 3D ? ? ? ? ? 8A D9 74 0A", 2, 1 );
	m_globals = LocateOperand<__int64 *>( "g_globalPtr", "4C 8D 05 ? ? ? ? 4D 8B 08 4D 85 C9 74 11", 3 );

	const uint32_t * tlsOffset = pattern( "48 8B 04 D0 4A 8B 14 00 48 8B 01 F3 44 0F 2C 42 20" ).count( 1 ).get( 0 ).get<uint32_t>( -4 );
	if ( tlsOffset == nullptr ) {
		LOG_ERROR( "Unable to find activeThreadTlsOffset" );
	}

	if ( !m_threads || !m_threadId || !m_threadCount || !m_registrations || !m_scriptHandlerMgr || !m_gameState || !m_globals || !tlsOffset ) {
		return false;
	}

	m_activeThreadTlsOffset = *tlsOffset;
	LOG_DEBUG( "activeThreadTlsOffset 0x%.8X", m_activeThreadTlsOffset );

	// Fixes up the vector results of a native; a build without it returns them as the handler left them.
	m_setVectorResults = pattern( "83 79 18 ? 48 8B D1 74 4A FF 4A 18" ).count( 1 ).get( 0 ).get<void( scrNativeCallContext * )>();

	LOG_PRINT( "Game version is %s (%d)", GameBuild::Name( m_version ).c_str(), m_version );

	m_pools.Initialize();

	LOG_PRINT( "Checking if game is ready..." );
	while ( !m_threads->begin() ) {
		Sleep( 100 );
	}
	LOG_PRINT( "Game ready" );

	LOG_DEBUG( "GtaThread collection size %d", m_threads->count() );
	return true;
}

void RageV::AttachThread( ScriptThread * thread ) {

	int slot = 0;
	for ( auto & itThread : *m_threads ) {

		if ( itThread->GetContext()->m_iThreadId == 0 ) {
			break;
		}

		slot++;
	}

	if ( slot == m_threads->count() ) {
		LOG_ERROR( "No free script thread slot" );
		return;
	}

	thread->Reset( ( *m_threadCount ) + 1, nullptr, 0 );

	if ( *m_threadId == 0 ) {
		( *m_threadId )++;
	}

	thread->GetContext()->m_iThreadId = *m_threadId;

	( *m_threadCount )++;
	( *m_threadId )++;

	m_threads->set( static_cast<uint16_t>( slot ), thread );

	LOG_DEBUG( "Created thread, id %d", thread->GetId() );
}

scrThread *& RageV::ActiveThread() {

	return ThreadLocalStorage::Get<scrThread *>( m_activeThreadTlsOffset );
}

bool RageV::IsPlaying() const {

	return m_gameState == nullptr || *m_gameState == GameStatePlaying;
}

ScriptEngine::NativeHandler RageV::GetNativeHandler( uint64_t oldHash ) {

	auto cached = m_handlers.find( oldHash );
	if ( cached != m_handlers.end() ) {
		return cached->second;
	}

	if ( m_registrations == nullptr ) {
		return nullptr;
	}

	NativeHandler handler = nullptr;

	const uint64_t newHash = TranslateHash( oldHash );
	if ( newHash == 0 ) {
		LOG_DEBUG( "No hash of the running build for native %llX", oldHash );
	}

	for ( NativeRegistration * table = newHash ? m_registrations[newHash & 0xFF] : nullptr; table && !handler; table = table->getNextRegistration() ) {
		for ( uint32_t i = 0; i < table->getNumEntries(); i++ ) {
			if ( newHash == table->getHash( i ) ) {
				handler = table->handlers[i];
				break;
			}
		}
	}

	m_handlers[oldHash] = handler;
	return handler;
}

uint64_t * RageV::CallNative( NativeHandler handler, NativeContext * context ) {

	handler( context );

	if ( m_setVectorResults ) {
		m_setVectorResults( context );
	}

	return reinterpret_cast<uint64_t *>( context->GetResultPointer() );
}

// natives.h names each native by one constant hash, while the title's own hash for it changes between builds. The
// hash map lists every native's hash per revision, and the SDK's hash may sit in any column of its row. From the
// column where it is found, the row's newest non-zero hash up to the running build's column is the build's hash.
uint64_t RageV::TranslateHash( uint64_t oldHash ) const {

	if ( m_hashMapDepth == 0 ) {
		return oldHash;
	}

	for ( int i = 0; i < fullHashMapCount; i++ ) {
		for ( int j = 0; j <= m_hashMapDepth; j++ ) {

			if ( fullHashMap[i][j] != oldHash ) {
				continue;
			}

			for ( int k = m_hashMapDepth; k > j; k-- ) {
				if ( fullHashMap[i][k] != 0 ) {
					return fullHashMap[i][k];
				}
			}
			return oldHash;
		}
	}

	return 0;
}

uint64_t * RageV::GetGlobal( int index ) {

	if ( m_globals == nullptr ) {
		return nullptr;
	}

	return reinterpret_cast<uint64_t *>( &m_globals[index >> 18 & 0x3F][index & 0x3FFFF] );
}

Overlay & RageV::GetOverlay() {

	return g_D3DHook;
}

#if _DEBUG
int RageV::DumpNativeHandlers() {

	int count = 0;
	FILE * dumpfile = fopen( "dumped_natives.log", "w" );
	if ( dumpfile == nullptr || m_registrations == nullptr ) {
		return 0;
	}

	for ( int x = 0; x < 0xFF; x++ ) {
		for ( NativeRegistration * table = m_registrations[x]; table; table = table->getNextRegistration() ) {
			for ( uint32_t i = 0; i < table->getNumEntries(); i++ ) {
				fprintf( dumpfile, "%llX => %p\n", table->getHash( i ), table->handlers[i] );
				count++;
			}
		}
	}

	fclose( dumpfile );
	LOG_DEBUG( "Dumped %d native hashes and handlers", count );
	return count;
}
#endif
