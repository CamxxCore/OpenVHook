#include "ScriptEngine.h"
#include "ScriptManager.h"
#include "..\Utility\Game.h"
#include "..\Utility\Hooking.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\DirectXHook\DX12Hook.h"

#include <atomic>

using namespace Utility;
using namespace rage::six;

// RAGE as Grand Theft Auto VI ships it: plugin scripts tick from a hook on the engine's per-frame thread sweep, and every
// native handler is found in the code by the hash it carries, so the SDK's hash is the engine's own.
class ScriptEngine_VI final : public ScriptEngine {
public:

	static ScriptEngine_VI &	Instance();

	bool						IsPlaying() const override { return true; }
	int							GetGameVersion() const override { return -1; }
	uint64_t *					GetGlobal( int ) override { return nullptr; }
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }
	Overlay &					GetOverlay() override;

protected:

	bool						Initialize() override;
	bool						Attach() override;
	uint8_t *					FindEntity( int handle ) override { return m_pools.FindObject( handle ); }

private:

	ScriptEngine_VI() = default;

	// Reads the thread table and the active thread slot out of the code Initialize found.
	bool						ResolveThreadAccess();
	NativeInvoker::HandlerMap	CollectNativeHandlers();
	rage::six::scrThread *		FindLiveThread() const;

	typedef int64_t( *CallScriptFunction )( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );

	static int64_t				OnCallScriptFunction( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );

	// Reports the first call the engine makes into each script program, and keeps the program the test calls into.
	void						ObserveScriptCall( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, uint32_t resultCount );

	typedef uint32_t *( *EnterScriptHeap )( uint32_t * scope, uint32_t heap );
	typedef int64_t( *LeaveScriptHeap )( uint32_t * scope );
	typedef int64_t( *PinScriptObject )( uint32_t * holder, void * object );
	typedef int64_t( *UnpinScriptObject )( uint32_t * holder );
	typedef char( *GetOwningScript )( uint32_t * script );

	// OPENVHOOK_VI_PED_TEST turns this on: F9 creates a ped and F10 a vehicle beside the player through a script
	// function, which is how a native that returns a task can be called. The plugin tick asks; a script VM thread answers.
	struct CreationTest {
		enum Stage { Idle, Requested, Waiting };
		static constexpr uint32_t ArgCount = 13;

		bool					enabled = false;
		bool					pedKeyDown = false;
		bool					vehicleKeyDown = false;
		std::atomic<int>		stage{ Idle };
		std::atomic_flag		busy = ATOMIC_FLAG_INIT;
		bool					vehicle = false;
		uint64_t				args[ArgCount] = {};
		uint64_t				deadline = 0;
		bool					waitLogged = false;
		uint64_t				task = 0;
		uint32_t				pin[4] = {};
	};

	// Where the vehicle wrapper lies, as an offset from the code of the program it was placed for.
	struct VehicleWrapper {
		void *					program = nullptr;
		uintptr_t				code = 0;
		uint32_t				offset = 0;
	};

	bool						CallEngineNative( uint64_t hash, uint64_t * slots, uint32_t argCount );
	void						RequestCreation( bool vehicle );
	void						RunCreationTest( void * vmThread );
	void						StartCreation( void * vmThread );
	bool						CallCreationFunction( void * vmThread, const rage::six::ScriptFunctionRef & function );
	void						PollCreation();
	void						EndCreation();
	bool						PlaceVehicleWrapper( void * program, uint32_t * offset );

	// Reports what the engine has at the active thread slot when plugins tick; a task-returning native calls into it.
	void						LogTickContext( const rage::six::ActiveThreadHolder * installed, const rage::six::scrThread * liveThread ) const;
	static void					OnUpdateAll( void * threads );

	const uint8_t *								m_holderLoad = nullptr;
	const uint8_t *								m_threadTableLookup = nullptr;
	uint32_t									m_activeThreadTlsOffset = 0;
	uint32_t *									m_threadTableSize = nullptr;
	rage::six::ThreadTableEntry **				m_threadTable = nullptr;

	void( *m_updateAll )( void * threads ) = nullptr;
	// The entry is the engine's function; the call goes to it past the hook.
	void *										m_callScriptFunctionEntry = nullptr;
	CallScriptFunction							m_callScriptFunction = nullptr;
	static constexpr int						MaxLoggedPrograms = 24;
	std::atomic<uint32_t>						m_loggedPrograms[MaxLoggedPrograms] = {};
	std::atomic<int>							m_loggedProgramCount{ 0 };
	bool										m_tickContextLogged = false;
	EnterScriptHeap								m_enterScriptHeap = nullptr;
	LeaveScriptHeap								m_leaveScriptHeap = nullptr;
	PinScriptObject								m_pinScriptObject = nullptr;
	UnpinScriptObject							m_unpinScriptObject = nullptr;
	GetOwningScript								m_getOwningScript = nullptr;
	std::atomic<void *>							m_nativeProgram{ nullptr };
	CreationTest								m_creationTest;
	VehicleWrapper								m_vehicleWrapper;

	SlotPools									m_pools;
};

