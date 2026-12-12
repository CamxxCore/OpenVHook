#include "ScriptEngine_VI.h"
#include "ScriptThread.h"
#include "..\Utility\GameImage.h"
#include "..\Utility\Hooking.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\Utility\ThreadLocalStorage.h"
#include "..\DirectXHook\DX12Hook.h"

using namespace Utility;
using namespace rage::six;

ScriptEngine_VI & ScriptEngine_VI::Instance() {

	static ScriptEngine_VI engine;
	return engine;
}

bool ScriptEngine_VI::Locate() {

	if ( FindPattern<uint32_t>( "handleEpoch", "8B 0D ? ? ? ? C1 E1 16 8D AC 08", 2 ) == nullptr ) {
		return false;
	}

	if ( !m_pools.Initialize() ) {
		LOG_ERROR( "Some slot pools were not found" );
	}

	pattern_match holderLoad = pattern( "48 8B 00 48 8B 90 ? ? ? ? 31 C0 48 85 D2 75 03 89 01 C3" ).count( 1 ).get( 0 );
	pattern_match tableLookup = pattern( "44 8B 05 ? ? ? ? 45 85 C0 0F 84 ? ? ? ? 89 F0 41 FF C8 C1 E8 10 31 F0 69 C0 6B CA EB 85" ).count( 1 ).get( 0 );
	m_updateAll = pattern( "41 57 41 56 56 57 55 53 48 83 EC 28 48 8D B1 10 07 00 00" ).count( 1 ).get( 0 ).get<void( void * )>( 0 );
	if ( holderLoad.get<char>() == nullptr || tableLookup.get<char>() == nullptr || m_updateAll == nullptr ) {
		LOG_ERROR( "Unable to find the script thread holder, thread table or scrThread::UpdateAll" );
		return false;
	}

	m_activeThreadTlsOffset = *holderLoad.get<uint32_t>( 6 );

	// The nine bytes before the holder load are either a gs:[58h] read or a call to a TLS accessor function.
	if ( *holderLoad.get<uint8_t>( -9 ) == 0xE8 ) {
		ThreadLocalStorage::SetAccessor( holderLoad.resolve<char **( )>( -8 ) );
	}

	m_threadTableSize = tableLookup.resolve<uint32_t>( 3 );

	// The table pointer load follows the size load within the same lookup.
	char * tableRef = tableLookup.get<char>();
	auto tableLoads = pattern( "48 8B 15 ? ? ? ? 44 21 C0 49 89 C1 49 C1 E1 04" );
	for ( size_t i = 0; i < tableLoads.size() && m_threadTable == nullptr; i++ ) {
		pattern_match & load = tableLoads.get( static_cast<int>( i ) );
		if ( load.get<char>() > tableRef && load.get<char>() < tableRef + 0x80 ) {
			m_threadTable = load.resolve<ThreadTableEntry *>( 3 );
		}
	}
	if ( m_threadTable == nullptr ) {
		LOG_ERROR( "Unable to find the script thread table" );
		return false;
	}

	// The engine's own entry for calling a script function; the active thread slot holds the object it is a method of.
	// The nine bytes left open are its TLS read, which is a gs:[58h] load or a call to the TLS accessor.
	m_callScriptFunctionEntry = pattern( "41 57 41 56 41 54 56 57 55 53 48 83 EC 30 48 8B 41 08 48 89 CE ? ? ? ? ? ? ? ? ? 4C 89 CB 44 89 C5 49 89 D6 44 8B B8" ).count( 1 ).get( 0 ).get<void>( 0 );
	m_callScriptFunction = reinterpret_cast<CallScriptFunction>( m_callScriptFunctionEntry );
	if ( m_callScriptFunction == nullptr ) {
		LOG_WARNING( "Unable to find the script function call" );
	}

	const size_t natives = CollectNativeHandlers();
	m_legacyNatives.SetPlayerPedNative( reinterpret_cast<NativeHandlerFunction>( GetKnownNative( g_legacyPlayerPedNative ) ) );
	LOG_PRINT( "%zu native handlers, active thread TLS +0x%X%s", natives, m_activeThreadTlsOffset, ThreadLocalStorage::HasAccessor() ? " (TLS accessor)" : "" );
	return natives != 0;
}

