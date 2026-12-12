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

namespace {

	// The game's script program of native wrappers, and its function that creates a ped and returns the task.
	const uint32_t NativeProgram = 0x48391B87;
	const uint32_t CreatePedFunction = 0x18247;
	const uint32_t CreatePedArgCount = 13;
	const unsigned char CreatePedCode[] = {
		0x37, 0xAB, 0x95, 0x7A, 0x08, 0xB0, 0x17, 0xE0, 0x5E, 0xA4, 0xEB, 0x85, 0xC2, 0x1C, 0xE0, 0xAB, 0x9D, 0xAA,
		0x66, 0x33, 0x47, 0x96, 0x6D, 0xA7, 0xB6, 0x1F, 0xCD, 0x35, 0xA8, 0x8B, 0x22, 0x47, 0xB5, 0x8D, 0xE6 };

	const uint32_t EntityScriptHeap = 2;
	const int TaskFinished = 5;
	const uint64_t PedTestTimeoutMs = 15000;

	// A program's bytecode is at +0xE8.
	bool IsCreatePedFunction( const void * program ) {

		__try {
			const unsigned char * code = *reinterpret_cast<const unsigned char * const *>( static_cast<const char *>( program ) + 0xE8 );
			return code != nullptr && memcmp( code + CreatePedFunction, CreatePedCode, sizeof( CreatePedCode ) ) == 0;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	bool ReadOwningScript( char( *getOwningScript )( uint32_t * ), uint32_t * script ) {

		__try {
			getOwningScript( script );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	// A task keeps its status in the byte at +0x12 and its result, an entity reference, at +0x28.
	bool ReadTask( uint64_t task, int * status, uint64_t * reference ) {

		__try {
			const uint64_t * words = reinterpret_cast<const uint64_t *>( task );
			*status = static_cast<int>( ( words[2] >> 16 ) & 0xFF );
			reference[0] = words[5];
			reference[1] = words[6];
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	bool Unpin( int64_t( *unpin )( uint32_t * ), uint32_t * holder ) {

		__try {
			unpin( holder );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}
}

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

	// Each skips the function's TLS reads, as above. A task is only kept alive by a pin, and its entity only made
	// under the script heap that holds entities.
	m_enterScriptHeap = pattern( "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 38 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 01 4C 8D B8" ).count( 1 ).get( 0 ).get<uint32_t *( uint32_t *, uint32_t )>( 0 );
	m_leaveScriptHeap = pattern( "41 57 41 56 41 54 56 57 53 48 83 EC 28 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 8B 39 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 89 B8 ? ? 00 00 83 FF 04" ).count( 1 ).get( 0 ).get<int64_t( uint32_t * )>( 0 );
	m_pinScriptObject = pattern( "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 48 8B 98 ? ? 00 00 48 85 DB 0F 94 C0 48 85 FF" ).count( 1 ).get( 0 ).get<int64_t( uint32_t *, void * )>( 0 );
	m_unpinScriptObject = pattern( "41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE 0F 84 ? ? ? ? 48 8D 4C 24 20 BA 02 00 00 00 E8 ? ? ? ? 8B 05" ).count( 1 ).get( 0 ).get<int64_t( uint32_t * )>( 0 );
	m_getOwningScript = pattern( "56 57 53 48 83 EC 30 48 8D 7C 24 2C 48 89 CE 48 89 F9 E8 ? ? ? ? 8B 0F 31 DB 85 C9 74 ? E8 ? ? ? ? 48 85 C0 74 ? 8A 80 44 03 00 00 3C 07 74 ? 8B 7C 24 2C 89 F9 E8 ? ? ? ? 48 8B 08 48 8B 51 58" ).count( 1 ).get( 0 ).get<char( uint32_t * )>( 0 );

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

void ScriptEngine_VI::ObserveScriptCall( void * vmThread, const ScriptFunctionRef * function, uint32_t argCount, uint32_t resultCount ) {

	const bool native = ( function->offset & 0x80000000 ) != 0;
	const uint32_t program = native || function->program == nullptr ? 0 : *reinterpret_cast<const uint32_t *>( static_cast<const char *>( function->program ) + 0x10 );
	if ( program == NativeProgram ) {
		m_nativeProgram.store( function->program );
	}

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

	static thread_local int depth = 0;

	ScriptEngine_VI & engine = Instance();
	engine.ObserveScriptCall( vmThread, function, argCount, resultCount );

	++depth;
	const int64_t result = engine.m_callScriptFunction( vmThread, function, argCount, args, results, resultCount );

	// The VM thread is idle once the engine's outermost call on it returns.
	if ( --depth == 0 && engine.m_pedTest.stage.load() != PedCreationTest::Idle ) {
		engine.RunPedCreationTest( vmThread );
	}
	return result;
}

// Arguments first, results after them, as a native handler writes them.
bool ScriptEngine_VI::CallEngineNative( uint64_t hash, uint64_t * slots, uint32_t argCount ) {

	const NativeHandler handler = GetKnownNative( hash );
	if ( handler == nullptr ) {
		return false;
	}

	NativeFrame frame = { slots, slots + argCount, argCount, 0 };
	reinterpret_cast<NativeHandlerFunction>( handler )( &frame );
	return true;
}

void ScriptEngine_VI::RequestPedCreation() {

	uint64_t ped[2] = {};
	uint64_t model[3] = {};
	uint64_t coords[5] = {};
	uint64_t heading[3] = {};

	if ( !CallEngineNative( 0x6471F11FF69D8A77, ped, 0 ) ) {	// PLAYER_PED_ID
		LOG_PRINT( "Ped creation test: no PLAYER_PED_ID in this build" );
		return;
	}
	model[0] = coords[0] = heading[0] = ped[0];
	model[1] = coords[1] = heading[1] = ped[1];

	const bool read = CallEngineNative( 0x6DEF2C9A2589560C, model, 2 )		// GET_ENTITY_MODEL
		&& CallEngineNative( 0x6C660BB25792A0F9, coords, 3 )				// GET_ENTITY_COORDS
		&& CallEngineNative( 0x91D0AAF83DCF226A, heading, 2 );				// GET_ENTITY_HEADING
	if ( !read || model[2] == 0 ) {
		LOG_PRINT( "Ped creation test: the player ped %llX:%llX gave no model", ped[0], ped[1] );
		return;
	}

	float x;
	uint32_t xBits = static_cast<uint32_t>( coords[3] );
	memcpy( &x, &xBits, sizeof( x ) );
	x += 2.0f;
	memcpy( &xBits, &x, sizeof( x ) );

	m_pedTest.model = model[2];
	m_pedTest.positionXY = ( coords[3] & 0xFFFFFFFF00000000 ) | xBits;
	m_pedTest.positionZ = coords[4] & 0xFFFFFFFF;
	m_pedTest.heading = heading[2] & 0xFFFFFFFF;
	m_pedTest.deadline = GetTickCount64() + PedTestTimeoutMs;
	m_pedTest.waitLogged = false;

	LOG_PRINT( "Ped creation test: asked for model %llX beside player ped %llX:%llX (position words %llX %llX)",
		m_pedTest.model, ped[0], ped[1], m_pedTest.positionXY, m_pedTest.positionZ );
	m_pedTest.stage.store( PedCreationTest::Requested );
}

void ScriptEngine_VI::RunPedCreationTest( void * vmThread ) {

	if ( m_pedTest.busy.test_and_set() ) {
		return;
	}

	// Engine code finds the calling script through this slot; the VM thread is the object the engine puts there.
	void *& holderSlot = ThreadLocalStorage::Get<void *>( m_activeThreadTlsOffset );
	void * const savedHolder = holderSlot;
	holderSlot = vmThread;

	const int stage = m_pedTest.stage.load();
	if ( stage == PedCreationTest::Requested ) {
		StartPedCreation( vmThread );
	} else if ( stage == PedCreationTest::Waiting ) {
		PollPedCreation();
	}

	holderSlot = savedHolder;
	m_pedTest.busy.clear();
}

void ScriptEngine_VI::StartPedCreation( void * vmThread ) {

	PedCreationTest & test = m_pedTest;
	void * const program = m_nativeProgram.load();

	// The engine makes no ped for a script that may not own one, so the call waits for a VM thread running one that may.
	uint32_t owner = 0;
	if ( program == nullptr || !ReadOwningScript( m_getOwningScript, &owner ) || owner == 0 ) {
		if ( !test.waitLogged ) {
			test.waitLogged = true;
			LOG_PRINT( "Ped creation test: waiting, wrapper program %p, owning script %u", program, owner );
		}
		if ( GetTickCount64() > test.deadline ) {
			LOG_PRINT( "Ped creation test: no script thread that may own a ped came by; given up" );
			test.stage.store( PedCreationTest::Idle );
		}
		return;
	}

	if ( !IsCreatePedFunction( program ) ) {
		LOG_PRINT( "Ped creation test: the wrapper program holds other code at 0x%X; not called", CreatePedFunction );
		test.stage.store( PedCreationTest::Idle );
		return;
	}

	uint64_t args[CreatePedArgCount] = {};
	args[0] = test.model;
	args[1] = test.positionXY;
	args[2] = test.positionZ;
	args[3] = test.heading;
	args[6] = 1;
	args[10] = 1;

	const ScriptFunctionRef function = { CreatePedFunction, 0, program };
	const uint32_t scriptThread = static_cast<ActiveThreadHolder *>( vmThread )->activeThread ? static_cast<ActiveThreadHolder *>( vmThread )->activeThread->id : 0;
	memset( test.pin, 0, sizeof( test.pin ) );
	test.task = 0;

	bool entered = false;
	bool completed = false;
	alignas( 16 ) uint32_t heapScope[16] = {};
	__try {
		m_enterScriptHeap( heapScope, EntityScriptHeap );
		entered = true;

		// The VM thread's state byte at +0x10 is 1 while it runs.
		uint8_t & state = *( static_cast<uint8_t *>( vmThread ) + 0x10 );
		const uint8_t savedState = state;
		state = 1;
		m_callScriptFunction( vmThread, &function, CreatePedArgCount, args, &test.task, 1 );
		state = savedState;

		if ( test.task > 0x10000 ) {
			m_pinScriptObject( test.pin, reinterpret_cast<void *>( test.task ) );
		}
		completed = true;
	} __except ( EXCEPTION_EXECUTE_HANDLER ) {
		completed = false;
	}
	if ( entered ) {
		__try {
			m_leaveScriptHeap( heapScope );
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			completed = false;
		}
	}

	int status = -1;
	uint64_t reference[2] = {};
	const bool pinned = ( test.pin[0] & 0xF ) == 2;
	const bool readable = completed && test.task > 0x10000 && ReadTask( test.task, &status, reference );
	LOG_PRINT( "Ped creation test: call %s on script thread %u (owning script %u, OS thread %u), task %llX, status %d, pin %08X %08X %08X",
		completed ? "returned" : "FAULTED", scriptThread, owner, GetCurrentThreadId(), test.task, status, test.pin[0], test.pin[1], test.pin[2] );

	if ( !readable || !pinned ) {
		LOG_PRINT( "Ped creation test: no pinned task to wait for; ended" );
		EndPedCreation();
		return;
	}

	test.deadline = GetTickCount64() + PedTestTimeoutMs;
	test.stage.store( PedCreationTest::Waiting );
}

void ScriptEngine_VI::PollPedCreation() {

	PedCreationTest & test = m_pedTest;

	int status = -1;
	uint64_t reference[2] = {};
	if ( !ReadTask( test.task, &status, reference ) ) {
		LOG_PRINT( "Ped creation test: task %llX became unreadable; ended", test.task );
		EndPedCreation();
		return;
	}

	if ( status == TaskFinished ) {
		LOG_PRINT( "Ped creation test: task finished, ped reference %llX:%llX", reference[0], reference[1] );
		EndPedCreation();
	} else if ( GetTickCount64() > test.deadline ) {
		LOG_PRINT( "Ped creation test: task still at status %d after %llu ms; given up", status, PedTestTimeoutMs );
		EndPedCreation();
	}
}

void ScriptEngine_VI::EndPedCreation() {

	if ( m_pedTest.pin[0] != 0 && !Unpin( m_unpinScriptObject, m_pedTest.pin ) ) {
		LOG_PRINT( "Ped creation test: releasing the pin faulted" );
	}
	memset( m_pedTest.pin, 0, sizeof( m_pedTest.pin ) );
	m_pedTest.task = 0;
	m_pedTest.stage.store( PedCreationTest::Idle );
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

	if ( engine.m_pedTest.enabled ) {
		const bool keyDown = ( GetAsyncKeyState( VK_F9 ) & 0x8000 ) != 0;
		if ( keyDown && !engine.m_pedTest.keyDown && engine.m_pedTest.stage.load() == PedCreationTest::Idle ) {
			engine.RequestPedCreation();
		}
		engine.m_pedTest.keyDown = keyDown;
	}

	holder->activeThread = savedThread;
	holderSlot = savedHolder;
}

bool ScriptEngine_VI::InstallThread( ScriptThread * thread ) {

	m_pluginThread = thread;
	const bool hooked = m_callScriptFunction != nullptr && CreateHook( m_callScriptFunction, &OnCallScriptFunction );
	if ( !hooked ) {
		LOG_WARNING( "Unable to hook the script function call" );
	}

	char setting[8];
	if ( GetEnvironmentVariableA( "OPENVHOOK_VI_PED_TEST", setting, sizeof( setting ) ) != 0 ) {
		m_pedTest.enabled = hooked && m_enterScriptHeap != nullptr && m_leaveScriptHeap != nullptr && m_pinScriptObject != nullptr
			&& m_unpinScriptObject != nullptr && m_getOwningScript != nullptr;
		LOG_PRINT( m_pedTest.enabled ? "Ped creation test is on: F9 creates a ped beside the player"
			: "Ped creation test is off: script call hook %d, heap enter %p, leave %p, pin %p, unpin %p, owning script %p",
			hooked, m_enterScriptHeap, m_leaveScriptHeap, m_pinScriptObject, m_unpinScriptObject, m_getOwningScript );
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
