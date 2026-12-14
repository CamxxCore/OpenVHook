#include "VCompat.h"
#include "..\Scripting\ScriptManager.h"
#include "..\Utility\Log.h"

#include <cstring>

using namespace Utility;
using namespace rage::six;

namespace {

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
}

// CREATE_PED takes a ped type before the model, position and heading that CREATE_VEHICLE starts with.
uint64_t * VScriptCompat::InvokeCreation( bool vehicle, NativeContext & context ) {

	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const uint32_t first = vehicle ? 0 : 1;
	uint64_t arguments[5] = {};
	for ( uint32_t i = 0; i < 5 && first + i < pushedCount; i++ ) {
		arguments[i] = pushed[first + i];
	}

	const int handle = CreateEntity( vehicle, WidenHash( static_cast<uint32_t>( arguments[0] ) ),
		( arguments[1] & 0xFFFFFFFF ) | ( arguments[2] << 32 ), arguments[3] & 0xFFFFFFFF, arguments[4] & 0xFFFFFFFF );

	context.ClearResult();
	*reinterpret_cast<uint64_t *>( context.GetResultPointer() ) = static_cast<uint32_t>( handle );
	return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
}

int VScriptCompat::CreateEntity( bool vehicle, uint64_t model, uint64_t positionXY, uint64_t positionZ, uint64_t heading ) {

	ScriptFunctions & functions = m_runtime->Functions();
	ActiveThreadHolder * vm = nullptr;
	ScriptHostTask * host = m_runtime->CurrentTask( vm );
	uint32_t owner = 0;
	if ( !host || host->pin[0] || !functions.ReadOwningScript( &owner ) || !owner ) return 0;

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
	if ( functions.Call( vm, function, vehicle ? vehicleArgs : pedArgs, vehicle ? 9 : 13, EntityScriptHeap, task, *host )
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
				handle = GetHandle( { reference[0], reference[1] } );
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
	functions.Release( *host );
	return handle;
}
