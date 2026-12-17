// Standalone Windows test. Link the production objects except ScriptEngine_VI, ScriptEngine,
// OpenVHook and Exports. The engine calls and TLS accessor below stand in for the title.
#include "../OpenVHook/Scripting/ScriptEngine_VI.cpp"
#include "../OpenVHook/Compat/VCompat.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

ScriptEngine & ScriptEngine::Get() {
	return GetVersionVI();
}

struct ScriptHostTests {
	static inline ScriptPool pool{};
	static inline scrThread threads[80]{};
	static inline scrThread * slots[80]{};
	static inline ActiveThreadHolder holder{};
	static inline ActiveThreadHolder * current = &holder;
	static inline uint8_t program[0x100]{};
	static inline uint8_t code[NativeProgramCodeSize]{};
	static inline uint32_t nextId = 100;
	static inline uint64_t tasks[2][7]{};
	static inline int calls, handles[2], continuations;
	static inline int first, second, stock, releases, lookups, starts;
	static inline int leaves, faults, faultHandle = -1;
	static inline uint8_t nativeLock[0x20]{};

	static constexpr float QuarterTurn = 1.5707964f;
	static inline uint64_t mappedArgs[16]{};
	static inline float mappedResults[4]{};

	// Keeps the slots a mapped native gets and gives it mappedResults.
	static void RecordMapped( rage::six::NativeFrame * frame ) {
		memcpy( mappedArgs, frame->args, frame->argCount * sizeof( uint64_t ) );
		memcpy( frame->results, mappedResults, sizeof( mappedResults ) );
	}

	static void WriteHeading( rage::six::NativeFrame * frame ) {
		**reinterpret_cast<float **>( static_cast<uint64_t *>( frame->args ) + 3 ) = -1.5707964f;
	}

	static bool Near( float value, float expected ) {
		return std::fabs( value - expected ) < 0.001f;
	}

	static float Float( uint64_t slot ) {
		float value;
		memcpy( &value, &slot, sizeof( value ) );
		return value;
	}

	static NativeContext & CallMapped( NativeContext & context, uint64_t hash, rage::six::NativeHandlerFunction handler = RecordMapped ) {
		VScriptCompat::Native native{};
		native.mapping = VScriptCompat::FindMapping( hash );
		assert( native.mapping );
		native.handler = handler;
		static_cast<VScriptCompat *>( ScriptExtension::Installed() )->InvokeMapped( native, context );
		return context;
	}