namespace {

	// The game's script program of native wrappers, and its function that creates a ped and returns the task.
	const uint32_t NativeProgram = 0x48391B87;
	const uint32_t CreatePedFunction = 0x18247;
	const unsigned char CreatePedCode[] = {
		0x37, 0xAB, 0x95, 0x7A, 0x08, 0xB0, 0x17, 0xE0, 0x5E, 0xA4, 0xEB, 0x85, 0xC2, 0x1C, 0xE0, 0xAB, 0x9D, 0xAA,
		0x66, 0x33, 0x47, 0x96, 0x6D, 0xA7, 0xB6, 0x1F, 0xCD, 0x35, 0xA8, 0x8B, 0x22, 0x47, 0xB5, 0x8D, 0xE6 };

	// What the ped wrapper names, and what a copy of it names instead to create a vehicle: a task type of the
	// program and a native by its offset in the image, each a four-byte operand at this place in the wrapper.
	const uint32_t NativeProgramCodeSize = 0x30528;
	const uint32_t PedTaskType = 0x517;
	const uint32_t VehicleTaskType = 0xAFA;
	const uint32_t CreatePedNative = 0x4BC8CF0;
	const size_t TaskTypeOperand = 21;
	const size_t NativeOperand = 27;

	const uint64_t BisonModel = 0x090032E09079F6FE;
	const uint32_t EntityScriptHeap = 2;
	const int TaskFinished = 5;
	const uint64_t CreationTimeoutMs = 15000;

	// An operand byte is its plain byte times 0x65, xored with a key byte of its position.
	void ChangeOperand( unsigned char * operand, uint32_t from, uint32_t to ) {

		for ( int i = 0; i < 4; i++ ) {
			operand[i] ^= static_cast<unsigned char>( ( ( from >> ( 8 * i ) ) * 0x65 ) ^ ( ( to >> ( 8 * i ) ) * 0x65 ) );
		}
	}

