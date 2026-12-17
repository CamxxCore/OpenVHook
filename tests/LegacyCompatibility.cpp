#include "../OpenVHook/Compat/VCompat.h"
#include "../OpenVHook/Scripting/ScriptManager.h"
#include "../OpenVHook/Scripting/NativeInvoker.h"
#include "../OpenVHook/Utility/Game.h"
#include "../SDK/inc/main.h"
#include "../SDK/inc/types.h"

#include <string_view>

namespace GameBuild = Utility::GameBuild;
using Registrations = rage::five::scrCommandHash;
using Bucket = Registrations::EncodedBucket;
using PlainBucket = Registrations::PlainBucket;
static_assert( sizeof( PlainBucket ) == 0x80 && offsetof( PlainBucket, handlers ) == 8 );
static_assert( offsetof( PlainBucket, count ) == 0x40 && offsetof( PlainBucket, hashes ) == 0x48 );
static_assert( offsetof( Bucket, handlers ) == 0x10 && offsetof( Bucket, count ) == 0x48 );
static_assert( sizeof( Vector3 ) == 24 && offsetof( Vector3, z ) == 16 );
static_assert( sizeof( Entity ) == 4 && sizeof( Hash ) == 4 );
static_assert( sizeof( rage::five::scrThread::Serialized ) == 0xA8 );
static_assert( sizeof( rage::five::scrThread::Info ) == 0xE0 );
static_assert( sizeof( Bucket ) == 0xC0 && sizeof( Bucket::HashEntry ) == 16 );
static_assert( offsetof( Bucket, hashes ) + offsetof( Bucket::HashEntry, value ) == 0x54 );
static_assert( VER_UNK == -1 && VER_1_0_617_1_NOSTEAM == 17 && VER_1_0_1868_4_EGS == 58 );
static_assert( VER_1_0_2245_0_NOSTEAM == 68 && VER_1_0_3889_0 == 103 );

#define CHECK(expr) do { if ( !(expr) ) { printf( "FAIL line %d: %s\n", __LINE__, #expr ); exit( 1 ); } } while (0)

static void CheckVersions() {

	const int last[] = { 1, 3, 5, 9, 11, 13, 15, 17, 19, 23, 25, 27, 29, 33, 35, 37, 39,
		41, 45, 49, 53, 58, 62, 68, 70, 79, 82, 103 };
	static_assert( std::size( last ) == NativeRevisionCount && VER_SIZE == 104 );
	for ( int i = 0; i < VER_SIZE; ++i ) {
		CHECK( NativeInvoker::RevisionForBuild( GameBuild::FromId( i ).build ) == std::lower_bound( std::begin( last ), std::end( last ), i ) - last );
	}
	CHECK( strcmp( GameBuild::FromId( VER_1_0_3889_0 ).name, "VER_1_0_3889_0" ) == 0 );
	// Every build identified by its file version is found again from it; the storefront only matters where two share one.
	for ( int i = 0; i < VER_SIZE; ++i ) {
		const auto known = GameBuild::FromId( i );
		if ( known.build > 2245 ) {
			const bool steam = std::string_view( known.name ).ends_with( "_STEAM" );
			CHECK( GameBuild::FromFileVersion( known.build, known.patch, steam ).version == i );
			CHECK( !known.unified || GameBuild::FromFileVersion( known.build, known.patch, !steam ).version == i );
		}
	}
	CHECK( GameBuild::FromFileVersion( 2372, 0, true ).version == VER_1_0_2372_0_STEAM );
	CHECK( GameBuild::FromFileVersion( 2699, 0, true ).version == VER_1_0_2699_0_STEAM );
	CHECK( GameBuild::FromFileVersion( 2699, 0, false ).version == VER_1_0_2699_0_NOSTEAM );
	CHECK( GameBuild::FromFileVersion( 2699, 16, true ).version == VER_1_0_2699_16 );
	CHECK( GameBuild::FromFileVersion( 2372, 2, false ).version == VER_UNK );
	CHECK( NativeInvoker::RevisionForBuild( GameBuild::FromFileVersion( 2372, 2, false ).build ) == 24 );
	CHECK( GameBuild::FromFileVersion( 3889, 0, false ).version == VER_1_0_3889_0 );
	CHECK( GameBuild::FromFileVersion( 3889, 1, false ).version == VER_UNK );
	CHECK( GameBuild::FromFileVersion( 9999, 0, false ).version == VER_UNK );
	const auto module = GetModuleHandleW( nullptr );
	CHECK( FindResourceW( module, MAKEINTRESOURCEW( 1 ), MAKEINTRESOURCEW( 16 ) ) != nullptr );
	const auto detected = GameBuild::Detect( reinterpret_cast<uintptr_t>( module ) );
	CHECK( detected.version == VER_1_0_3889_0 && NativeInvoker::RevisionForBuild( detected.build ) == 27 );
}

