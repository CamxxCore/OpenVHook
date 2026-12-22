#include "ScriptEngine.h"
#include "ScriptExtension.h"
#include "ScriptManager.h"
#include "..\Utility\Game.h"
#include "..\Utility\Hooking.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"
#include "..\DirectXHook\DX12Hook.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <unordered_map>

using namespace Utility;
using namespace rage::six;

// RAGE as Grand Theft Auto VI ships it: plugin scripts tick from a hook on the engine's per-frame thread sweep, and every
// native handler is found in the code by the hash it carries, so the SDK's hash is the engine's own. The title has no
// 32-bit entity handles; the SDK's entity calls go to the script extension, and return nothing without one.
class ScriptEngine_VI final : public ScriptEngine, private TitleRuntimeVI {
public:

	static ScriptEngine_VI &	Instance();

	bool						IsPlaying() const override { return true; }
	int							GetGameVersion() const override { return -1; }
	uint64_t *					GetGlobal( int ) override { return nullptr; }
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override;
	Overlay &					GetOverlay() override;

protected:

	void						PrepareScriptPool() override;
	bool						Initialize() override;
	bool						Attach() override;
	uint8_t *					FindEntity( int handle ) override;
	int							FindHandle( uint8_t * address ) override;
	bool						GetEntityReference( int handle, uint64_t * reference ) override;
	int							GetEntityHandle( const uint64_t * reference ) override;
	uint32_t					NativeLockDepth() const override;
	void						ReleaseNativeLock( uint32_t depth ) override;
	bool						ShowNotification( const char * text, float seconds ) override;

private:

	friend struct ScriptHostTests;
	ScriptEngine_VI() = default;

	NativeInvoker::HandlerMap	CollectNativeHandlers();

	// TitleRuntimeVI
	NativeInvoker &				Natives() override { return m_natives; }
	ScriptFunctions &			Functions() override { return m_functions; }
	uint8_t *					ResolveEntity( const EntityReference & reference ) override;
	EntityReference				ReferenceFor( uint8_t * entity ) override;
	uint32_t					SpareReferences( EntityKind kind ) const override;
	EntityPosition				PositionOf( const uint8_t * entity ) const override;
	void						VisitEntities( EntityKind kind, bool ( *visit )( uint8_t * entity, void * context ), void * context ) override;
	ScriptHostTask *			CurrentTask( ActiveThreadHolder *& vm ) override;

	// The engine owns the slot. The plugin owns the fiber and can unregister independently of slot retirement.
	struct Host {
		std::weak_ptr<Script>	script;
		scrThread *				thread;
		ScriptHostTask			task;
	};

	static void					OnConstructPool( uint32_t count );
	static uint32_t				OnPoolSize( void * sizes, uint32_t buckets, uint32_t pool, uint32_t fallback );
	static uint64_t				OnGenerateGuid( uint8_t * guid, uint16_t kind );
	static void					OnSweep( uint32_t mode );
	static void					OnTick( scrThread * thread, uint32_t mode );
	void						SyncHosts( const ScriptMap & scripts );
	Host *						FindHost( scrThread * thread );

	ScriptPool *				m_pool = nullptr;
	void						( *m_constructPool )( uint32_t ) = nullptr;
	void						( *m_sweep )( uint32_t ) = nullptr;
	void						( *m_tick )( scrThread *, uint32_t ) = nullptr;
	void						( *m_runTasks )( scrThread *, ActiveThreadHolder *, bool, bool ) = nullptr;
	uint32_t					( *m_start )( uint32_t, ScriptStart * ) = nullptr;
	void *						( *m_findProgram )( uint32_t ) = nullptr;
	std::unordered_map<uint32_t, Host> m_hosts;
	size_t						m_dispatched = 0;
	uint32_t					m_budget = 64;
	bool						m_pending = false;
	bool						m_waiting = false;