	// Grand Theft Auto V scripts use degrees and the title's natives radians.
	static void Angles() {

		for ( auto [radians, degrees] : { std::pair{ 0.0f, 0.0f }, { 1.5707964f, 90.0f }, { -1.5707964f, 270.0f }, { 3.1415927f, 180.0f } } ) {
			NativeContext context;
			context.Push( 0.0f );
			context.Push( 1.0f );
			mappedResults[0] = radians;
			assert( Near( CallMapped( context, 0x2FFB6B224F4B2926 ).GetResult<float>(), degrees ) );	// GET_HEADING_FROM_VECTOR_2D
		}

		// A pitch keeps its sign.
		NativeContext pitch;
		mappedResults[0] = -0.5235988f;
		assert( Near( CallMapped( pitch, 0x3A6867B4845BEDA2 ).GetResult<float>(), -30.0f ) );	// GET_GAMEPLAY_CAM_RELATIVE_PITCH

		NativeContext rotation;
		rotation.Push( 2 );
		mappedResults[0] = 0.5235988f;
		mappedResults[1] = -0.5235988f;
		mappedResults[2] = 3.1415927f;
		const float * vector = reinterpret_cast<const float *>( CallMapped( rotation, 0x837765A25378F0BB ).GetResultPointer() );	// GET_GAMEPLAY_CAM_ROT
		assert( Near( vector[0], 30.0f ) && Near( vector[2], -30.0f ) && Near( vector[4], 180.0f ) );

		NativeContext camera;
		camera.Push( 7 );
		for ( float angle : { 90.0f, -90.0f, 180.0f } ) camera.Push( angle );
		camera.Push( 2 );
		CallMapped( camera, 0x85973643155D0B07 );	// SET_CAM_ROT
		assert( mappedArgs[0] == 7 && Near( Float( mappedArgs[1] ), 1.5707964f ) && Near( Float( mappedArgs[1] >> 32 ), -1.5707964f ) );
		assert( Near( Float( mappedArgs[2] ), 3.1415927f ) && mappedArgs[3] == 2 );

		NativeContext spun;
		spun.Push( 7 );
		for ( float angle : { 0.0f, 0.0f, 40320.0f } ) spun.Push( angle );
		spun.Push( 2 );
		CallMapped( spun, 0x85973643155D0B07 );	// SET_CAM_ROT
		assert( Near( Float( mappedArgs[2] ), 703.7168f ) );

		// 40000 asks a task for any heading and is no angle.
		for ( auto [degrees, expected] : { std::pair{ 90.0f, QuarterTurn }, { 40000.0f, 40000.0f } } ) {
			NativeContext task;
			for ( int i = 0; i < 4; ++i ) task.Push( 0 );
			task.Push( 1.0f );
			task.Push( 5000 );
			task.Push( degrees );
			task.Push( 0.5f );
			CallMapped( task, 0xD76B57B44F1E6F8B );	// TASK_GO_STRAIGHT_TO_COORD
			assert( std::any_of( mappedArgs, mappedArgs + 16, [=]( uint64_t slot ) { return slot >> 32 == 0 && Near( Float( slot ), expected ); } ) );
		}

		NativeContext turn;
		turn.Push( 0 );
		turn.Push( 90.0f );
		turn.Push( 6000 );
		CallMapped( turn, 0x93B93A37987F1F3D );	// TASK_ACHIEVE_HEADING
		assert( Near( Float( mappedArgs[2] ), QuarterTurn ) && mappedArgs[3] == 6000 );

		uint64_t position[3]{};
		float heading = 0.0f;
		NativeContext node;
		for ( int i = 0; i < 3; ++i ) node.Push( 1.0f );
		node.Push( &position );
		node.Push( &heading );
		for ( int i = 0; i < 3; ++i ) node.Push( 0 );
		CallMapped( node, 0xFF071FB798B803B0, WriteHeading );	// GET_CLOSEST_VEHICLE_NODE_WITH_HEADING
		assert( Near( heading, 270.0f ) );
	}

	static void Cutoff() {

		FaultCutoff cutoff;
		assert( cutoff.Allows( 0 ) && !cutoff.Faulted( 0 ) && !cutoff.Faulted( 0 ) && cutoff.Allows( 0 ) );
		cutoff.Returned();
		assert( !cutoff.Faulted( 0 ) && !cutoff.Faulted( 0 ) && cutoff.Faulted( 100 ) );
		assert( !cutoff.Allows( 100 ) && !cutoff.Allows( 10099 ) && cutoff.Allows( 10100 ) );

		// The call after a pause starts the next one when it faults and clears the count when it returns.
		assert( cutoff.Faulted( 10100 ) && !cutoff.Allows( 20099 ) && cutoff.Allows( 20100 ) );
		cutoff.Returned();
		assert( cutoff.Allows( 0 ) && !cutoff.Faulted( 20100 ) );
	}

	static char ** Tls() {
		static auto block = reinterpret_cast<char *>( &current );
		return &block;
	}

	static void Construct( uint32_t count ) {
		assert( count == 80 );
		for ( unsigned i = 0; i < count; ++i ) slots[i] = &threads[i];
		pool.slots = slots;
		pool.count = pool.capacity = static_cast<uint16_t>( count );
		threads[0].state = 2;
		threads[0].id = 1;
	}

	static uint32_t Start( uint32_t hash, ScriptStart * start ) {
		assert( hash == NativeProgram && start->kind == 1 && start->entry == HostEntry );
		assert( !start->args && !start->argCount );
		++starts;
		for ( unsigned i = 0; i < pool.count; ++i ) {
			auto & thread = *slots[i];
			if ( thread.id && thread.state < 4 ) continue;
			thread.program = program;
			thread.entryKind = start->kind;
			thread.entry = start->entry;
			thread.state = 1;
			return thread.id = ++nextId;
		}
		return 0;
	}

	static void Sweep( uint32_t mode = 0 ) {
		ScriptEngine_VI::OnSweep( mode );
		assert( !holder.activeThread );
	}

	static void First() {
		++first;
		ScriptManager::Wait( 0 );
		++first;
	}