	// A program has its type count at +0x2C, its 136-byte type records at +0x30 and its code size at +0xF8. The
	// vehicle task type is the record that carries its own index and derives from the built-in task type.
	bool ReadVehicleWrapperSource( const void * program, unsigned char * wrapper, uintptr_t * code ) {

		__try {
			const char * fields = static_cast<const char *>( program );
			const uint32_t typeCount = *reinterpret_cast<const uint32_t *>( fields + 0x2C );
			const char * types = *reinterpret_cast<const char * const *>( fields + 0x30 );
			if ( types == nullptr || typeCount <= VehicleTaskType || *reinterpret_cast<const uint32_t *>( fields + 0xF8 ) != NativeProgramCodeSize ) {
				return false;
			}

			const char * type = types + VehicleTaskType * 136;
			const char * baseType = *reinterpret_cast<const char * const *>( type + 0x20 );
			if ( baseType == nullptr || *reinterpret_cast<const uint32_t *>( type + 0x1C ) != VehicleTaskType
				|| *reinterpret_cast<const uint32_t *>( type + 0x34 ) != 0x8000002F || *reinterpret_cast<const uint32_t *>( baseType + 0x1C ) != 0x8000002E ) {
				return false;
			}

			*code = *reinterpret_cast<const uintptr_t *>( fields + 0xE8 );
			if ( *code == 0 || memcmp( reinterpret_cast<const void *>( *code + CreatePedFunction ), CreatePedCode, sizeof( CreatePedCode ) ) != 0 ) {
				return false;
			}
			memcpy( wrapper, CreatePedCode, sizeof( CreatePedCode ) );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	// A program's 24-byte imports, counted at +0x144 and found at +0x148, can lie after its code. The wrapper goes
	// 0x100 bytes before the end of that memory, where 0x1100 bytes are zero or it already lies.
	bool PlaceInProgramTail( const void * program, uintptr_t code, const unsigned char * wrapper, uintptr_t * place ) {

		__try {
			const char * fields = static_cast<const char *>( program );
			const uint32_t importCount = *reinterpret_cast<const uint32_t *>( fields + 0x144 );
			const uintptr_t imports = *reinterpret_cast<const uintptr_t *>( fields + 0x148 );

			uintptr_t last = code + NativeProgramCodeSize;
			if ( imports > last && importCount < 4096 && imports + importCount * 24 > last ) {
				last = imports + importCount * 24;
			}

			MEMORY_BASIC_INFORMATION region = {};
			if ( VirtualQuery( reinterpret_cast<void *>( last ), &region, sizeof( region ) ) == 0 || region.State != MEM_COMMIT || region.Protect != PAGE_READWRITE ) {
				return false;
			}

			unsigned char * target = static_cast<unsigned char *>( region.BaseAddress ) + region.RegionSize - 0x100;
			const uintptr_t address = reinterpret_cast<uintptr_t>( target );
			if ( address < last + 0x1000 || address - code > UINT32_MAX ) {
				return false;
			}

			if ( memcmp( target, wrapper, sizeof( CreatePedCode ) ) != 0 ) {
				for ( const unsigned char * byte = target - 0x1000; byte < target + 0x100; byte++ ) {
					if ( *byte != 0 ) {
						return false;
					}
				}
				memcpy( target, wrapper, sizeof( CreatePedCode ) );
			}
			*place = address;
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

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

ScriptEngine & ScriptEngine::GetVersionVI() {

	return ScriptEngine_VI::Instance();
}

ScriptEngine_VI & ScriptEngine_VI::Instance() {

	static ScriptEngine_VI engine;
	return engine;
}

bool ScriptEngine_VI::Initialize() {

	const bool handleEpochFound	= FindPatternDispl<uint32_t>( "handleEpoch", "8B 0D ? ? ? ? C1 E1 16 8D AC 08", 2 ) != nullptr;
	m_holderLoad				= FindPattern<uint8_t>( "activeThreadHolder", "48 8B 00 48 8B 90 ? ? ? ? 31 C0 48 85 D2 75 03 89 01 C3" );
	m_threadTableLookup			= FindPattern<uint8_t>( "threadTableLookup", "44 8B 05 ? ? ? ? 45 85 C0 0F 84 ? ? ? ? 89 F0 41 FF C8 C1 E8 10 31 F0 69 C0 6B CA EB 85" );
	m_updateAll					= FindPattern<void( void * )>( "scrThread::UpdateAll", "41 57 41 56 56 57 55 53 48 83 EC 28 48 8D B1 10 07 00 00" );

	// The engine's own entry for calling a script function; the active thread slot holds the object it is a method of.
	// The nine bytes left open are its TLS read, which is a gs:[58h] load or a call to the TLS accessor.
	m_callScriptFunctionEntry	= FindOptionalPattern<void>( "callScriptFunction", "41 57 41 56 41 54 56 57 55 53 48 83 EC 30 48 8B 41 08 48 89 CE ? ? ? ? ? ? ? ? ? 4C 89 CB 44 89 C5 49 89 D6 44 8B B8" );

	// Each skips the function's TLS reads, as above. A task is only kept alive by a pin, and its entity only made
	// under the script heap that holds entities.
	m_enterScriptHeap			= FindOptionalPattern<uint32_t *( uint32_t *, uint32_t )>( "enterScriptHeap", "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 38 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 01 4C 8D B8" );
	m_leaveScriptHeap			= FindOptionalPattern<int64_t( uint32_t * )>( "leaveScriptHeap", "41 57 41 56 41 54 56 57 53 48 83 EC 28 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 8B 39 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 89 B8 ? ? 00 00 83 FF 04" );
	m_pinScriptObject			= FindOptionalPattern<int64_t( uint32_t *, void * )>( "pinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 48 8B 98 ? ? 00 00 48 85 DB 0F 94 C0 48 85 FF" );
	m_unpinScriptObject			= FindOptionalPattern<int64_t( uint32_t * )>( "unpinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE 0F 84 ? ? ? ? 48 8D 4C 24 20 BA 02 00 00 00 E8 ? ? ? ? 8B 05" );
	m_getOwningScript			= FindOptionalPattern<char( uint32_t * )>( "getOwningScript", "56 57 53 48 83 EC 30 48 8D 7C 24 2C 48 89 CE 48 89 F9 E8 ? ? ? ? 8B 0F 31 DB 85 C9 74 ? E8 ? ? ? ? 48 85 C0 74 ? 8A 80 44 03 00 00 3C 07 74 ? 8B 7C 24 2C 89 F9 E8 ? ? ? ? 48 8B 08 48 8B 51 58" );

	m_pools.Initialize();

	return handleEpochFound && m_holderLoad && m_threadTableLookup && m_updateAll;
}

bool ScriptEngine_VI::ResolveThreadAccess() {

	memcpy( &m_activeThreadTlsOffset, m_holderLoad + 6, sizeof( m_activeThreadTlsOffset ) );

	// The nine bytes before the holder load are either a gs:[58h] read or a call to a TLS accessor function.
	if ( m_holderLoad[-9] == 0xE8 ) {
		ThreadLocalStorage::SetAccessor( FollowOperand<char **( )>( m_holderLoad - 8 ) );
	}

	m_threadTableSize = FollowOperand<uint32_t>( m_threadTableLookup + 3 );

	// The table pointer load follows the size load within the same lookup.
	for ( const uint8_t * load : FindAllPatterns( "48 8B 15 ? ? ? ? 44 21 C0 49 89 C1 49 C1 E1 04" ) ) {
		if ( load > m_threadTableLookup && load < m_threadTableLookup + 0x80 ) {
			m_threadTable = FollowOperand<ThreadTableEntry *>( load + 3 );
			return true;
		}
	}

	LOG_ERROR( "Unable to find the script thread table" );
	return false;
}

// A handler starts at the unwind-described function holding the check (prologues save up to 0x40 bytes of registers
// first) or, for leaf handlers without unwind data, at the 16-byte aligned check itself.
NativeInvoker::HandlerMap ScriptEngine_VI::CollectNativeHandlers() {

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

	const uintptr_t codeEnd = GetGameImage().codeEnd;
	NativeInvoker::HandlerMap handlers;

	for ( const uint8_t * check : FindAllPatterns( "83 79 10 00" ) ) {

		uint64_t hash = 0;
		if ( !tryReadNativeHash( check, codeEnd, hash ) ) continue;

		const uintptr_t address = reinterpret_cast<uintptr_t>( check );
		uintptr_t start = FindFunctionStart( address );
		if ( start == 0 || address - start > 0x40 ) {
			if ( address & 0xF ) continue;
			start = address;
		}

		handlers.emplace( hash, reinterpret_cast<NativeHandlerFunction>( start ) );
	}

	return handlers;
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
		LOG_DEBUG( "Tick context: no engine thread holder, script heap %u, live thread %u, OS thread %u", heap, liveThread->id, GetCurrentThreadId() );
		return;
	}

	const uintptr_t base = GetGameImage().base;
	void * const * const methods = *reinterpret_cast<void * const * const *>( installed );

	MEMORY_BASIC_INFORMATION region = {};
	const bool readable = methods != nullptr && VirtualQuery( methods, &region, sizeof( region ) ) != 0 && region.State == MEM_COMMIT
		&& reinterpret_cast<uintptr_t>( region.BaseAddress ) + region.RegionSize >= reinterpret_cast<uintptr_t>( methods ) + 32 * sizeof( void * );
	if ( !readable ) {
		LOG_DEBUG( "Tick context: engine thread holder %p has no method table, script heap %u, live thread %u", installed, heap, liveThread->id );
		return;
	}

	int callSlot = -1;
	for ( int i = 0; i < 32 && callSlot < 0 && m_callScriptFunctionEntry != nullptr; i++ ) {
		if ( methods[i] == m_callScriptFunctionEntry ) {
			callSlot = i;
		}
	}

	LOG_DEBUG( "Tick context: engine thread holder %p, methods +0x%llX, script function call in slot %d, slot 4 +0x%llX, script heap %u, active thread %u, live thread %u, OS thread %u",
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
	LOG_DEBUG( "Script call: %s %08X at 0x%X, %u arguments, %u results, script thread %u, VM thread %p with methods +0x%llX, script heap %u, OS thread %u",
		native ? "native" : "program", program, function->offset, argCount, resultCount, thread ? thread->id : 0, vmThread, methods - GetGameImage().base, heap, GetCurrentThreadId() );
}

int64_t ScriptEngine_VI::OnCallScriptFunction( void * vmThread, const ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount ) {

	static thread_local int depth = 0;

	ScriptEngine_VI & engine = Instance();
	engine.ObserveScriptCall( vmThread, function, argCount, resultCount );

	++depth;
	const int64_t result = engine.m_callScriptFunction( vmThread, function, argCount, args, results, resultCount );

	// The VM thread is idle once the engine's outermost call on it returns.
	if ( --depth == 0 && engine.m_creationTest.stage.load() != CreationTest::Idle ) {
		engine.RunCreationTest( vmThread );
	}
	return result;
}

// Arguments first, results after them, as a native handler writes them.
bool ScriptEngine_VI::CallEngineNative( uint64_t hash, uint64_t * slots, uint32_t argCount ) {

	const auto handler = reinterpret_cast<NativeHandlerFunction>( m_natives.FindHandler( hash ) );
	if ( handler == nullptr ) {
		return false;
	}

	NativeFrame frame = { slots, slots + argCount, argCount, 0 };
	handler( &frame );
	return true;
}

void ScriptEngine_VI::RequestCreation( bool vehicle ) {

	CreationTest & test = m_creationTest;
	uint64_t ped[2] = {};
	uint64_t coords[5] = {};
	uint64_t heading[3] = {};

	if ( !CallEngineNative( 0x6471F11FF69D8A77, ped, 0 ) ) {	// PLAYER_PED_ID
		LOG_PRINT( "Creation test: no PLAYER_PED_ID in this build" );
		return;
	}
	coords[0] = heading[0] = ped[0];
	coords[1] = heading[1] = ped[1];
	if ( !CallEngineNative( 0x6C660BB25792A0F9, coords, 3 ) || !CallEngineNative( 0x91D0AAF83DCF226A, heading, 2 ) ) {	// GET_ENTITY_COORDS, GET_ENTITY_HEADING
		LOG_PRINT( "Creation test: no GET_ENTITY_COORDS or GET_ENTITY_HEADING in this build" );
		return;
	}

	// A vehicle is a copy of the one the player uses or last used, else of a model every map area has.
	uint64_t source[2] = { ped[0], ped[1] };
	const char * sourceName = "the player ped";
	if ( vehicle ) {
		uint64_t used[5] = { ped[0], ped[1], 0 };
		uint64_t last[2] = {};
		if ( CallEngineNative( 0xE5D157829F6B52FE, used, 3 ) && ( used[3] | used[4] ) != 0 ) {	// GET_VEHICLE_PED_IS_USING
			source[0] = used[3];
			source[1] = used[4];
			sourceName = "the player's vehicle";
		} else if ( CallEngineNative( 0xF4F4E615D069188D, last, 0 ) && ( last[0] | last[1] ) != 0 ) {	// GET_PLAYERS_LAST_VEHICLE
			source[0] = last[0];
			source[1] = last[1];
			sourceName = "the player's last vehicle";
		} else {
			source[0] = source[1] = 0;
			sourceName = "the bison1800 model";
		}
	}

	uint64_t model[3] = { source[0], source[1], 0 };
	if ( ( source[0] | source[1] ) != 0 ) {
		CallEngineNative( 0x6DEF2C9A2589560C, model, 2 );	// GET_ENTITY_MODEL
	} else {
		model[2] = BisonModel;
	}
	if ( model[2] == 0 ) {
		LOG_PRINT( "Creation test: %s %llX:%llX gave no model", sourceName, source[0], source[1] );
		return;
	}

	float x;
	uint32_t xBits = static_cast<uint32_t>( coords[3] );
	memcpy( &x, &xBits, sizeof( x ) );
	x += vehicle ? 5.0f : 2.0f;
	memcpy( &xBits, &x, sizeof( x ) );
	const uint64_t positionXY = ( coords[3] & 0xFFFFFFFF00000000 ) | xBits;
	const uint64_t positionZ = coords[4] & 0xFFFFFFFF;
	const uint64_t headingBits = heading[2] & 0xFFFFFFFF;

	memset( test.args, 0, sizeof( test.args ) );
	test.args[0] = model[2];
	if ( vehicle ) {
		// The first twelve slots are the vehicle native's struct: -1 at +0x1C, position at +0x20, heading at +0x30,
		// flags at +0x3A and +0x45, and -1.0f at +0x54.
		const float none = -1.0f;
		uint32_t noneBits;
		memcpy( &noneBits, &none, sizeof( none ) );
		test.args[3] = 0xFFFFFFFFull << 32;
		test.args[4] = positionXY;
		test.args[5] = positionZ;
		test.args[6] = headingBits;
		test.args[7] = 1ull << 16;
		test.args[8] = 1ull << 40;
		test.args[10] = static_cast<uint64_t>( noneBits ) << 32;
	} else {
		test.args[1] = positionXY;
		test.args[2] = positionZ;
		test.args[3] = headingBits;
		test.args[6] = 1;
		test.args[10] = 1;
	}

	test.vehicle = vehicle;
	test.deadline = GetTickCount64() + CreationTimeoutMs;
	test.waitLogged = false;

	LOG_PRINT( "Creation test: asked for a %s of model %llX, from %s (position words %llX %llX)",
		vehicle ? "vehicle" : "ped", model[2], sourceName, positionXY, positionZ );
	test.stage.store( CreationTest::Requested );
}

void ScriptEngine_VI::RunCreationTest( void * vmThread ) {

	if ( m_creationTest.busy.test_and_set() ) {
		return;
	}

	// Engine code finds the calling script through this slot; the VM thread is the object the engine puts there.
	void *& holderSlot = ThreadLocalStorage::Get<void *>( m_activeThreadTlsOffset );
	void * const savedHolder = holderSlot;
	holderSlot = vmThread;

	const int stage = m_creationTest.stage.load();
	if ( stage == CreationTest::Requested ) {
		StartCreation( vmThread );
	} else if ( stage == CreationTest::Waiting ) {
		PollCreation();
	}

	holderSlot = savedHolder;
	m_creationTest.busy.clear();
}

// Puts a copy of the game's ped wrapper that names the vehicle native and its task type where an offset from the
// program's code reaches it: a page of its own, or the unused zero end of the memory the program lies in.
bool ScriptEngine_VI::PlaceVehicleWrapper( void * program, uint32_t * offset ) {

	const uintptr_t base = GetGameImage().base;
	const uintptr_t pedNative = reinterpret_cast<uintptr_t>( m_natives.FindHandler( 0x84FAC91ED5FE7B56 ) );		// VI_CREATE_PED_ASYNC
	const uintptr_t vehicleNative = reinterpret_cast<uintptr_t>( m_natives.FindHandler( 0xE964952958DEF7B3 ) );	// VI_CREATE_VEHICLE_ASYNC
	if ( pedNative - base != CreatePedNative || vehicleNative < base || vehicleNative - base > UINT32_MAX ) {
		LOG_PRINT( "Creation test: the ped and vehicle natives are not where this build has them (+0x%llX, +0x%llX)", pedNative - base, vehicleNative - base );
		return false;
	}

	unsigned char wrapper[sizeof( CreatePedCode )];
	uintptr_t code = 0;
	if ( !ReadVehicleWrapperSource( program, wrapper, &code ) ) {
		LOG_PRINT( "Creation test: the wrapper program's code or vehicle task type is not the expected one" );
		return false;
	}
	ChangeOperand( wrapper + TaskTypeOperand, PedTaskType, VehicleTaskType );
	ChangeOperand( wrapper + NativeOperand, CreatePedNative, static_cast<uint32_t>( vehicleNative - base ) );

	if ( m_vehicleWrapper.program == program && m_vehicleWrapper.code == code ) {
		*offset = m_vehicleWrapper.offset;
		return true;
	}

	SYSTEM_INFO system = {};
	GetSystemInfo( &system );
	const uintptr_t granularity = system.dwAllocationGranularity;
	const uintptr_t reach = code + UINT32_MAX;
	uintptr_t candidate = ( code + NativeProgramCodeSize + granularity - 1 ) & ~( granularity - 1 );
	while ( candidate < reach && reach - candidate >= system.dwPageSize ) {
		MEMORY_BASIC_INFORMATION region = {};
		if ( VirtualQuery( reinterpret_cast<void *>( candidate ), &region, sizeof( region ) ) == 0 ) {
			break;
		}
		if ( region.State == MEM_FREE ) {
			void * page = VirtualAlloc( reinterpret_cast<void *>( candidate ), system.dwPageSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE );
			const uintptr_t address = reinterpret_cast<uintptr_t>( page );
			if ( page != nullptr && address > code && address - code <= UINT32_MAX ) {
				DWORD protection = 0;
				memcpy( page, wrapper, sizeof( wrapper ) );
				VirtualProtect( page, system.dwPageSize, PAGE_READONLY, &protection );
				m_vehicleWrapper = { program, code, static_cast<uint32_t>( address - code ) };
				*offset = m_vehicleWrapper.offset;
				LOG_PRINT( "Creation test: vehicle wrapper on its own page %p, offset 0x%X", page, *offset );
				return true;
			}
			if ( page != nullptr ) {
				VirtualFree( page, 0, MEM_RELEASE );
			}
		}
		const uintptr_t next = reinterpret_cast<uintptr_t>( region.BaseAddress ) + region.RegionSize;
		if ( next <= candidate || next > reach ) {
			break;
		}
		candidate = ( next + granularity - 1 ) & ~( granularity - 1 );
	}

	uintptr_t place = 0;
	if ( !PlaceInProgramTail( program, code, wrapper, &place ) ) {
		LOG_PRINT( "Creation test: no free page within reach of the program's code and no unused end of its memory" );
		return false;
	}
	*offset = static_cast<uint32_t>( place - code );
	LOG_PRINT( "Creation test: vehicle wrapper in the unused end of the program's memory at %p, offset 0x%X", reinterpret_cast<void *>( place ), *offset );
	return true;
}

bool ScriptEngine_VI::CallCreationFunction( void * vmThread, const ScriptFunctionRef & function ) {

	CreationTest & test = m_creationTest;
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
		m_callScriptFunction( vmThread, &function, CreationTest::ArgCount, test.args, &test.task, 1 );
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
	return completed;
}

void ScriptEngine_VI::StartCreation( void * vmThread ) {

	CreationTest & test = m_creationTest;
	void * const program = m_nativeProgram.load();

	// The engine makes no entity for a script that may not own one, so the call waits for a VM thread running one that may.
	uint32_t owner = 0;
	if ( program == nullptr || !ReadOwningScript( m_getOwningScript, &owner ) || owner == 0 ) {
		if ( !test.waitLogged ) {
			test.waitLogged = true;
			LOG_PRINT( "Creation test: waiting, wrapper program %p, owning script %u", program, owner );
		}
		if ( GetTickCount64() > test.deadline ) {
			LOG_PRINT( "Creation test: no script thread that may own an entity came by; given up" );
			test.stage.store( CreationTest::Idle );
		}
		return;
	}

	uint32_t offset = CreatePedFunction;
	if ( test.vehicle ? !PlaceVehicleWrapper( program, &offset ) : !IsCreatePedFunction( program ) ) {
		LOG_PRINT( "Creation test: the wrapper program is not the expected one; nothing called" );
		test.stage.store( CreationTest::Idle );
		return;
	}

	const ScriptFunctionRef function = { offset, 0, program };
	const scrThread * scriptThread = static_cast<ActiveThreadHolder *>( vmThread )->activeThread;
	memset( test.pin, 0, sizeof( test.pin ) );
	test.task = 0;

	const bool completed = CallCreationFunction( vmThread, function );

	int status = -1;
	uint64_t reference[2] = {};
	const bool pinned = ( test.pin[0] & 0xF ) == 2;
	const bool readable = completed && test.task > 0x10000 && ReadTask( test.task, &status, reference );
	LOG_PRINT( "Creation test: call at 0x%X %s on script thread %u (owning script %u, OS thread %u), task %llX, status %d, pin %08X %08X %08X",
		offset, completed ? "returned" : "FAULTED", scriptThread ? scriptThread->id : 0, owner, GetCurrentThreadId(), test.task, status, test.pin[0], test.pin[1], test.pin[2] );

	if ( !readable || !pinned ) {
		LOG_PRINT( "Creation test: no pinned task to wait for; ended" );
		EndCreation();
		return;
	}

	test.deadline = GetTickCount64() + CreationTimeoutMs;
	test.stage.store( CreationTest::Waiting );
}

void ScriptEngine_VI::PollCreation() {

	CreationTest & test = m_creationTest;

	int status = -1;
	uint64_t reference[2] = {};
	if ( !ReadTask( test.task, &status, reference ) ) {
		LOG_PRINT( "Creation test: task %llX became unreadable; ended", test.task );
		EndCreation();
		return;
	}

	if ( status == TaskFinished ) {
		LOG_PRINT( "Creation test: task finished, %s reference %llX:%llX", test.vehicle ? "vehicle" : "ped", reference[0], reference[1] );
		EndCreation();
	} else if ( GetTickCount64() > test.deadline ) {
		LOG_PRINT( "Creation test: task still at status %d after %llu ms; given up", status, CreationTimeoutMs );
		EndCreation();
	}
}

void ScriptEngine_VI::EndCreation() {

	if ( m_creationTest.pin[0] != 0 && !Unpin( m_unpinScriptObject, m_creationTest.pin ) ) {
		LOG_PRINT( "Creation test: releasing the pin faulted" );
	}
	memset( m_creationTest.pin, 0, sizeof( m_creationTest.pin ) );
	m_creationTest.task = 0;
	m_creationTest.stage.store( CreationTest::Idle );
}

// Natives read their command context through the TLS holder's active thread, so a live engine script thread is made
// active for the plugin tick, through a holder on this frame when none is installed.
void ScriptEngine_VI::OnUpdateAll( void * threads ) {

	ScriptEngine_VI & engine = Instance();
	engine.m_updateAll( threads );

	ActiveThreadHolder *& holderSlot = ThreadLocalStorage::Get<ActiveThreadHolder *>( engine.m_activeThreadTlsOffset );
	scrThread * liveThread = engine.FindLiveThread();
	if ( liveThread == nullptr ) {
		g_scriptManager.Tick();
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
	g_scriptManager.Tick();

	CreationTest & test = engine.m_creationTest;
	if ( test.enabled ) {
		const bool pedKeyDown = ( GetAsyncKeyState( VK_F9 ) & 0x8000 ) != 0;
		const bool vehicleKeyDown = ( GetAsyncKeyState( VK_F10 ) & 0x8000 ) != 0;
		const bool idle = test.stage.load() == CreationTest::Idle;
		if ( idle && pedKeyDown && !test.pedKeyDown ) {
			engine.RequestCreation( false );
		} else if ( idle && vehicleKeyDown && !test.vehicleKeyDown ) {
			engine.RequestCreation( true );
		}
		test.pedKeyDown = pedKeyDown;
		test.vehicleKeyDown = vehicleKeyDown;
	}

	holder->activeThread = savedThread;
	holderSlot = savedHolder;
}

bool ScriptEngine_VI::Attach() {

	if ( !ResolveThreadAccess() ) {
		return false;
	}

	m_natives.Bind( CollectNativeHandlers() );
	const size_t natives = m_natives.GetHandlerCount();
	LOG_PRINT( "%zu native handlers, active thread TLS +0x%X%s", natives, m_activeThreadTlsOffset, ThreadLocalStorage::HasAccessor() ? " (TLS accessor)" : "" );
	if ( natives == 0 ) {
		return false;
	}

	// The script function call is hooked only for the creation test: nothing else uses it.
	char setting[8];
	if ( GetEnvironmentVariableA( "OPENVHOOK_VI_PED_TEST", setting, sizeof( setting ) ) != 0 ) {
		m_callScriptFunction = reinterpret_cast<CallScriptFunction>( m_callScriptFunctionEntry );
		m_creationTest.enabled = m_callScriptFunction != nullptr && m_enterScriptHeap != nullptr && m_leaveScriptHeap != nullptr
			&& m_pinScriptObject != nullptr && m_unpinScriptObject != nullptr && m_getOwningScript != nullptr
			&& CreateHook( m_callScriptFunction, &OnCallScriptFunction );
		LOG_PRINT( m_creationTest.enabled ? "Creation test is on: F9 creates a ped and F10 a vehicle beside the player"
			: "Creation test is off: script function call %p, heap enter %p, leave %p, pin %p, unpin %p, owning script %p",
			m_callScriptFunctionEntry, m_enterScriptHeap, m_leaveScriptHeap, m_pinScriptObject, m_unpinScriptObject, m_getOwningScript );
	}
	return CreateHook( m_updateAll, &OnUpdateAll ) && ApplyHooks();
}

Overlay & ScriptEngine_VI::GetOverlay() {

	return g_dx12Hook;
}