	const uint8_t *								m_holderLoad = nullptr;
	uint32_t									m_activeThreadTlsOffset = 0;
	ScriptFunctions								m_functions;
	ScriptExtension *							m_extension = nullptr;
	SlotPools									m_pools;

	// An engine reference maps to its object; an object is given a reference the first time a script asks for one.
	uint8_t *					( *m_resolveReference )( const EntityReference * ) = nullptr;
	void *						( *m_referenceFor )( uint8_t *, EntityReference * ) = nullptr;
	// The component of an entity that holds its reference: the list of components, the component's class hash.
	void *						( *m_findComponent )( void *, uint32_t ) = nullptr;
	void *						( *m_componentsOf )( uint8_t * ) = nullptr;
	const uint32_t *			m_referenceClass = nullptr;
	fwSlotPool **				m_referencePool = nullptr;

	// The title's configured pool sizes by pool name hash; the reference pool is grown by one slot per ped, vehicle and
	// object. m_titleReferences is the reference pool's configured size, 0 until the title asks for it.
	uint32_t					( *m_poolSize )( void *, uint32_t, uint32_t, uint32_t ) = nullptr;
	uint32_t					m_titleReferences = 0;

	// A reference's GUID is the session, the second, a 10-bit counter and a kind, so the title makes at most 1024 distinct
	// ones a second and a later one resolves to the earlier entity. The generator is wrapped to keep second and counter
	// increasing; m_lastGuid holds the last pair as second << 10 | counter.
	uint64_t					( *m_generateGuid )( uint8_t *, uint16_t ) = nullptr;
	std::atomic<uint64_t>		m_lastGuid = 0;

	// The HUD feed's plain-text ticker entry: manager, seconds on screen, NUL-terminated UTF-8 text.
	void **						m_hudManager = nullptr;
	void						( *m_postTickerText )( void *, float, const char * ) = nullptr;
	uint32_t					( *m_tickerMilliseconds )( const char * ) = nullptr;

	bool						IsEntity( uint8_t * object ) const;

	// The recursive lock most native handlers take: owner thread id in the high half of +0x0, depth at +0x10. The owner
	// is the thread id the title caches in its TLS block, not the OS one.
	uint8_t *					m_nativeLock = nullptr;
	uint32_t					m_lockOwnerTlsOffset = 0;
	void						( *m_releaseNativeLock )( uint8_t * ) = nullptr;
};

namespace {

	// Resident program shared by the managed script instances.
	const uint32_t NativeProgram = 0x48391B87;
	// Explicit entry in the resident native program. GET_GAME_TIMER takes no arguments and the VM discards its result.
	const uint32_t HostFunction = 0x20962;
	const uint64_t HostEntry = ( uint64_t( NativeProgram ) << 32 ) | HostFunction;
	const uint8_t HostCode[] = { 0x1F, 0xCD, 0xD5, 0x2C, 0x2F, 0x99, 0xC1, 0xB5, 0x8D, 0xE6 };
	const uint32_t NativeProgramCodeSize = 0x30528;
}

ScriptEngine & ScriptEngine::GetVersionVI() {

	return ScriptEngine_VI::Instance();
}

ScriptEngine_VI & ScriptEngine_VI::Instance() {

	static ScriptEngine_VI engine;
	return engine;
}