	static void Second() {
		for ( ;; ) {
			++second;
			ScriptManager::Wait( 0 );
		}
	}

	static void Create() {
		const int index = calls++;
		assert( index < 2 );
		NativeContext context;
		if ( !index ) context.Push( 4 );
		for ( int value : { index + 10, 11, 0, 12 } ) context.Push( value );
		context.Push( 90.0f );
		const auto hash = index ? 0x546974B676313326ULL : 0xD49F9B0955C367DEULL;
		auto & natives = ScriptEngine_VI::Instance().m_natives;
		const NativeInvoker::Native * native = natives.Find( hash );
		assert( native && native->extended );
		natives.Invoke( *native, context );
		handles[index] = context.GetResult<int>();
	}

	// ScriptEngine::CallNative's recovery without its fault log, which waits for a game image.
	static bool InvokeRecovering( const NativeInvoker::Native & native, NativeContext & context ) {
		auto & engine = ScriptEngine_VI::Instance();
		const uint32_t depth = engine.NativeLockDepth();
		__try {
			engine.m_natives.Invoke( native, context );
			return false;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			engine.ReleaseNativeLock( depth );
			return true;
		}
	}

	// The creation native faults while it holds the native lock, as a handler reached from the script function would.
	static void CreateFaulting() {
		NativeContext context;
		for ( int value : { 4, 10, 11, 0, 12, 13 } ) context.Push( value );
		const NativeInvoker::Native * native = ScriptEngine_VI::Instance().m_natives.Find( 0xD49F9B0955C367DEULL );
		assert( native );
		faults += InvokeRecovering( *native, context );
		faultHandle = 0;
	}

	static uint32_t & LockDepth() {
		return *reinterpret_cast<uint32_t *>( nativeLock + 0x10 );
	}