// A handler starts at the unwind-described function holding the check (prologues save up to 0x40 bytes of registers
// first) or, for leaf handlers without unwind data, at the 16-byte aligned check itself.
size_t ScriptEngine_VI::CollectNativeHandlers() {

	// Every handler checks "cmp dword [rcx+10h], 0; js" and on that branch stores its own 64-bit hash with
	// "mov reg, imm64".
	auto tryReadNativeHash = []( const uint8_t* check, uintptr_t codeEnd, uint64_t& hash ) {

		const uint8_t* branch = nullptr;
		for ( int k = 4; k < 20; k++ ) {
			if ( check[k] == 0x78 ) {
				branch = check + k + 2 + static_cast<int8_t>( check[k + 1] );
				break;
			}
			if ( check[k] == 0x0F && check[k + 1] == 0x88 ) {
				branch = check + k + 6 + *reinterpret_cast<const int32_t*>( check + k + 2 );
				break;
			}
		}

		if ( branch == nullptr || reinterpret_cast<uintptr_t>( branch ) + 34 > codeEnd ) {
			return false;
		}

		for ( int m = 0; m < 24; m++ ) {
			if ( ( branch[m] == 0x48 || branch[m] == 0x49 ) && branch[m + 1] >= 0xB8 && branch[m + 1] <= 0xBF ) {
				hash = *reinterpret_cast<const uint64_t*>( branch + m + 2 );
				return hash != 0;
			}
		}
		return false;
	};

	m_codeBegin = GetGameImage().codeBegin;
	m_codeEnd = GetGameImage().codeEnd;
	const uintptr_t codeEnd = m_codeEnd;
	auto checks = pattern( "83 79 10 00" );

	for ( size_t i = 0; i < checks.size(); i++ ) {

		uint8_t * check = checks.get( static_cast<int>( i ) ).get<uint8_t>();
		uint64_t hash = 0;
		if ( !tryReadNativeHash( check, codeEnd, hash ) ) continue;

		const uintptr_t address = reinterpret_cast<uintptr_t>( check );
		uintptr_t start = FindFunctionStart( address );
		if ( start == 0 || address - start > 0x40 ) {
			if ( address & 0xF ) continue;
			start = address;
		}

		AddNative( hash, reinterpret_cast<NativeHandler>( start ) );
	}

	return GetNativeCount();
}

scrThread * ScriptEngine_VI::FindLiveThread() const {

	if ( m_threadTableSize == nullptr || m_threadTable == nullptr || *m_threadTable == nullptr ) {
		return nullptr;
	}

	const uint32_t size = *m_threadTableSize;

	scrThread * fallback = nullptr;
	for ( uint32_t i = 0; i < size; i++ ) {

		const ThreadTableEntry & entry = ( *m_threadTable )[i];
		if ( entry.threadId == 0 || entry.thread == nullptr || entry.thread->state == 7 || entry.thread->id != entry.threadId ) continue;

		if ( entry.thread->programContext != nullptr ) {
			return entry.thread;
		}
		if ( fallback == nullptr ) {
			fallback = entry.thread;
		}
	}
	return fallback;
}

void ScriptEngine_VI::LogTickContext( const ActiveThreadHolder * installed, const scrThread * liveThread ) const {

	// The script heap index sits 0x20 below the holder slot in this build's TLS block.
	const uint32_t heap = ThreadLocalStorage::Get<uint32_t>( m_activeThreadTlsOffset - 0x20 );

	if ( installed == nullptr ) {
		LOG_PRINT( "Tick context: no engine thread holder, script heap %u, live thread %u, OS thread %u", heap, liveThread->id, GetCurrentThreadId() );
		return;
	}

	const uintptr_t base = GetGameImage().base;
	void * const * const methods = *reinterpret_cast<void * const * const *>( installed );

	MEMORY_BASIC_INFORMATION region = {};
	const bool readable = methods != nullptr && VirtualQuery( methods, &region, sizeof( region ) ) != 0 && region.State == MEM_COMMIT
		&& reinterpret_cast<uintptr_t>( region.BaseAddress ) + region.RegionSize >= reinterpret_cast<uintptr_t>( methods ) + 32 * sizeof( void * );
	if ( !readable ) {
		LOG_PRINT( "Tick context: engine thread holder %p has no method table, script heap %u, live thread %u", installed, heap, liveThread->id );
		return;
	}

	int callSlot = -1;
	for ( int i = 0; i < 32 && callSlot < 0 && m_callScriptFunctionEntry != nullptr; i++ ) {
		if ( methods[i] == m_callScriptFunctionEntry ) {
			callSlot = i;
		}
	}

	LOG_PRINT( "Tick context: engine thread holder %p, methods +0x%llX, script function call in slot %d, slot 4 +0x%llX, script heap %u, active thread %u, live thread %u, OS thread %u",
		installed, reinterpret_cast<uintptr_t>( methods ) - base, callSlot, reinterpret_cast<uintptr_t>( methods[4] ) - base, heap,
		installed->activeThread ? installed->activeThread->id : 0, liveThread->id, GetCurrentThreadId() );
}