// NumScriptThreads is consumed before the renderer is necessarily ready. Only the constructor can
// expand the array and construct every slot without replacing objects already in use by the game.
void ScriptEngine_VI::PrepareScriptPool() {

	m_poolSize = FindPattern<uint32_t( void *, uint32_t, uint32_t, uint32_t )>( "poolSize", "85 D2 74 2A 41 89 D2 44 89 C0 31 D2 41 F7 F2 48 8B 04 D1 48 85 C0 74 16 44 39 00 74 06 48 8B 40 08 EB F0" );
	if ( !m_poolSize || !CreateHook( m_poolSize, &OnPoolSize ) || !ApplyHooks() ) {
		LOG_WARNING( "VI script reference pool keeps its configured size" );
	}

	m_generateGuid = FindPattern<uint64_t( uint8_t *, uint16_t )>( "generateReferenceGuid", "56 57 55 53 48 83 EC 28 48 8D 5C 24 20 89 D6 48 89 CF BA 02 00 00 00 48 89 D9 E8" );
	if ( !m_generateGuid || !CreateHook( m_generateGuid, &OnGenerateGuid ) || !ApplyHooks() ) {
		LOG_WARNING( "VI script references repeat after 1024 in a second" );
	}

	const size_t callbacks = g_scriptManager.RegistrationCount();
	if ( !callbacks ) return;
	if ( callbacks > m_budget && callbacks <= UINT16_MAX ) m_budget = static_cast<uint32_t>( callbacks );

	m_constructPool = FindPatternDispl<void( uint32_t )>( "constructScriptPool", "41 B8 FB 97 EF 6B 41 B9 01 00 00 00 48 8B 48 08 8B 50 10 E8 ? ? ? ? 89 C1 E8", 27 );
	if ( !m_constructPool || !CreateHook( m_constructPool, &OnConstructPool ) || !ApplyHooks() ) {
		LOG_WARNING( "VI script pool extension unavailable" );
	}
}

void ScriptEngine_VI::OnConstructPool( uint32_t count ) {

	auto & engine = Instance();
	const uint32_t requested = count && count <= UINT16_MAX - engine.m_budget ? count + engine.m_budget : count;
	engine.m_constructPool( requested );
	LOG_PRINT( "VI script pool constructed with %u slots (configured %u)", requested, count );
}

uint64_t ScriptEngine_VI::OnGenerateGuid( uint8_t * guid, uint16_t kind ) {

	const uint32_t CounterBits = 10;
	const size_t SecondOffset = 8;
	const size_t CounterOffset = 12;

	auto & engine = Instance();
	const uint64_t session = engine.m_generateGuid( guid, kind );

	uint32_t second;
	memcpy( &second, guid + SecondOffset, sizeof( second ) );
	const uint64_t earliest = uint64_t( second ) << CounterBits;

	uint64_t last = engine.m_lastGuid.load();
	uint64_t next;
	do {
		next = (std::max)( last + 1, earliest );
	} while ( !engine.m_lastGuid.compare_exchange_weak( last, next ) );

	second = static_cast<uint32_t>( next >> CounterBits );
	const uint16_t counter = static_cast<uint16_t>( next & ( ( 1u << CounterBits ) - 1 ) );
	memcpy( guid + SecondOffset, &second, sizeof( second ) );
	memcpy( guid + CounterOffset, &counter, sizeof( counter ) );
	return session;
}

uint32_t ScriptEngine_VI::OnPoolSize( void * sizes, uint32_t buckets, uint32_t pool, uint32_t fallback ) {

	// Pool name hashes: fwScriptGuid, Peds, Vehicles, Object.
	const uint32_t ReferencePool = 0x7311A8D7;
	const uint32_t EntityPools[] = { 0x8DA12117, 0x74B31BE3, 0x39958261 };

	auto & engine = Instance();
	const uint32_t size = engine.m_poolSize( sizes, buckets, pool, fallback );
	if ( pool != ReferencePool ) {
		return size;
	}

	uint64_t grown = size;
	for ( const uint32_t entities : EntityPools ) {
		grown += engine.m_poolSize( sizes, buckets, entities, 0 );
	}

	// The pool's free list holds 24-bit indices.
	const uint32_t requested = static_cast<uint32_t>( (std::min)( grown, uint64_t( 0xFFFFF0 ) ) );
	engine.m_titleReferences = size;
	LOG_PRINT( "VI script reference pool sized %u slots (configured %u)", requested, size );
	return requested;
}

