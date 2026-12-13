// Exercise the x64 call made by GTA V Legacy 3889 without loading the game.
#include "../OpenVHook/Scripting/RageTypes.h"
#include <cstdio>
#include <cstring>

using rage::five::scrThread;

class TestThread final : public scrThread {
public:
	void Reset( uint32_t, void *, uint32_t ) override {}
	State Run( uint32_t ) override { return RUNNING; }
	State Update( uint32_t ) override { return BLOCKED; }
	void Kill() override {}
};

static_assert( sizeof( void * ) == 8 && sizeof( TestThread ) == 0xD0 );
static_assert( offsetof( scrThread::Snapshot, threadId ) == 0 );
static_assert( offsetof( scrThread::Snapshot, programId ) == 4 );
static_assert( offsetof( scrThread::Snapshot, value ) == 8 );
static_assert( offsetof( scrThread::Snapshot, additionalData ) == 0xC );

static bool CheckSnapshot( uint32_t id, uint32_t program ) {

	TestThread thread{};
	thread.GetSerialized()->m_ThreadId = id;
	thread.GetSerialized()->m_Prog = program;
	const uint32_t value = 0x12345678;
	memcpy( reinterpret_cast<unsigned char *>( &thread ) + 0xC4, &value, sizeof( value ) );

	// Read the slot by byte offset so a misplaced method also fails this check.
	using Write = void ( * )( const scrThread *, scrThread::Snapshot & );
	const unsigned char * table;
	memcpy( &table, &thread, sizeof( table ) );
	Write write;
	memcpy( &write, table + 0x28, sizeof( write ) );

	scrThread::Snapshot records[ 3 ];
	memset( records, 0xCC, sizeof( records ) );
	write( &thread, records[ 1 ] );

	unsigned char guard[ 0x24 ];
	memset( guard, 0xCC, sizeof( guard ) );
	const auto & record = records[ 1 ];
	const unsigned char empty[ 0x15 ]{};
	return memcmp( &records[ 0 ], guard, sizeof( guard ) ) == 0
		&& memcmp( &records[ 2 ], guard, sizeof( guard ) ) == 0
		&& record.threadId == id && record.programId == program && record.value == value
		&& record.active == ( id != 0 || program != 0 )
		&& memcmp( record.additionalData, empty, sizeof( empty ) ) == 0;
}

int main() {

	if ( !CheckSnapshot( 0, 0 ) || !CheckSnapshot( 42, 0 ) ||
		!CheckSnapshot( 0, 9 ) || !CheckSnapshot( 42, 9 ) ) {
		puts( "FAIL: Legacy thread snapshot" );
		return 1;
	}
	puts( "PASS: Legacy thread snapshot at vtable +0x28" );
}
