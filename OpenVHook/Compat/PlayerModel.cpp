#include "VCompat.h"
#include "..\Utility\Log.h"

#include <algorithm>
#include <initializer_list>

using namespace Utility;
using namespace rage::six;

namespace {

	constexpr uint64_t ModelValidNative = 0xF848F103C6D37271;
	constexpr uint64_t ModelIsPedNative = 0x292E82253C0F6216;
	constexpr uint64_t EntityExistsNative = 0xD1F0E9882BD42914;
	constexpr uint64_t EntityModelNative = 0x6DEF2C9A2589560C;
	constexpr uint64_t EntityCoordsNative = 0x6C660BB25792A0F9;
	constexpr uint64_t EntityHeadingNative = 0x91D0AAF83DCF226A;
	constexpr uint64_t SetEntityCoordsNative = 0x53E25C7ADC65CCAE;
	constexpr uint64_t SetEntityHeadingNative = 0xBA3B9AE430D463F9;
	constexpr uint64_t SetEntityVisibleNative = 0x37B27ED0E86B4B03;
	constexpr uint64_t SetEntityCollisionNative = 0xF6BAC47309907DF6;
	constexpr uint64_t FreezeEntityNative = 0x294E68AB82610485;
	constexpr uint64_t SetEntityInvincibleNative = 0x3BD903475A3C78C9;
	constexpr uint64_t MissionEntityNative = 0xF7D1A79123E63D77;
	constexpr uint64_t DeletePedNative = 0x066C9A3A33F10EBF;
	constexpr uint64_t ChangePlayerPedNative = 0x0AB768C90340657C;
	constexpr uint64_t PedInVehicleNative = 0xE2DA35F466854298;
	constexpr uint64_t VehicleOfPedNative = 0xE5D157829F6B52FE;
	constexpr uint64_t PedInSeatNative = 0x8F49AC9944BF22DD;
	constexpr uint64_t SetPedIntoVehicleNative = 0x61E3F9C208A4F29D;

	constexpr std::initializer_list<uint64_t> Natives = { ModelValidNative, ModelIsPedNative, EntityExistsNative, EntityModelNative,
		EntityCoordsNative, EntityHeadingNative, SetEntityCoordsNative, SetEntityHeadingNative, SetEntityVisibleNative,
		SetEntityCollisionNative, FreezeEntityNative, SetEntityInvincibleNative, MissionEntityNative, DeletePedNative,
		ChangePlayerPedNative, PedInVehicleNative, VehicleOfPedNative, PedInSeatNative, SetPedIntoVehicleNative };

	constexpr int DriverSeat = -1;
	constexpr int LastSeat = 15;

	struct Results {
		uint64_t	slots[4] = {};

		bool			Flag() const { return ( slots[0] & 0xFF ) != 0; }
		EntityReference	Entity() const { return { slots[0], slots[1] }; }
	};

	Results Call( NativeHandlerFunction native, std::initializer_list<uint64_t> arguments ) {

		uint64_t slots[8] = {};
		std::copy( arguments.begin(), arguments.end(), slots );
		Results results;
		NativeFrame frame = { slots, results.slots, static_cast<uint32_t>( arguments.size() ), 0 };
		native( &frame );
		return results;
	}

	bool IsNull( const EntityReference & reference ) {

		return reference.lo == 0 && reference.hi == 0;
	}

	bool IsSame( const EntityReference & a, const EntityReference & b ) {

		return a.lo == b.lo && a.hi == b.hi;
	}
}

bool VScriptCompat::CanSetPlayerModel() const {

	return m_runtime->Functions().IsBound() && std::ranges::all_of( Natives, [this]( uint64_t native ) { return Handler( native ) != nullptr; } );
}

void VScriptCompat::RetirePed( EntityReference ped ) {

	if ( IsNull( ped ) ) {
		return;
	}

	EntityReference remaining = ped;
	Call( Handler( MissionEntityNative ), { ped.lo, ped.hi, 1, 1 } );
	Call( Handler( DeletePedNative ), { reinterpret_cast<uint64_t>( &remaining ) } );
	if ( !Call( Handler( EntityExistsNative ), { ped.lo, ped.hi } ).Flag() || IsNull( remaining ) ) {
		return;
	}

	// Setting the position takes the ped out of the vehicle it sits in, which frees the seat.
	if ( Call( Handler( PedInVehicleNative ), { ped.lo, ped.hi, 0, 0, 0 } ).Flag() ) {
		const Results position = Call( Handler( EntityCoordsNative ), { ped.lo, ped.hi, 1 } );
		Call( Handler( SetEntityCoordsNative ), { ped.lo, ped.hi, position.slots[0], position.slots[1] & 0xFFFFFFFF, 0, 0, 0, 0 } );
	}
	Call( Handler( SetEntityVisibleNative ), { ped.lo, ped.hi, 0 } );
	Call( Handler( SetEntityCollisionNative ), { ped.lo, ped.hi, 0, 0, 0 } );
	Call( Handler( FreezeEntityNative ), { ped.lo, ped.hi, 1 } );
	Call( Handler( SetEntityInvincibleNative ), { ped.lo, ped.hi, 1 } );
	m_hiddenPeds.push_back( ped );
}