bool ScriptEngine_VI::Initialize() {

	const bool handleEpochFound	= FindPatternDispl<uint32_t>( "handleEpoch", "8B 0D ? ? ? ? C1 E1 16 8D AC 08", 2 ) != nullptr;
	m_holderLoad				= FindPattern<uint8_t>( "activeThreadHolder", "48 8B 00 48 8B 90 ? ? ? ? 31 C0 48 85 D2 75 03 89 01 C3" );
	m_pool						= FindPatternDispl<ScriptPool>( "scriptPool", "48 8B 05 ? ? ? ? 48 8B 04 D8 8A 88 44 03 00 00 80 F9 04", 3 );
	m_sweep						= FindPattern<void( uint32_t )>( "sweepScripts", "41 57 41 56 56 57 53 48 81 EC A0 00 00 00 89 CB E8 ? ? ? ? E8 ? ? ? ? 80 3D" );
	m_tick						= FindPattern<void( scrThread *, uint32_t )>( "scrThread::Tick", "41 57 41 56 41 55 41 54 56 57 53 48 81 EC 50 04 00 00 ? ? ? ? ? ? ? ? ? 89 D3 48 89 CE 48 8B 00 48 8B B8" );
	m_runTasks					= FindPatternDispl<void( scrThread *, ActiveThreadHolder *, bool, bool )>( "runScriptTasks", "48 89 F1 48 89 FA 45 31 C0 41 89 D9 E8 ? ? ? ? 8A 86 44 03 00 00", 13 );
	m_start						= FindPattern<uint32_t( uint32_t, ScriptStart * )>( "startScript", "56 57 53 48 83 EC 30 E8 ? ? ? ? 31 DB 85 C0 74 7F 48 8D 7C 24 2C 89 C2" );
	m_findProgram				= FindPattern<void *( uint32_t )>( "findScriptProgram", "89 CA 48 8B 0D ? ? ? ? 4C 8D 05 ? ? ? ? 48 8B 01 48 8B 40 18 4C 39 C0 75 05 E9" );

	m_resolveReference			= FindPattern<uint8_t *( const EntityReference * )>( "resolveScriptReference", "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 83 39 00" );
	m_referenceFor				= FindPattern<void *( uint8_t *, EntityReference * )>( "scriptReferenceFor", "56 57 48 83 EC 28 48 89 D6 48 89 CF E8 ? ? ? ? 8B 15" );
	if ( m_referenceFor != nullptr ) {
		const uint8_t * code = reinterpret_cast<const uint8_t *>( m_referenceFor );
		m_componentsOf			= FollowOperand<void *( uint8_t * )>( code + 0x0D );
		m_referenceClass		= FollowOperand<const uint32_t>( code + 0x13 );
		m_findComponent			= FollowOperand<void *( void *, uint32_t )>( code + 0x1B );
	}
	m_referencePool				= FindPatternDispl<fwSlotPool *>( "scriptReferencePool", "E8 ? ? ? ? 48 89 C6 49 89 C6 48 85 C0 75 ? 48 8B 0D", 19 );

	m_hudManager				= FindPatternDispl<void *>( "hudManager", "48 8B 05 ? ? ? ? C3 CC CC CC CC CC CC CC CC 48 63 C2 80 BC 01", 3 );
	m_postTickerText			= FindPattern<void( void *, float, const char * )>( "hudPostTickerText", "41 56 56 57 53 48 81 EC A8 00 00 00 C5 F8 29 B4 24 ? ? ? ? 48 8D 5C 24 ? 48 89 CF 4C 89 C6 C5 F8 28 F1 48 89 D9 E8 ? ? ? ? 4C 8D B4 24 ? ? ? ? 48 89 F2 C5 FA 11 73 ? 4C 89 F1 E8 ? ? ? ? 48 89 F9 48 89 DA 41 C7 46 ? ? ? ? ? E8 ? ? ? ? 49 8B 0E E8 ? ? ? ? 48 8D 05 ? ? ? ? 48 8D 0D ? ? ? ? 49 89 46 ? 49 89 4E ? 49 8B 4E ? 48 85 C9 75" );
	m_tickerMilliseconds		= FindPattern<uint32_t( const char * )>( "hudTickerMilliseconds", "56 48 83 EC 20 48 89 CE E8 ? ? ? ? 48 89 F1 84 C0 75 ? E8" );

	// One of the handlers that take the lock, then tail-jump to its release.
	const uint8_t * lockedHandler = FindPattern<uint8_t>( "nativeLockHandler", "56 57 48 83 EC 28 83 79 10 00 48 89 CE 78 ? 48 8D 3D ? ? ? ? 48 89 F9 E8 ? ? ? ? 48 8B 06 48 8B 08 E8 ? ? ? ? 48 89 F9 48 83 C4 28 5F 5E E9" );
	if ( lockedHandler != nullptr ) {
		const uint8_t * acquire = FollowOperand<uint8_t>( lockedHandler + 0x1A );
		if ( acquire[0x21] == 0x8B && acquire[0x22] == 0xB8 ) {
			memcpy( &m_lockOwnerTlsOffset, acquire + 0x23, sizeof( m_lockOwnerTlsOffset ) );
			m_nativeLock = FollowOperand<uint8_t>( lockedHandler + 0x12 );
			m_releaseNativeLock = FollowOperand<void( uint8_t * )>( lockedHandler + 0x33 );
		}
	}

	m_pools.Initialize();

	return handleEpochFound && m_holderLoad && m_pool && m_sweep && m_tick && m_runTasks && m_start && m_findProgram;
}