static void CheckTranslation() {

	constexpr int latest = NativeRevisionCount - 1;
	CHECK( NativeInvoker::TranslateHash( 0, latest ) == 0 );
	CHECK( NativeInvoker::TranslateHash( 1, latest ) == 0 );
	CHECK( NativeInvoker::TranslateHash( 1, 0 ) == 1 );
	CHECK( NativeInvoker::TranslateHash( 0x9CD27B0045628463, 23 ) == 0x578C4EF320340AF7 );
	CHECK( NativeInvoker::TranslateHash( 0x9CD27B0045628463, latest ) == 0x1DD05E817C89C737 );
	CHECK( NativeInvoker::TranslateHash( 0xFC8202EFC642E6F2, latest ) == 0x8034325BF6D6E41F );
	int absent = 0;
	for ( const auto & row : g_nativeRevisions ) {
		const auto first = std::find_if( std::begin( row ), std::end( row ), []( uint64_t h ) { return h != 0; } );
		CHECK( first != std::end( row ) );
		CHECK( NativeInvoker::TranslateHash( *first, latest ) == row[latest] );
		if ( !row[latest] ) ++absent;
	}
	CHECK( absent > 0 );
	printf( "PASS: %d version IDs, %d native rows (%d absent)\n", VER_SIZE, NativeRowCount, absent );
}

static bool Is( void * found, rage::five::NativeHandlerFunction handler ) {

	return found == reinterpret_cast<void *>( handler );
}

static void CheckRegistration() {

	NativeInvoker invoker;
	Registrations registry{};
	CHECK( !invoker.Bind( registry, 0 ) );
	const auto handler = +[]( rage::five::scrThread::Info * ) {};

	PlainBucket plain{}, next{};
	plain.count = next.count = 1;
	plain.hashes[0] = 1;
	plain.next = &next;
	next.hashes[0] = 0x101;
	next.handlers[0] = handler;
	registry.buckets[1] = &plain;
	CHECK( invoker.Bind( registry, 0 ) );
	CHECK( Is( invoker.FindHandler( 0x101 ), handler ) );
	CHECK( !invoker.FindHandler( 0x201 ) );
	plain.count = 8;
	CHECK( !invoker.FindHandler( 0x101 ) );
	CHECK( !invoker.Bind( registry, 0 ) );
	plain.count = 1;

	Bucket bucket{};
	bucket.nextKey = reinterpret_cast<uintptr_t>( &bucket.next );
	bucket.count = static_cast<uint32_t>( reinterpret_cast<uintptr_t>( &bucket.count ) ) ^ 7;
	registry.buckets[0] = &bucket;
	for ( uint32_t i = 0; i < 7; ++i ) {
		auto & entry = bucket.hashes[i];
		const uint32_t key = 0x12345678 + i;
		entry.key = key ^ static_cast<uint32_t>( reinterpret_cast<uintptr_t>( &entry.value ) );
		entry.value = ( ( i + 1ULL ) << 8 ) ^ ( key * 0x100000001ULL );
		bucket.handlers[i] = handler;
	}
	CHECK( !invoker.Bind( registry, 0 ) );
	registry.buckets[1] = nullptr;
	CHECK( invoker.Bind( registry, 0 ) );
	for ( uint32_t i = 1; i <= 7; ++i ) {
		CHECK( Is( invoker.FindHandler( i << 8 ), handler ) );
	}
	CHECK( !invoker.FindHandler( 0x800 ) );

	// Resolve the SDK timer hash through the real revision map and its new bucket.
	constexpr uint64_t timer = 0x1DD05E817C89C737;
	registry = {};
	plain.hashes[0] = timer;
	plain.handlers[0] = handler;
	plain.next = nullptr;
	registry.buckets[timer & 0xFF] = &plain;
	CHECK( invoker.Bind( registry, NativeInvoker::RevisionForBuild( 3889 ) ) );
	CHECK( Is( invoker.FindHandler( 0x9CD27B0045628463 ), handler ) );
	puts( "PASS: plain and encoded native lookup" );
}

static void CheckInvocation() {

	using Info = rage::five::scrThread::Info;
	NativeInvoker invoker;
	Registrations table{};
	PlainBucket bucket{};
	bucket.count = 1;
	bucket.hashes[0] = 1;
	bucket.handlers[0] = []( Info * info ) {
		CHECK( info->GetArgumentCount() == 2 );
		info->SetResult( 0, info->GetArgument<uint64_t>( 0 ) + info->GetArgument<uint64_t>( 1 ) );
	};
	table.buckets[1] = &bucket;

	// A lookup before the natives are bound finds nothing and must not be remembered.
	CHECK( !invoker.Find( 1 ) );
	CHECK( invoker.Bind( table, 0, []( Info * info ) {
		CHECK( info->GetResult<uint64_t>( 0 ) == 42 );
		info->SetResult<uint64_t>( 1, 7 );
	} ) );

	NativeContext context;
	context.Push<uint64_t>( 40 );
	context.Push<uint64_t>( 2 );
	const auto native = invoker.Find( 1 );
	CHECK( native && Is( native->handler, bucket.handlers[0] ) && !native->extended );
	CHECK( invoker.Find( 1 ) == native && !invoker.Find( 2 ) );
	const auto result = invoker.Invoke( *native, context );
	CHECK( result[0] == 42 && result[1] == 7 );
	puts( "PASS: native arguments, result and post-call order" );
}

