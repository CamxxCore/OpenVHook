// Standalone Windows test. Link the production objects except ScriptEngine_VI, ScriptEngine,
// OpenVHook and Exports. The engine calls and TLS accessor below stand in for the title.
#include "../OpenVHook/Scripting/ScriptEngine_VI.cpp"
#include <cassert>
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
		for ( int value : { index + 10, 11, 0, 12, 13 } ) context.Push( value );
		const auto hash = index ? 0x546974B676313326ULL : 0xD49F9B0955C367DEULL;
		auto & natives = ScriptEngine_VI::Instance().m_natives;
		const NativeInvoker::Native * native = natives.Find( hash );
		assert( native && native->extended );
		natives.Invoke( *native, context );
		handles[index] = context.GetResult<int>();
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
		engine.m_natives.Bind( NativeInvoker::HandlerMap{} );
		engine.m_extension = ScriptExtension::Installed();
		assert( engine.m_extension );
		engine.m_extension->Attach( engine );
		engine.m_natives.SetExtension( engine.m_extension );
		engine.m_functions.m_getOwningScript = []( uint32_t * id ) -> char { *id = holder.activeThread->id; return 1; };
		engine.m_functions.m_enterScriptHeap = []( uint32_t * scope, uint32_t heap ) { assert( heap == 2 ); return scope; };
		engine.m_functions.m_leaveScriptHeap = []( uint32_t * ) -> int64_t { return 0; };
		engine.m_functions.m_callScriptFunction = []( void * vm, const ScriptFunctionRef * func, uint32_t count, const void * data, void * out, uint32_t results ) -> int64_t {
			assert( vm == &holder && func->program == program && results == 1 );
			auto args = static_cast<const uint64_t *>( data );
			if ( calls == 1 ) {
				assert( func->offset == 0x18247 && count == 13 );
				assert( args[0] == 10 && args[1] == 11 && args[2] == 12 && args[3] == 13 && args[6] && args[10] );
			} else {
				assert( func->offset == 0x2EC4D && count == 9 );
				assert( args[1] == 11 && args[3] == 11 && args[4] == 12 && args[5] == 13 && args[6] == 0x44 );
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
		puts( "VI host tests passed" );
	}
};

int main() {
	ScriptHostTests::Run();
}