bool ScriptEngine_VI::Attach() {

	memcpy( &m_activeThreadTlsOffset, m_holderLoad + 6, sizeof( m_activeThreadTlsOffset ) );

	// The nine bytes before the holder load are either a gs:[58h] read or a call to a TLS accessor function.
	if ( m_holderLoad[-9] == 0xE8 ) {
		ThreadLocalStorage::SetAccessor( FollowOperand<char **( )>( m_holderLoad - 8 ) );
	}

	m_functions.Bind();
	m_extension = ScriptExtension::Installed();
	if ( m_extension != nullptr ) {
		m_extension->Attach( *this );
	}

	m_natives.Bind( CollectNativeHandlers(), m_extension );
	const size_t natives = m_natives.GetHandlerCount();
	LOG_PRINT( "%zu native handlers, active thread TLS +0x%X%s", natives, m_activeThreadTlsOffset, ThreadLocalStorage::HasAccessor() ? " (TLS accessor)" : "" );
	if ( natives == 0 ) {
		return false;
	}

	LOG_PRINT( "VI script pool at attach: %u slots, capacity %u", m_pool->count, m_pool->capacity );
	if ( const fwSlotPool * references = m_referencePool != nullptr ? *m_referencePool : nullptr ) {
		LOG_PRINT( "VI script reference pool at attach: %u of %u in use", references->m_liveCount, references->m_capacity );
	}
	return CreateHook( m_tick, &OnTick ) && CreateHook( m_sweep, &OnSweep ) && ApplyHooks();
}

bool ScriptEngine_VI::IsEntity( uint8_t * object ) const {

	const uint32_t EntityClassHash = 0xB1389614;

	__try {
		auto isOfClass = ( *reinterpret_cast<bool( *** )( uint8_t *, uint32_t )>( object ) )[1];
		return isOfClass( object, EntityClassHash );
	} __except ( EXCEPTION_EXECUTE_HANDLER ) {
		return false;
	}
}

void ScriptEngine_VI::VisitEntities( EntityKind kind, bool ( *visit )( uint8_t * entity, void * context ), void * context ) {

	const fwSlotPool * pool = m_pools.Get( kind );
	if ( pool == nullptr ) {
		return;
	}

	for ( uint32_t i = 0; i < pool->m_capacity; i++ ) {

		uint8_t * entity = pool->GetAt( i );
		if ( entity != nullptr && IsEntity( entity ) && !visit( entity, context ) ) {
			return;
		}
	}
}

int ScriptEngine_VI::GetEntities( EntityKind kind, int * handles, int maxHandles ) {

	return m_extension != nullptr && handles != nullptr ? m_extension->GetEntities( kind, handles, maxHandles ) : 0;
}

