#include "../OpenVHook/Scripting/GameBuild.h"
#include "../OpenVHook/Scripting/NativeHashMap.h"
#include "../OpenVHook/Scripting/NativeInvoker.h"
#include "../OpenVHook/Scripting/ScriptThread.h"
#include "../SDK/inc/main.h"
#include "../SDK/inc/types.h"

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
static_assert( sizeof( rage::five::scrThread ) == 0xD0 && sizeof( ScriptThread ) == 0x160 );
static_assert( sizeof( Bucket ) == 0xC0 && sizeof( Bucket::HashEntry ) == 16 );
static_assert( offsetof( Bucket, hashes ) + offsetof( Bucket::HashEntry, value ) == 0x54 );
static_assert( VER_UNK == -1 && VER_1_0_617_1_NOSTEAM == 17 && VER_1_0_1868_4_EGS == 58 );
static_assert( VER_1_0_2245_0_NOSTEAM == 68 && VER_1_0_3889_0 == 103 );

#define CHECK(expr) do { if ( !(expr) ) { printf( "FAIL line %d: %s\n", __LINE__, #expr ); exit( 1 ); } } while (0)

static void CheckVersions() {

	const int last[] = { 1, 3, 5, 9, 11, 13, 15, 17, 19, 23, 25, 27, 29, 33, 35, 37, 39,
		41, 45, 49, 53, 58, 62, 68, 70, 79, 82, 103 };
	static_assert( std::size( last ) == NativeHashMapDepth && VER_SIZE == 104 );
	for ( int i = 0; i < VER_SIZE; ++i ) {
		CHECK( NativeInvoker::RevisionForBuild( GameBuild::FromId( i ).build ) == std::lower_bound( std::begin( last ), std::end( last ), i ) - last );
	}
	CHECK( strcmp( GameBuild::FromId( VER_1_0_3889_0 ).name, "VER_1_0_3889_0" ) == 0 );
	CHECK( GameBuild::FromFileVersion( 2372, 2 ).version == VER_UNK );
	CHECK( NativeInvoker::RevisionForBuild( GameBuild::FromFileVersion( 2372, 2 ).build ) == 24 );
	CHECK( GameBuild::FromFileVersion( 2699, 0 ).version == VER_UNK );
	CHECK( GameBuild::FromFileVersion( 2699, 16 ).version == VER_1_0_2699_16 );
	CHECK( GameBuild::FromFileVersion( 3889, 0 ).version == VER_1_0_3889_0 );
	CHECK( GameBuild::FromFileVersion( 3889, 1 ).version == VER_UNK );
	CHECK( GameBuild::FromFileVersion( 9999, 0 ).version == VER_UNK );
	const auto module = GetModuleHandleW( nullptr );
	CHECK( FindResourceW( module, MAKEINTRESOURCEW( 1 ), MAKEINTRESOURCEW( 16 ) ) != nullptr );
	const auto detected = GameBuild::Detect( reinterpret_cast<uintptr_t>( module ) );
	CHECK( detected.version == VER_1_0_3889_0 && NativeInvoker::RevisionForBuild( detected.build ) == 27 );
}

static void CheckTranslation() {

	constexpr int latest = NativeHashMapDepth - 1;
	CHECK( NativeInvoker::TranslateHash( 0, latest ) == 0 );
	CHECK( NativeInvoker::TranslateHash( 1, latest ) == 0 );
	CHECK( NativeInvoker::TranslateHash( 1, 0 ) == 1 );
	CHECK( NativeInvoker::TranslateHash( 0x9CD27B0045628463, 23 ) == 0x578C4EF320340AF7 );
	CHECK( NativeInvoker::TranslateHash( 0x9CD27B0045628463, latest ) == 0x1DD05E817C89C737 );
	CHECK( NativeInvoker::TranslateHash( 0xFC8202EFC642E6F2, latest ) == 0x8034325BF6D6E41F );
	int absent = 0;
	for ( const auto & row : g_nativeHashMap ) {
		const auto first = std::find_if( std::begin( row ), std::end( row ), []( uint64_t h ) { return h != 0; } );
		CHECK( first != std::end( row ) );
		CHECK( NativeInvoker::TranslateHash( *first, latest ) == row[latest] );
		if ( !row[latest] ) ++absent;
	}
	CHECK( absent > 0 );
	printf( "PASS: %d version IDs, %d native rows (%d absent)\n", VER_SIZE, NativeHashMapCount, absent );
}

static void CheckRegistration() {

	NativeInvoker invoker;
	Registrations registry{};
	CHECK( !invoker.Initialize( registry, 0 ) );
	const auto handler = +[]( rage::five::scrThread::Info * ) {};

	PlainBucket plain{}, next{};
	plain.count = next.count = 1;
	plain.hashes[0] = 1;
	plain.next = &next;
	next.hashes[0] = 0x101;
	next.handlers[0] = handler;
	registry.buckets[1] = &plain;
	CHECK( invoker.Initialize( registry, 0 ) );
	CHECK( invoker.Find( 0x101 ) == handler );
	CHECK( !invoker.Find( 0x201 ) );
	plain.count = 8;
	CHECK( !invoker.Find( 0x101 ) );
	CHECK( !invoker.Initialize( registry, 0 ) );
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
	CHECK( !invoker.Initialize( registry, 0 ) );
	registry.buckets[1] = nullptr;
	CHECK( invoker.Initialize( registry, 0 ) );
	for ( uint32_t i = 1; i <= 7; ++i ) {
		CHECK( invoker.Find( i << 8 ) == handler );
	}
	CHECK( !invoker.Find( 0x800 ) );

	// Resolve the SDK timer hash through the real revision map and its new bucket.
	constexpr uint64_t timer = 0x1DD05E817C89C737;
	registry = {};
	plain.hashes[0] = timer;
	plain.handlers[0] = handler;
	plain.next = nullptr;
	registry.buckets[timer & 0xFF] = &plain;
	CHECK( invoker.Initialize( registry, NativeInvoker::RevisionForBuild( 3889 ) ) );
	CHECK( invoker.Find( 0x9CD27B0045628463 ) == handler );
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
	CHECK( invoker.Initialize( table, 0, []( Info * info ) {
		CHECK( info->GetResult<uint64_t>( 0 ) == 42 );
		info->SetResult<uint64_t>( 1, 7 );
	} ) );

	NativeContext context;
	context.Push<uint64_t>( 40 );
	context.Push<uint64_t>( 2 );
	const auto function = invoker.Find( 1 );
	CHECK( function == bucket.handlers[0] );
	const auto result = invoker.Invoke( function, context );
	CHECK( result[0] == 42 && result[1] == 7 );
	puts( "PASS: native arguments, result and post-call order" );
}

int main( int argc, char ** argv ) {

	CheckVersions();
	CheckTranslation();
	CheckRegistration();
	CheckInvocation();

	// Optional import and registration check in a game-free host. ScriptMain cannot tick here.
	if ( argc == 2 && strcmp( argv[1], "--load-smoke" ) == 0 ) {
		HMODULE smoke = LoadLibraryExW( L"LegacySmoke.asi", nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32 );
		CHECK( smoke && GetModuleHandleW( L"ScriptHookV.dll" ) );
		CHECK( FreeLibrary( smoke ) );
		puts( "PASS: ASI load and unload (no game ticks)" );
	}
}
