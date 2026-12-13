#include "NativeUtilities.h"
#include "ScriptManager.h"
#include "..\Utility\Game.h"
#include "..\Utility\Pattern.h"

#include <type_traits>

using namespace Utility;
using namespace rage::six;

namespace {

	// The Grand Theft Auto V natives that create a ped and a vehicle, by the hash SDK/inc/natives.h gives them.
	const uint64_t CreatePedV = 0xD49F9B0955C367DE;
	const uint64_t CreateVehicleV = 0xAF35D0D2583051B0;

	const uint32_t CreatePedFunction = 0x18247;
	const unsigned char CreatePedCode[] = {
		0x37, 0xAB, 0x95, 0x7A, 0x08, 0xB0, 0x17, 0xE0, 0x5E, 0xA4, 0xEB, 0x85, 0xC2, 0x1C, 0xE0, 0xAB, 0x9D, 0xAA,
		0x66, 0x33, 0x47, 0x96, 0x6D, 0xA7, 0xB6, 0x1F, 0xCD, 0x35, 0xA8, 0x8B, 0x22, 0x47, 0xB5, 0x8D, 0xE6 };

	// The stock vehicle function builds the setup and supplies its own Task<Vehicle> type.
	const uint32_t CreateVehicleFunction = 0x2EC4D;
	const uint8_t CreateVehicleCode[] = {
		0x74, 0x2F, 0x7D, 0xF1, 0x3E, 0x5D, 0x85, 0xB0, 0x17, 0x4F, 0xF1, 0xD5, 0xBD, 0xD5, 0x94, 0x1E };
	const uint32_t EntityScriptHeap = 2;
	const int TaskFinished = 5;
	const uint64_t CreationTimeoutMs = 15000;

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

void NativeUtilities::Bind() {

	m_callScriptFunction		= FindOptionalPattern<std::remove_pointer_t<CallScriptFunction>>( "invokeScriptFunction", "56 53 48 83 EC 38 48 89 CE 8B 4C 24 78 48 8B 44 24 70 8A 5E 10 C6 46 10 01" );

	// A task is kept alive by a pin and its entity is created on the script heap that holds entities.
	m_enterScriptHeap			= FindOptionalPattern<uint32_t *( uint32_t *, uint32_t )>( "enterScriptHeap", "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 38 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 01 4C 8D B8" );
	m_leaveScriptHeap			= FindOptionalPattern<int64_t( uint32_t * )>( "leaveScriptHeap", "41 57 41 56 41 54 56 57 53 48 83 EC 28 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 8B 39 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 89 B8 ? ? 00 00 83 FF 04" );
	m_pinScriptObject			= FindOptionalPattern<int64_t( uint32_t *, void * )>( "pinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 80 B8 08 00 00 00 00 75 05 E8 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 48 8B 98 ? ? 00 00 48 85 DB 0F 94 C0 48 85 FF" );
	m_unpinScriptObject			= FindOptionalPattern<int64_t( uint32_t * )>( "unpinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE 0F 84 ? ? ? ? 48 8D 4C 24 20 BA 02 00 00 00 E8 ? ? ? ? 8B 05" );
	m_getOwningScript			= FindOptionalPattern<char( uint32_t * )>( "getOwningScript", "56 57 53 48 83 EC 30 48 8D 7C 24 2C 48 89 CE 48 89 F9 E8 ? ? ? ? 8B 0F 31 DB 85 C9 74 ? E8 ? ? ? ? 48 85 C0 74 ? 8A 80 44 03 00 00 3C 07 74 ? 8B 7C 24 2C 89 F9 E8 ? ? ? ? 48 8B 08 48 8B 51 58" );

	if ( m_callScriptFunction && m_enterScriptHeap && m_leaveScriptHeap && m_pinScriptObject && m_unpinScriptObject && m_getOwningScript ) {
		for ( int revision = 0; revision < NativeRevisionCount; revision++ ) {
			for ( const uint64_t native : { CreatePedV, CreateVehicleV } ) {
				const uint64_t alias = NativeInvoker::TranslateHash( native, revision );
				if ( alias != 0 && m_natives.FindHandler( alias ) == nullptr ) {
					m_creationNatives[alias] = native == CreateVehicleV;
				}
			}
		}
	} else {
		LOG_WARNING( "CREATE_PED and CREATE_VEHICLE are unavailable" );
	}
}

bool NativeUtilities::Call( uint64_t hash, NativeContext & context ) {

	const auto creation = m_creationNatives.find( hash );
	if ( creation == m_creationNatives.end() ) {
		return false;
	}

	// CREATE_PED takes a ped type before the model, position and heading that CREATE_VEHICLE starts with.
	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const uint32_t first = creation->second ? 0 : 1;
	uint64_t arguments[5] = {};
	for ( uint32_t i = 0; i < 5 && first + i < pushedCount; i++ ) {
		arguments[i] = pushed[first + i];
	}

	const int handle = CreateEntity( creation->second, m_natives.WidenHash( static_cast<uint32_t>( arguments[0] ) ),
		( arguments[1] & 0xFFFFFFFF ) | ( arguments[2] << 32 ), arguments[3] & 0xFFFFFFFF, arguments[4] & 0xFFFFFFFF );

	context.ClearResult();
	*reinterpret_cast<uint64_t *>( context.GetResultPointer() ) = static_cast<uint32_t>( handle );
	return true;
}

int NativeUtilities::CreateEntity( bool vehicle, uint64_t model, uint64_t positionXY, uint64_t positionZ, uint64_t heading ) {

	ActiveThreadHolder * vm = nullptr;
	Task * host = m_current( vm );
	uint32_t owner = 0;
	if ( !host || host->pin[0] || !ReadOwningScript( m_getOwningScript, &owner ) || !owner ) return 0;

	void * program = vm->activeThread->program;
	const auto code = *reinterpret_cast<const uint8_t * const *>( static_cast<const char *>( program ) + 0xE8 );
	const uint32_t offset = vehicle ? CreateVehicleFunction : CreatePedFunction;
	const auto expected = vehicle ? CreateVehicleCode : CreatePedCode;
	const size_t length = vehicle ? sizeof( CreateVehicleCode ) : sizeof( CreatePedCode );
	if ( !code || memcmp( code + offset, expected, length ) ) {
		LOG_ERROR( "Entity creation: unexpected native program entry at 0x%X", offset );
		return 0;
	}

	// Preserve the V defaults. The vehicle setup flags enable +0x3A and +0x45.
	const uint64_t pedArgs[] = { model, positionXY, positionZ, heading, 0, 0, 1, 0, 0, 0, 1, 0, 0 };
	const uint64_t vehicleArgs[] = { 0, model, 0, positionXY, positionZ, heading, 0x44, 0, 0 };
	const ScriptFunctionRef function = { offset, 0, program };
	uint64_t task = 0;
	int handle = 0;
	if ( CallCreationFunction( vm, function, vehicle ? vehicleArgs : pedArgs, vehicle ? 9 : 13, task, *host )
		&& ( host->pin[0] & 0xF ) == EntityScriptHeap ) {
		// The suspended fiber owns the request. Keep the pin on the host so unregister can release it too.
		const uint64_t deadline = GetTickCount64() + CreationTimeoutMs;
		int status = -1;
		uint64_t reference[2] = {};
		for ( ;; ) {
			if ( !ReadTask( task, &status, reference ) ) {
				LOG_ERROR( "Entity creation: task %llX became unreadable", task );
				break;
			}
			if ( status == TaskFinished ) {
				handle = m_natives.GetHandle( { reference[0], reference[1] } );
				break;
			}
			if ( GetTickCount64() >= deadline ) {
				LOG_WARNING( "Entity creation: timed out at status %d", status );
				break;
			}
			ScriptManager::Wait( 1 );
		}
	} else {
		LOG_ERROR( "Entity creation: script %u failed to start a pinned task", vm->activeThread->id );
	}
	Release( *host );
	return handle;
}

void NativeUtilities::Release( Task & host ) {

	if ( !host.pin[0] ) return;
	if ( !Unpin( m_unpinScriptObject, host.pin ) ) LOG_ERROR( "Entity creation: releasing the pin faulted" );
	memset( host.pin, 0, sizeof( host.pin ) );
}

bool NativeUtilities::CallCreationFunction( ActiveThreadHolder * vm, const ScriptFunctionRef & function, const uint64_t * args, uint32_t count, uint64_t & task, Task & host ) {

	bool entered = false;
	bool completed = false;
	alignas( 16 ) uint32_t heapScope[16] = {};
	__try {
		m_enterScriptHeap( heapScope, EntityScriptHeap );
		entered = true;

		// Use the same adapter as script startup. It owns the VM's running state.
		m_callScriptFunction( vm, &function, count, args, &task, 1 );
		if ( task > 0x10000 ) {
			m_pinScriptObject( host.pin, reinterpret_cast<void *>( task ) );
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