uint8_t * ScriptEngine_VI::FindEntity( int handle ) {

	return m_extension != nullptr ? m_extension->FindEntity( handle ) : nullptr;
}

int ScriptEngine_VI::FindHandle( uint8_t * address ) {

	return m_extension != nullptr ? m_extension->FindHandle( address ) : 0;
}

bool ScriptEngine_VI::GetEntityReference( int handle, uint64_t * reference ) {

	uint8_t * const entity = FindEntity( handle );
	if ( entity == nullptr ) {
		return false;
	}

	const EntityReference found = ReferenceFor( entity );
	reference[0] = found.lo;
	reference[1] = found.hi;
	return found.lo != 0 || found.hi != 0;
}

int ScriptEngine_VI::GetEntityHandle( const uint64_t * reference ) {

	uint8_t * const entity = ResolveEntity( EntityReference{ reference[0], reference[1] } );
	return entity != nullptr ? FindHandle( entity ) : 0;
}

uint8_t * ScriptEngine_VI::ResolveEntity( const EntityReference & reference ) {

	if ( m_resolveReference == nullptr || ( reference.lo == 0 && reference.hi == 0 ) ) {
		return nullptr;
	}

	// The natives' own lookup: a referenced object counts only when its class derives from the entity class.
	const uint32_t EntityClassHash = 0xB1389614;

	uint8_t * object = m_resolveReference( &reference );
	if ( object == nullptr ) {
		return nullptr;
	}

	auto isOfClass = ( *reinterpret_cast<bool( *** )( uint8_t *, uint32_t )>( object ) )[1];
	return isOfClass( object, EntityClassHash ) ? object : nullptr;
}

EntityReference ScriptEngine_VI::ReferenceFor( uint8_t * entity ) {

	if ( m_referenceFor == nullptr || m_resolveReference == nullptr || entity == nullptr ) {
		return {};
	}

	const EntityKind kind = entity[0x30] == ScriptHandle::TypeObject ? EntityKind::Object : EntityKind::Vehicle;
	if ( SpareReferences( kind ) == 0 && m_findComponent( m_componentsOf( entity ), *m_referenceClass ) == nullptr ) {
		return {};
	}

	// An entity whose reference does not lead back to it does not exist to the natives either.
	EntityReference reference = {};
	m_referenceFor( entity, &reference );
	return m_resolveReference( &reference ) == entity ? reference : EntityReference {};
}

// A grown pool keeps the title's configured size for the title. Otherwise an eighth of it stays for the title, and the
// objects, which alone outnumber it, stop at half of it.
uint32_t ScriptEngine_VI::SpareReferences( EntityKind kind ) const {

	const fwSlotPool * pool = m_referencePool != nullptr ? *m_referencePool : nullptr;
	if ( pool == nullptr ) {
		return 0;
	}

	const bool grown = m_titleReferences != 0 && pool->m_capacity > m_titleReferences;
	const uint32_t limit = grown ? pool->m_capacity - m_titleReferences
		: kind == EntityKind::Object ? pool->m_capacity / 2 : pool->m_capacity - pool->m_capacity / 8;
	const uint32_t live = pool->m_liveCount;
	return live < limit ? limit - live : 0;
}

// The fourth lane of an entity's translation holds the x and y tile numbers the first two are relative to.
EntityPosition ScriptEngine_VI::PositionOf( const uint8_t * entity ) const {

	const float TileSize = 32.0f;

	float local[3];
	int16_t tile[2];
	memcpy( local, entity + 0x70, sizeof( local ) );
	memcpy( tile, entity + 0x7C, sizeof( tile ) );
	return { local[0] + tile[0] * TileSize, local[1] + tile[1] * TileSize, local[2] };
}

