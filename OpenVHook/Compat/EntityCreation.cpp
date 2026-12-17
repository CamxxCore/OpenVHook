#include "Angles.h"
#include "VCompat.h"
#include "..\Scripting\ScriptManager.h"
#include "..\Utility\Log.h"

#include <cstring>
#include <random>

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

	// The stock object function takes the model, the position and seven flags it leaves at zero.
	const uint32_t CreateObjectFunction = 0x1BE38;
	const uint32_t EntityScriptHeap = 2;
	const int TaskFinished = 5;
	const uint64_t CreationTimeoutMs = 15000;

	// IS_MODEL_VALID and GET_ENTITY_MODEL.
	const uint64_t ModelValidNative = 0xF848F103C6D37271;
	const uint64_t EntityModelNative = 0x6DEF2C9A2589560C;
	const int MaxModelCandidates = 64;

	const char * KindName( EntityKind kind ) {

		return kind == EntityKind::Vehicle ? "vehicle" : kind == EntityKind::Ped ? "ped" : "object";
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
}

// CREATE_PED takes a ped type before the model, position and heading that CREATE_VEHICLE starts with. CREATE_OBJECT
// takes the model and position and no heading.
uint64_t * VScriptCompat::InvokeCreation( EntityKind kind, NativeContext & context ) {

	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const uint32_t first = kind == EntityKind::Ped ? 1 : 0;
	uint64_t arguments[5] = {};
	for ( uint32_t i = 0; i < 5 && first + i < pushedCount; i++ ) {
		arguments[i] = pushed[first + i];
	}

	const int handle = CreateEntity( kind, SubstituteModel( kind, WidenHash( static_cast<uint32_t>( arguments[0] ) ) ),
		( arguments[1] & 0xFFFFFFFF ) | ( arguments[2] << 32 ), arguments[3] & 0xFFFFFFFF,
		kind == EntityKind::Object ? 0 : RadiansSlot( arguments[4] ) );

	context.ClearResult();
	*reinterpret_cast<uint64_t *>( context.GetResultPointer() ) = static_cast<uint32_t>( handle );
	return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
}

// Grand Theft Auto V's models are not in Grand Theft Auto VI. One it lacks is replaced by the model of an entity of
// the same kind that is in the world, which is loaded; the player's own model is the last choice.
uint64_t VScriptCompat::SubstituteModel( EntityKind kind, uint64_t model ) {

	const NativeHandlerFunction isValid = Handler( ModelValidNative );
	const NativeHandlerFunction entityModel = Handler( EntityModelNative );
	if ( !isValid || !entityModel ) {
		return model;
	}

	uint64_t validSlots[1 + 4] = { model };
	NativeFrame validFrame = { validSlots, validSlots + 1, 1, 0 };
	isValid( &validFrame );
	if ( validSlots[1] & 0xFF ) {
		return model;
	}

	int handles[MaxModelCandidates];
	const int count = GetEntities( kind, handles, MaxModelCandidates );
	const EntityReference player = GetPlayerPed( 0 );
	uint64_t candidates[MaxModelCandidates];
	int candidateCount = 0;
	uint64_t playerModel = 0;

	for ( int i = 0; i < count; i++ ) {

		const EntityReference reference = GetReference( handles[i] );
		uint64_t slots[2 + 4] = { reference.lo, reference.hi };
		NativeFrame frame = { slots, slots + 2, 2, 0 };
		entityModel( &frame );

		if ( slots[2] == 0 ) {
			continue;
		}
		if ( reference.lo == player.lo && reference.hi == player.hi ) {
			playerModel = slots[2];
		} else {
			candidates[candidateCount++] = slots[2];
		}
	}

	if ( candidateCount == 0 && playerModel != 0 ) {
		candidates[candidateCount++] = playerModel;
	}
	if ( candidateCount == 0 ) {
		LOG_WARNING( "Entity creation: model %llX is not in this game and the world has no %s to take a model from", model, KindName( kind ) );
		return model;
	}

	static std::mt19937 generator( std::random_device{}() );
	const uint64_t substitute = candidates[std::uniform_int_distribution<int>( 0, candidateCount - 1 )( generator )];
	if ( m_substitutedModels.insert( model ).second ) {
		LOG_WARNING( "Entity creation: model %llX is not in this game; a %s of that model is created from the model of one in the world (this one from %llX)", model, KindName( kind ), substitute );
	}
	return substitute;
}

int VScriptCompat::CreateEntity( EntityKind kind, uint64_t model, uint64_t positionXY, uint64_t positionZ, uint64_t heading ) {

	ScriptFunctions & functions = m_runtime->Functions();
	ActiveThreadHolder * vm = nullptr;
	ScriptHostTask * host = m_runtime->CurrentTask( vm );
	uint32_t owner = 0;
	if ( !host || host->pin[0] || !functions.ReadOwningScript( &owner ) || !owner ) {
		LOG_WARNING( "Entity creation: no script host to create from (host %p, pinned %u, owning script %u, VM %p, active script %u, thread %lu)", host, host ? host->pin[0] : 0, owner, vm, vm && vm->activeThread ? vm->activeThread->id : 0, GetCurrentThreadId() );
		return 0;
	}

	void * program = vm->activeThread->program;
	const auto code = *reinterpret_cast<const uint8_t * const *>( static_cast<const char *>( program ) + 0xE8 );
	const bool vehicle = kind == EntityKind::Vehicle;
	const uint32_t offset = vehicle ? CreateVehicleFunction : kind == EntityKind::Ped ? CreatePedFunction : CreateObjectFunction;

	// The ped entry identifies the build of the native program; the object entry has its place in that build.
	const uint32_t checked = vehicle ? CreateVehicleFunction : CreatePedFunction;
	const auto expected = vehicle ? CreateVehicleCode : CreatePedCode;
	const size_t length = vehicle ? sizeof( CreateVehicleCode ) : sizeof( CreatePedCode );
	if ( !code || memcmp( code + checked, expected, length ) ) {
		LOG_ERROR( "Entity creation: unexpected native program entry at 0x%X", checked );
		return 0;
	}

	// Preserve the V defaults. The vehicle setup flags enable +0x3A and +0x45.
	const uint64_t pedArgs[] = { model, positionXY, positionZ, heading, 0, 0, 1, 0, 0, 0, 1, 0, 0 };
	const uint64_t vehicleArgs[] = { 0, model, 0, positionXY, positionZ, heading, 0x44, 0, 0 };
	const uint64_t objectArgs[] = { model, positionXY, positionZ, 0, 0, 0, 0, 0, 0, 0 };
	const uint64_t * const args = vehicle ? vehicleArgs : kind == EntityKind::Ped ? pedArgs : objectArgs;
	const uint32_t argCount = vehicle ? 9 : kind == EntityKind::Ped ? 13 : 10;
	const ScriptFunctionRef function = { offset, 0, program };
	uint64_t task = 0;
	int handle = 0;
	functions.Call( vm, function, args, argCount, EntityScriptHeap, task, *host );
	if ( ( host->pin[0] & 0xF ) == EntityScriptHeap ) {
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
				if ( !handle ) LOG_WARNING( "Entity creation: the game made no %s for model %llX", KindName( kind ), model );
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