// The layer's entity creation waits on the plugin fiber, which this test never reaches.
void ScriptManager::Wait( uint32_t ) {}

// The VI runtime the layer is attached to: the invoker under test and nothing else.
struct StubRuntime final : TitleRuntimeVI {
	NativeInvoker &		invoker;
	ScriptFunctions		functions;
	explicit StubRuntime( NativeInvoker & natives ) : invoker( natives ) {}
	NativeInvoker &		Natives() override { return invoker; }
	ScriptFunctions &	Functions() override { return functions; }
	uint8_t *			ResolveEntity( const rage::six::EntityReference & ) override { return nullptr; }
	rage::six::EntityReference ReferenceFor( uint8_t * ) override { return {}; }
	uint32_t			SpareReferences( EntityKind ) const override { return 0; }
	EntityPosition		PositionOf( const uint8_t * ) const override { return {}; }
	void				VisitEntities( EntityKind, bool ( * )( uint8_t *, void * ), void * ) override {}
	ScriptHostTask *	CurrentTask( rage::six::ActiveThreadHolder *& ) override { return nullptr; }
};
 uint32_t g_frameArgCount;
static uint64_t g_frameArgs[2];

// Calls Grand Theft Auto VI handlers by their own hash and by the hash of the Grand Theft Auto V native mapped to them.
static void CheckMapping() {

	using Frame = rage::six::NativeFrame;
	const auto handler = +[]( Frame * frame ) {
		const auto args = static_cast<const uint64_t *>( frame->args );
		g_frameArgCount = frame->argCount;
		g_frameArgs[0] = frame->argCount > 0 ? args[0] : 0;
		g_frameArgs[1] = frame->argCount > 1 ? args[1] : 0;
		static_cast<uint64_t *>( frame->results )[0] = 42;
	};

	// The first mapping that passes one slot through unchanged and returns its result as it is.
	const NativeMapping * mapped = nullptr;
	for ( int i = 0; i < g_nativeMappingCount && !mapped; ++i ) {
		const NativeMapping & candidate = g_nativeMappings[i];
		if ( candidate.stepCount == 1 && candidate.result == ResultKind::Raw && g_nativeMappingSteps[candidate.firstStep] == 0 ) {
			mapped = &candidate;
		}
	}
	CHECK( mapped != nullptr );
	CHECK( VScriptCompat::FindMapping( mapped->hashV ) == mapped );
	CHECK( !VScriptCompat::FindMapping( 0 ) && !VScriptCompat::FindMapping( 1 ) );

	NativeInvoker invoker;
	CHECK( !invoker.Find( mapped->hashVI ) );
	invoker.Bind( NativeInvoker::HandlerMap{ { mapped->hashVI, handler } } );
	CHECK( invoker.GetHandlerCount() == 1 && invoker.FindHandler( mapped->hashVI ) && !invoker.FindHandler( mapped->hashV ) );

	CHECK( !invoker.Find( mapped->hashV ) );

	StubRuntime runtime( invoker );
	ScriptExtension * const extension = ScriptExtension::Installed();
	CHECK( extension != nullptr );
	extension->Attach( runtime );
	invoker.Bind( NativeInvoker::HandlerMap{ { mapped->hashVI, handler } }, extension );

	NativeContext context;
	context.Push<uint64_t>( 5 );
	context.Push<uint64_t>( 6 );
	const auto direct = invoker.Find( mapped->hashVI );
	CHECK( direct && !direct->extended );
	CHECK( invoker.Invoke( *direct, context )[0] == 42 && g_frameArgCount == 2 && g_frameArgs[0] == 5 && g_frameArgs[1] == 6 );

	const auto viaV = invoker.Find( mapped->hashV );
	CHECK( viaV && viaV->extended && viaV->handler == direct->handler );
	CHECK( invoker.Invoke( *viaV, context )[0] == 42 && g_frameArgCount == 1 && g_frameArgs[0] == 5 );
	puts( "PASS: direct and mapped Grand Theft Auto VI native calls" );
}

int main( int argc, char ** argv ) {

	CheckVersions();
	CheckTranslation();
	CheckRegistration();
	CheckInvocation();
	CheckMapping();

	// Optional import and registration check in a game-free host. ScriptMain cannot tick here.
	if ( argc == 2 && strcmp( argv[1], "--load-smoke" ) == 0 ) {
		HMODULE smoke = LoadLibraryExW( L"LegacySmoke.asi", nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32 );
		CHECK( smoke && GetModuleHandleW( L"ScriptHookV.dll" ) );
		CHECK( FreeLibrary( smoke ) );
		puts( "PASS: ASI load and unload (no game ticks)" );
	}
}