// Posts on the HUD's ticker channel as the game's own systems do; a non-positive duration takes the game's
// text-length duration.
bool ScriptEngine_VI::ShowNotification( const char * text, float seconds ) {

	if ( text == nullptr || m_hudManager == nullptr || m_postTickerText == nullptr ) {
		return false;
	}

	void * manager = *m_hudManager;
	if ( manager == nullptr ) {
		return false;
	}

	if ( seconds <= 0.0f ) {
		seconds = m_tickerMilliseconds != nullptr ? static_cast<float>( m_tickerMilliseconds( text ) ) * 0.001f : 5.0f;
	}

	m_postTickerText( manager, seconds, text );
	return true;
}

uint32_t ScriptEngine_VI::NativeLockDepth() const {

	if ( m_nativeLock == nullptr ) {
		return 0;
	}

	const uint32_t self = ThreadLocalStorage::Get<uint32_t>( m_lockOwnerTlsOffset );
	const uint64_t owner = *reinterpret_cast<volatile uint64_t *>( m_nativeLock );
	return self != 0xFFFFFFFF && static_cast<uint32_t>( owner >> 32 ) == self ? *reinterpret_cast<volatile uint32_t *>( m_nativeLock + 0x10 ) : 0;
}

void ScriptEngine_VI::ReleaseNativeLock( uint32_t depth ) {

	uint32_t released = 0;
	while ( m_releaseNativeLock != nullptr && NativeLockDepth() > depth ) {
		m_releaseNativeLock( m_nativeLock );
		released++;
	}

	if ( released != 0 ) {
		LOG_ERROR( "Released the native lock %u time(s) that the faulting handler held", released );
	}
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

ScriptEngine_VI::Host * ScriptEngine_VI::FindHost( scrThread * thread ) {

	if ( !thread || thread->entryKind != 1 || thread->entry != HostEntry ) return nullptr;
	auto found = m_hosts.find( thread->id );
	return found != m_hosts.end() && found->second.thread == thread ? &found->second : nullptr;
}

// The derived game tick has already installed the VM and entered the script's update scope.
// Let the ordinary tick retire the slot as soon as the callback returns or unregisters.
void ScriptEngine_VI::OnTick( scrThread * thread, uint32_t mode ) {

	auto & engine = Instance();
	if ( Host * host = engine.FindHost( thread ) ) {
		if ( thread->state == 2 || thread->state == 3 ) {
			auto vm = ThreadLocalStorage::Get<ActiveThreadHolder *>( engine.m_activeThreadTlsOffset );
			if ( static_cast<uint8_t>( mode ) || !vm || vm->activeThread != thread ) return;
			// The base tick drains managed continuations before retiring its entry.
			// Our entry lives on the plugin fiber, but awaited script functions still need this phase.
			if ( host->task.pin[0] ) engine.m_runTasks( thread, vm, false, false );
			if ( g_scriptManager.TickOne( host->script ) ) {
				++engine.m_dispatched;
				return;
			}
		}
		engine.m_functions.Release( host->task );
		engine.m_pending = true;
	}
	engine.m_tick( thread, mode );
}

void ScriptEngine_VI::OnSweep( uint32_t mode ) {

	auto & engine = Instance();
	engine.m_dispatched = 0;
	engine.m_sweep( mode );
	if ( static_cast<uint8_t>( mode ) ) return;

	// A normal sweep visits each host once. Only reconcile when registrations change,
	// a host disappears, or a pending registration can use a vacant slot.
	if ( !g_scriptManager.TakeChanges() && engine.m_dispatched == engine.m_hosts.size() ) {
		if ( !engine.m_pending || engine.m_hosts.size() >= engine.m_budget ) return;
		const auto & pool = *engine.m_pool;
		if ( !pool.slots || std::none_of( pool.slots, pool.slots + pool.count, []( auto slot ) {
			return !slot->id || ( slot->state >= 4 && slot->state <= 6 );
		} ) ) return;
	}

	// Starting a script may recycle a terminal slot and mark the array for sorting.
	// Wait until the engine has finished enumerating it and restored its VM scope.
	g_scriptManager.VisitScripts( []( const ScriptMap & scripts ) { Instance().SyncHosts( scripts ); } );
}

void ScriptEngine_VI::SyncHosts( const ScriptMap & scripts ) {

	scrThread ** slots = m_pool->slots;
	const size_t count = slots ? m_pool->count : 0;
	for ( auto it = m_hosts.begin(); it != m_hosts.end(); ) {
		Host & host = it->second;
		const auto script = host.script.lock();
		if ( script && !script->Finished() ) {
			if ( count && std::find( slots, slots + count, host.thread ) != slots + count
				&& FindHost( host.thread ) == &host && host.thread->state >= 1 && host.thread->state <= 3 ) {
				++it;
				continue;
			}
			// Never resume a suspended native call against a recycled VM.
			script->Reset();
		}
		m_functions.Release( host.task );
		it = m_hosts.erase( it );
	}

	m_pending = !scripts.empty();
	if ( !m_pending ) m_waiting = false;
	if ( !count || !m_pending ) return;
	void * program = nullptr;
	for ( const auto & [module, callbacks] : scripts ) {
		for ( const auto & script : callbacks ) {
			if ( script->Finished() || std::any_of( m_hosts.begin(), m_hosts.end(), [&]( const auto & pair ) {
				return pair.second.script.lock() == script;
			} ) ) continue;

			if ( !program ) {
				if ( std::none_of( slots, slots + count, []( auto slot ) { return slot->id && slot->state >= 1 && slot->state <= 3; } ) ) return;
				program = m_findProgram( NativeProgram );
				if ( !program ) return;
				const auto fields = static_cast<const uint8_t *>( program );
				const auto code = *reinterpret_cast<const uint8_t * const *>( fields + 0xE8 );
				if ( *reinterpret_cast<const uint32_t *>( fields + 0x10 ) != NativeProgram
					|| *reinterpret_cast<const uint32_t *>( fields + 0xF8 ) != NativeProgramCodeSize
					|| !code || memcmp( code + HostFunction, HostCode, sizeof( HostCode ) ) != 0 ) {
					if ( !m_waiting ) LOG_ERROR( "VI script host entry does not match the loaded native program" );
					m_waiting = true;
					return;
				}
			}

			// Keep the additional slots as the callback budget even if the title has more space.
			if ( m_hosts.size() >= m_budget ) {
				if ( !m_waiting ) LOG_WARNING( "VI plugin script budget reached (%u), callback pending", m_budget );
				m_waiting = true;
				return;
			}
			ScriptStart start = { 1, 0, HostEntry, nullptr, 0 };
			const uint32_t id = m_start( NativeProgram, &start );
			if ( !id ) {
				if ( !m_waiting ) LOG_WARNING( "VI could not start %s (%zu plugin scripts, %zu total slots), callback pending", script->name.c_str(), m_hosts.size(), count );
				m_waiting = true;
				return;
			}
			auto slot = std::find_if( slots, slots + count, [id]( auto thread ) { return thread->id == id; } );
			if ( slot == slots + count || ( *slot )->program != program || ( *slot )->entryKind != 1 || ( *slot )->entry != HostEntry ) {
				m_pending = false;
				LOG_ERROR( "VI start returned unexpected script %u", id );
				return;
			}
			m_hosts.emplace( id, Host{ script, *slot } );
			LOG_PRINT( "VI script %u hosts %s (%zu plugin scripts, %zu total slots)", id, script->name.c_str(), m_hosts.size(), count );
		}
	}
	m_waiting = false;
	m_pending = false;
}

ScriptHostTask * ScriptEngine_VI::CurrentTask( ActiveThreadHolder *& vm ) {

	vm = ThreadLocalStorage::Get<ActiveThreadHolder *>( m_activeThreadTlsOffset );
	Host * host = vm ? FindHost( vm->activeThread ) : nullptr;
	return host ? &host->task : nullptr;
}

Overlay & ScriptEngine_VI::GetOverlay() {

	return g_dx12Hook;
}