void ScriptEngine_VI::LogScriptCall( void * vmThread, const ScriptFunctionRef * function, uint32_t argCount, uint32_t resultCount ) {

	const bool native = ( function->offset & 0x80000000 ) != 0;
	const uint32_t program = native || function->program == nullptr ? 0 : *reinterpret_cast<const uint32_t *>( static_cast<const char *>( function->program ) + 0x10 );

	int count = m_loggedProgramCount.load();
	for ( int i = 0; i < count; i++ ) {
		if ( m_loggedPrograms[i].load() == program ) {
			return;
		}
	}
	if ( count >= MaxLoggedPrograms || !m_loggedProgramCount.compare_exchange_strong( count, count + 1 ) ) {
		return;
	}
	m_loggedPrograms[count].store( program );

	const scrThread * thread = static_cast<const ActiveThreadHolder *>( vmThread )->activeThread;
	const uintptr_t methods = *static_cast<const uintptr_t *>( vmThread );
	const uint32_t heap = ThreadLocalStorage::Get<uint32_t>( m_activeThreadTlsOffset - 0x20 );
	LOG_PRINT( "Script call: %s %08X at 0x%X, %u arguments, %u results, script thread %u, VM thread %p with methods +0x%llX, script heap %u, OS thread %u",
		native ? "native" : "program", program, function->offset, argCount, resultCount, thread ? thread->id : 0, vmThread, methods - GetGameImage().base, heap, GetCurrentThreadId() );
}

int64_t ScriptEngine_VI::OnCallScriptFunction( void * vmThread, const ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount ) {

	ScriptEngine_VI & engine = Instance();
	engine.LogScriptCall( vmThread, function, argCount, resultCount );
	return engine.m_callScriptFunction( vmThread, function, argCount, args, results, resultCount );
}

// Natives read their command context through the TLS holder's active thread, so a live engine script thread is made
// active for the plugin tick, through a holder on this frame when none is installed.
void ScriptEngine_VI::Update( void * threads ) {

	ScriptEngine_VI & engine = Instance();
	engine.m_updateAll( threads );

	ActiveThreadHolder *& holderSlot = ThreadLocalStorage::Get<ActiveThreadHolder *>( engine.m_activeThreadTlsOffset );
	scrThread * liveThread = engine.FindLiveThread();
	if ( liveThread == nullptr ) {
		engine.m_pluginThread->DoRun();
		return;
	}

	if ( !engine.m_tickContextLogged ) {
		engine.m_tickContextLogged = true;
		engine.LogTickContext( holderSlot, liveThread );
	}

	ActiveThreadHolder tickHolder = {};
	ActiveThreadHolder * savedHolder = holderSlot;
	ActiveThreadHolder * holder = savedHolder ? savedHolder : &tickHolder;
	scrThread * savedThread = holder->activeThread;

	holderSlot = holder;
	holder->activeThread = liveThread;
	engine.m_pluginThread->DoRun();
	holder->activeThread = savedThread;
	holderSlot = savedHolder;
}

bool ScriptEngine_VI::InstallThread( ScriptThread * thread ) {

	m_pluginThread = thread;
	if ( m_callScriptFunction != nullptr && !CreateHook( m_callScriptFunction, &OnCallScriptFunction ) ) {
		LOG_WARNING( "Unable to hook the script function call" );
	}
	return m_updateAll != nullptr && CreateHook( m_updateAll, &Update ) && ApplyHooks();
}

ScriptEngine::NativeHandler ScriptEngine_VI::FindNative( uint64_t hash ) {

	const LegacyNative * native = LegacyNatives_VI::Find( hash );
	if ( native == nullptr ) {
		LOG_WARNING( "Native %llX is not in this build and maps to no native of it; calls return zero", hash );
		return nullptr;
	}

	const NativeHandler handler = GetKnownNative( native->hashVI );
	if ( handler == nullptr ) {
		LOG_WARNING( "Native %llX maps to %llX, which this build lacks; calls return zero", hash, native->hashVI );
		return nullptr;
	}

	LOG_DEBUG( "Grand Theft Auto V native %llX is called as %llX", hash, native->hashVI );
	m_legacyCalls.push_back( { native, reinterpret_cast<NativeHandlerFunction>( handler ) } );
	return &m_legacyCalls.back();
}

uint64_t * ScriptEngine_VI::InvokeNative( NativeHandler handler, NativeContext & context ) {

	const uintptr_t address = reinterpret_cast<uintptr_t>( handler );
	if ( address < m_codeBegin || address >= m_codeEnd ) {
		const LegacyCall & call = *static_cast<const LegacyCall *>( handler );
		return m_legacyNatives.Invoke( *call.native, call.handler, context );
	}

	auto args = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	NativeFrame frame = { args, args + context.GetArgumentCount(), static_cast<uint32_t>( context.GetArgumentCount() ), 0 };
	reinterpret_cast<NativeHandlerFunction>( handler )( &frame );
	return reinterpret_cast<uint64_t *>( frame.results );
}

Overlay & ScriptEngine_VI::GetOverlay() {

	return g_d3d12Hook;
}