	static void Run() {
		auto & engine = ScriptEngine_VI::Instance();
		auto module = GetModuleHandleA( nullptr );
		ThreadLocalStorage::SetAccessor( Tls );
		*reinterpret_cast<uint32_t *>( program + 0x10 ) = NativeProgram;
		*reinterpret_cast<uint8_t **>( program + 0xE8 ) = code;
		*reinterpret_cast<uint32_t *>( program + 0xF8 ) = NativeProgramCodeSize;
		memcpy( code + HostFunction, HostCode, sizeof( HostCode ) );

		engine.m_constructPool = Construct;
		engine.m_pool = &pool;
		engine.m_start = Start;
		engine.m_runTasks = []( scrThread * thread, ActiveThreadHolder * vm, bool before, bool special ) {
			assert( vm == &holder && vm->activeThread == thread && !before && !special );
			++continuations;
			if ( calls == 2 && tasks[1][2] == ( 3 << 16 ) ) {
				tasks[1][5] = 42;
				tasks[1][2] = 5 << 16;
			}
		};
		engine.m_findProgram = []( uint32_t hash ) -> void * { ++lookups; assert( hash == NativeProgram ); return program; };
		engine.m_functions.m_unpinScriptObject = []( uint32_t * pin ) -> int64_t { assert( pin[0] == 2 ); ++releases; return 0; };
		engine.m_tick = []( scrThread * thread, uint32_t ) {
			if ( thread->id == 1 ) ++stock;
			else thread->state = 4;
		};
		engine.m_sweep = []( uint32_t mode ) {
			for ( unsigned i = 0; i < pool.count; ++i ) {
				scrThread * thread = slots[i];
				if ( !thread->id || thread->state >= 4 ) continue;
				if ( thread->state == 1 ) thread->state = 2;
				holder.activeThread = thread;
				ScriptEngine_VI::OnTick( thread, mode );
				holder.activeThread = nullptr;
			}
		};

		ScriptEngine_VI::OnConstructPool( 16 );
		Sweep();
		assert( stock == 1 && starts == 0 && lookups == 0 );
		g_scriptManager.AddScript( module, First );
		g_scriptManager.AddScript( module, Second );
		code[HostFunction] ^= 1;
		Sweep();
		assert( !starts );
		code[HostFunction] ^= 1;
		Sweep();
		assert( starts == 2 && engine.m_hosts.size() == 2 && threads[1].id != threads[2].id );
		Sweep();
		Sweep();
		assert( first == 1 && second == 1 );
		Sweep( 1 );
		assert( first == 1 && second == 1 );
		Sweep();
		assert( first == 2 && second == 2 && threads[1].state == 4 && engine.m_hosts.size() == 1 );
		auto & host = engine.m_hosts.begin()->second;
		host.task.pin[0] = 2;
		host.thread->id = ++nextId;
		host.thread->entry = 0;
		Sweep();
		assert( second == 2 && releases == 1 && starts == 3 );
		Sweep();
		Sweep();
		assert( second == 3 );
		engine.m_hosts.begin()->second.task.pin[0] = 2;
		g_scriptManager.RemoveScript( module );
		Sweep();
		assert( releases == 2 && engine.m_hosts.empty() && second == 3 );

		// Simulate a late attach with just one free slot. The other registration must wait.
		pool.count = 2;
		g_scriptManager.AddScript( module, First );
		g_scriptManager.AddScript( module, Second );
		Sweep();
		assert( engine.m_hosts.size() == 1 );
		Sweep();
		Sweep();
		Sweep();
		assert( first == 4 && second == 3 && engine.m_hosts.size() == 1 );
		Sweep();
		Sweep();
		assert( second == 4 );
		g_scriptManager.RemoveScript( module );
		Sweep();

		pool.count = 80;
		for ( int i = 0; i < 64; ++i ) g_scriptManager.AddScript( module, Second );
		Sweep();
		assert( engine.m_hosts.size() == 64 );
		Sweep();
		Sweep();
		assert( second == 68 );
		g_scriptManager.RemoveScript( module );
		Sweep();
		assert( engine.m_hosts.empty() && second == 68 );
		// Timings include the simulated engine loop, the real registry and a WAIT(0) fiber switch.
		for ( int callbacks : { 0, 1, 8, 64 } ) {
			for ( int i = 0; i < callbacks; ++i ) g_scriptManager.AddScript( module, Second );
			for ( int i = 0; i < 20; ++i ) Sweep();
			LARGE_INTEGER freq, start, end;
			QueryPerformanceFrequency( &freq );
			const int iterations = 100000 / ( callbacks + 1 );
			double times[9];
			for ( double & us : times ) {
				QueryPerformanceCounter( &start );
				for ( int i = 0; i < iterations; ++i ) Sweep();
				QueryPerformanceCounter( &end );
				us = ( end.QuadPart - start.QuadPart ) * 1e6 / freq.QuadPart / iterations;
			}
			std::sort( std::begin( times ), std::end( times ) );
			printf( "%d callbacks %.3f us/sweep (median of 9 batches)\n", callbacks, times[4] );
			if ( callbacks ) g_scriptManager.RemoveScript( module );
			Sweep();
		}

		// Both requests must start before either completes. Return the second result first.
		const uint8_t pedCode[] = {
			0x37, 0xAB, 0x95, 0x7A, 0x08, 0xB0, 0x17, 0xE0, 0x5E, 0xA4, 0xEB, 0x85, 0xC2, 0x1C, 0xE0, 0xAB, 0x9D, 0xAA,
			0x66, 0x33, 0x47, 0x96, 0x6D, 0xA7, 0xB6, 0x1F, 0xCD, 0x35, 0xA8, 0x8B, 0x22, 0x47, 0xB5, 0x8D, 0xE6 };
		memcpy( code + 0x18247, pedCode, sizeof( pedCode ) );
		const uint8_t vehicleCode[] = { 0x74, 0x2F, 0x7D, 0xF1, 0x3E, 0x5D, 0x85, 0xB0, 0x17, 0x4F, 0xF1, 0xD5, 0xBD, 0xD5, 0x94, 0x1E };
		memcpy( code + 0x2EC4D, vehicleCode, sizeof( vehicleCode ) );
		engine.m_functions.m_bound = true;
		engine.m_extension = ScriptExtension::Installed();
		assert( engine.m_extension );
		engine.m_extension->Attach( engine );
		engine.m_natives.Bind( NativeInvoker::HandlerMap{}, engine.m_extension );
		Angles();
		Cutoff();
		engine.m_functions.m_getOwningScript = []( uint32_t * id ) -> char { *id = holder.activeThread->id; return 1; };
		engine.m_functions.m_enterScriptHeap = []( uint32_t * scope, uint32_t heap ) { assert( heap == 2 ); return scope; };
		engine.m_functions.m_leaveScriptHeap = []( uint32_t * ) -> int64_t { return 0; };
		engine.m_functions.m_callScriptFunction = []( void * vm, const ScriptFunctionRef * func, uint32_t count, const void * data, void * out, uint32_t results ) -> int64_t {
			assert( vm == &holder && func->program == program && results == 1 );
			auto args = static_cast<const uint64_t *>( data );
			if ( calls == 1 ) {
				assert( func->offset == 0x18247 && count == 13 );
				assert( args[0] == 10 && args[1] == 11 && args[2] == 12 && Near( Float( args[3] ), QuarterTurn ) && args[6] && args[10] );
			} else {
				assert( func->offset == 0x2EC4D && count == 9 );
				assert( args[1] == 11 && args[3] == 11 && args[4] == 12 && Near( Float( args[5] ), QuarterTurn ) && args[6] == 0x44 );
			}
			*static_cast<uint64_t *>( out ) = reinterpret_cast<uint64_t>( tasks[calls - 1] );
			return 0;
		};
		engine.m_functions.m_pinScriptObject = []( uint32_t * pin, void * ) -> int64_t { pin[0] = 2; return 0; };
		g_scriptManager.AddScript( module, Create );
		g_scriptManager.AddScript( module, Create );
		assert( g_scriptManager.RegistrationCount() == 2 );
		Sweep();
		Sweep();
		Sweep();
		assert( calls == 2 && releases == 2 );
		const int before = continuations;
		tasks[1][2] = 3 << 16;
		Sleep( 10 );
		Sweep();
		assert( continuations == before + 2 && !handles[0] && handles[1] && releases == 3 );
		g_scriptManager.RemoveScript( module );
		Sweep();
		assert( releases == 4 && engine.m_hosts.empty() );

		// TLS offset 0 reads the low half of the active thread holder pointer, which stands in for the lock owner id.
		const uint64_t self = static_cast<uint32_t>( reinterpret_cast<uintptr_t>( current ) );
		engine.m_nativeLock = nativeLock;
		engine.m_lockOwnerTlsOffset = 0;
		engine.m_releaseNativeLock = []( uint8_t * ) { --LockDepth(); };
		engine.m_functions.m_leaveScriptHeap = []( uint32_t * ) -> int64_t { ++leaves; return 0; };
		engine.m_functions.m_callScriptFunction = []( void *, const ScriptFunctionRef *, uint32_t, const void *, void * out, uint32_t ) -> int64_t {
			*reinterpret_cast<uint64_t *>( nativeLock ) = static_cast<uint64_t>( static_cast<uint32_t>( reinterpret_cast<uintptr_t>( current ) ) ) << 32;
			LockDepth() = 1;
			*static_cast<uint64_t *>( out ) = reinterpret_cast<uint64_t>( tasks[0] );
			return 0;
		};
		engine.m_functions.m_pinScriptObject = []( uint32_t * pin, void * ) -> int64_t {
			pin[0] = 2;
			RaiseException( EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr );
			return 0;
		};
		assert( self != 0xFFFFFFFF );
		const int releasesBefore = releases;
		g_scriptManager.AddScript( module, CreateFaulting );
		Sweep();
		Sweep();
		Sweep();
		assert( faults == 1 && faultHandle == 0 && leaves == 1 && LockDepth() == 0 && releases == releasesBefore + 1 );
		g_scriptManager.RemoveScript( module );
		Sweep();
		assert( engine.m_hosts.empty() );

		// Leaving the script heap faults after the task was pinned.
		engine.m_functions.m_pinScriptObject = []( uint32_t * pin, void * ) -> int64_t { pin[0] = 2; return 0; };
		engine.m_functions.m_leaveScriptHeap = []( uint32_t * ) -> int64_t {
			++leaves;
			RaiseException( EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr );
			return 0;
		};
		g_scriptManager.AddScript( module, CreateFaulting );
		Sweep();
		Sweep();
		Sweep();
		assert( faults == 2 && leaves == 2 && LockDepth() == 0 && releases == releasesBefore + 2 );
		g_scriptManager.RemoveScript( module );
		Sweep();
		assert( engine.m_hosts.empty() );
		puts( "VI host tests passed" );
	}
};

int main() {
	ScriptHostTests::Run();
}