VScriptCompat::EntityReference VScriptCompat::RestorePed( uint64_t model ) {

	std::erase_if( m_hiddenPeds, [this]( const EntityReference & ped ) { return !Call( Handler( EntityExistsNative ), { ped.lo, ped.hi } ).Flag(); } );

	const auto found = std::ranges::find_if( m_hiddenPeds, [&]( const EntityReference & ped ) { return Call( Handler( EntityModelNative ), { ped.lo, ped.hi } ).slots[0] == model; } );
	if ( found == m_hiddenPeds.end() ) {
		return {};
	}

	const EntityReference ped = *found;
	m_hiddenPeds.erase( found );
	Call( Handler( SetEntityInvincibleNative ), { ped.lo, ped.hi, 0 } );
	Call( Handler( FreezeEntityNative ), { ped.lo, ped.hi, 0 } );
	Call( Handler( SetEntityCollisionNative ), { ped.lo, ped.hi, 0, 1, 0 } );
	Call( Handler( SetEntityVisibleNative ), { ped.lo, ped.hi, 1 } );
	return ped;
}

// VI's own SET_PLAYER_MODEL only queues a request, so the player is given another ped of the model where the old one
// stands, which is what a Grand Theft Auto V script sees: the same player index with a new ped handle.
uint64_t * VScriptCompat::InvokeSetPlayerModel( NativeContext & context ) {

	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const uint64_t player = pushedCount > 0 ? pushed[0] & 0xFFFFFFFF : 0;
	const uint64_t model = pushedCount > 1 ? WidenHash( static_cast<uint32_t>( pushed[1] ) ) : 0;

	const auto finish = [&]() {

		context.ClearResult();
		return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	};

	if ( !Call( Handler( ModelValidNative ), { model } ).Flag() || !Call( Handler( ModelIsPedNative ), { model } ).Flag() ) {
		LOG_WARNING( "SET_PLAYER_MODEL: %llX is no ped model of this game; the player keeps its model", model );
		return finish();
	}

	EntityReference old = GetPlayerPed( player );
	if ( IsNull( old ) ) {
		return finish();
	}

	EntityReference ped = RestorePed( model );
	if ( IsNull( ped ) ) {
		const Results position = Call( Handler( EntityCoordsNative ), { old.lo, old.hi, 1 } );
		const uint64_t heading = Call( Handler( EntityHeadingNative ), { old.lo, old.hi } ).slots[0] & 0xFFFFFFFF;
		ped = GetReference( CreateEntity( EntityKind::Ped, model, position.slots[0], position.slots[1] & 0xFFFFFFFF, heading ) );
		if ( IsNull( ped ) ) {
			return finish();
		}

		// The creation can take several frames, in which the player moves on and can get another ped.
		old = GetPlayerPed( player );
	}

	const Results position = Call( Handler( EntityCoordsNative ), { old.lo, old.hi, 1 } );
	const uint64_t heading = Call( Handler( EntityHeadingNative ), { old.lo, old.hi } ).slots[0] & 0xFFFFFFFF;
	EntityReference vehicle = {};
	int seat = DriverSeat;
	if ( Call( Handler( PedInVehicleNative ), { old.lo, old.hi, 0, 0, 0 } ).Flag() ) {
		vehicle = Call( Handler( VehicleOfPedNative ), { old.lo, old.hi, 0 } ).Entity();
		while ( seat <= LastSeat && !IsSame( Call( Handler( PedInSeatNative ), { vehicle.lo, vehicle.hi, static_cast<uint32_t>( seat ) } ).Entity(), old ) ) {
			seat++;
		}
	}

	Call( Handler( ChangePlayerPedNative ), { player, ped.lo, ped.hi, 0, 1, 0 } );
	if ( !IsSame( GetPlayerPed( player ), ped ) ) {
		LOG_WARNING( "SET_PLAYER_MODEL: the game kept the player's ped instead of the new one of model %llX", model );
		RetirePed( ped );
		return finish();
	}

	RetirePed( old );
	if ( !IsNull( vehicle ) && seat <= LastSeat ) {
		Call( Handler( SetPedIntoVehicleNative ), { ped.lo, ped.hi, vehicle.lo, vehicle.hi, static_cast<uint32_t>( seat ) } );
	} else {
		Call( Handler( SetEntityCoordsNative ), { ped.lo, ped.hi, position.slots[0], position.slots[1] & 0xFFFFFFFF, 0, 0, 0, 0 } );
		Call( Handler( SetEntityHeadingNative ), { ped.lo, ped.hi, heading } );
	}
	return finish();
}
