#include "Angles.h"
#include "..\Scripting\ScriptManager.h"
#include "CombatAttributes.h"
#include "VCompat.h"
#include "VehicleSearch.h"

#include <algorithm>
#include <cstring>

using namespace rage::six;

namespace {

	// The generator keeps every mapping within these.
	constexpr uint32_t MaxSlots = 64;
	constexpr uint32_t MaxResultSlots = 4;
	constexpr int MaxPointers = 8;

	// IS_CONTROL_RELEASED, which holds for a control only when it holds for every action the control reads from.
	constexpr uint64_t ControlReleasedNative = 0x0C7788229B711C18;

	constexpr uint64_t ControlPressedNative = 0x6A8DA5B50C5DE432;
	constexpr uint64_t ControlJustReleasedNative = 0x62C7BE19AF06BFDA;

	// IS_CONTROL_PRESSED, IS_CONTROL_JUST_PRESSED, IS_CONTROL_JUST_RELEASED, IS_CONTROL_RELEASED and GET_CONTROL_NORMAL:
	// the natives that read a control, which ask every action the control reads from.
	constexpr uint64_t ControlReadNatives[] = {
		0x6A8DA5B50C5DE432, 0xE224B6D0A7FBE8EF, 0x62C7BE19AF06BFDA, ControlReleasedNative, 0xACD84A9C13C36472,
	};

	// An absent armour slot reads -1 and ignores writes.
	constexpr int PedArmourSlotCount = 6;

	uint64_t ScaleFloatSlot( uint64_t slot, float factor ) {

		float value;
		std::memcpy( &value, &slot, sizeof( value ) );
		value *= factor;

		uint32_t bits;
		std::memcpy( &bits, &value, sizeof( bits ) );
		return bits;
	}

	uint64_t PackVectorXY( uint64_t x, uint64_t y ) {

		return ( x & 0xFFFFFFFF ) | ( y << 32 );
	}

	// joaat of the text in lower case.
	uint32_t HashName( const char * text ) {

		uint32_t hash = 0;
		for ( const char * c = text; text != nullptr && *c; ++c ) {
			hash += static_cast<uint8_t>( *c >= 'A' && *c <= 'Z' ? *c + 32 : *c );
			hash += hash << 10;
			hash ^= hash >> 6;
		}
		hash += hash << 3;
		hash ^= hash >> 11;
		hash += hash << 15;
		return hash;
	}
}

EntityReference VScriptCompat::GetPlayerPed( uint64_t player ) const {

	const NativeHandlerFunction playerPed = Handler( g_playerPedNative );
	if ( playerPed == nullptr ) {
		return {};
	}

	uint64_t slots[1 + MaxResultSlots] = { player };
	NativeFrame frame = { slots, slots + 1, 1, 0 };
	playerPed( &frame );
	return { slots[1], slots[2] };
}

uint64_t * VScriptCompat::InvokeComposite( Composite composite, NativeContext & context ) {

	switch ( composite ) {

		case Composite::ClosestVehicleNode:
		case Composite::ClosestVehicleNodeWithHeading:
		case Composite::GroundZ:
		case Composite::RandomInt:
		case Composite::RandomFloat:
			return InvokeWorld( composite, context );

		case Composite::SetPlayerModel:
			return InvokeSetPlayerModel( context );

		default:
			break;
	}

	const uint64_t * const pushed = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );

	if ( composite == Composite::DisableAllControls ) {

		const uint64_t group = pushedCount > 0 ? pushed[0] & 0xFFFFFFFF : 0;
		for ( uint32_t i = 0; i < m_actionCount; i++ ) {
			uint64_t slots[3 + MaxResultSlots] = { group, m_actions[i], 0 };
			NativeFrame frame = { slots, slots + 3, 3, 0 };
			m_disableAction( &frame );
		}
		InputHook::LockLook();

		context.ClearResult();
		return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	}

	const EntityReference ped = GetReference( pushedCount > 0 ? static_cast<int>( pushed[0] ) : 0 );
	const int amount = pushedCount > 1 ? static_cast<int>( pushed[1] ) : 0;

	const auto readSlot = [&]( NativeHandlerFunction native, int slot ) {

		uint64_t slots[3 + MaxResultSlots] = { ped.lo, ped.hi, static_cast<uint64_t>( slot ) };
		NativeFrame frame = { slots, slots + 3, 3, 0 };
		native( &frame );

		float value;
		std::memcpy( &value, &slots[3], sizeof( value ) );
		return value;
	};

	const auto writeSlot = [&]( int slot, float value ) {

		uint64_t slots[4 + MaxResultSlots] = { ped.lo, ped.hi, 0, static_cast<uint64_t>( slot ) };
		std::memcpy( &slots[2], &value, sizeof( value ) );
		NativeFrame frame = { slots, slots + 4, 4, 0 };
		m_setArmourSlot( &frame );
	};

	const auto total = [&]() {

		float sum = 0.0f;
		for ( int slot = 0; slot < PedArmourSlotCount; slot++ ) {
			sum += (std::max)( readSlot( m_armourSlot, slot ), 0.0f );
		}
		return sum;
	};

	const auto spread = [&]( float remaining ) {

		for ( int slot = 0; slot < PedArmourSlotCount; slot++ ) {
			const float maximum = readSlot( m_armourSlotMax, slot );
			if ( maximum < 0.0f ) {
				continue;
			}

			const float value = (std::min)( (std::max)( remaining, 0.0f ), maximum );
			writeSlot( slot, value );
			remaining -= value;
		}
	};

	uint64_t * const results = reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	results[0] = 0;
	results[1] = 0;
	results[2] = 0;

	if ( ped.lo == 0 && ped.hi == 0 ) {
		return results;
	}

	switch ( composite ) {

		case Composite::GetPedArmour:
			results[0] = static_cast<uint32_t>( static_cast<int>( total() + 0.5f ) );
			break;

		case Composite::SetPedArmour:
			spread( static_cast<float>( amount ) );
			break;

		case Composite::AddArmourToPed:
			spread( total() + static_cast<float>( amount ) );
			break;

		default:
			break;
	}

	return results;
}

uint64_t * VScriptCompat::InvokeMapped( const Native & native, NativeContext & context ) {

	const NativeMapping & mapping = *native.mapping;
	uint64_t * const pushed = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const auto argument = [=]( uint32_t index ) { return index < pushedCount ? pushed[index] : 0; };

	// A pointer argument points the native at a converted copy, which is converted back after the call. The copy is
	// aligned for the 16-byte stores the engine writes vectors with.
	struct Pointer {
		ArgumentKind	kind;
		void *			target;
		alignas( 16 ) uint64_t	value[2];
	};

	uint64_t slots[MaxSlots + MaxResultSlots];
	uint32_t slotCount = 0;
	Pointer pointers[MaxPointers];
	int pointerCount = 0;
	int controlSlot = -1;
	uint32_t control = 0;

	for ( uint32_t i = 0; i < mapping.stepCount; i++ ) {

		const uint16_t step = g_nativeMappingSteps[mapping.firstStep + i];
		const ArgumentKind kind = static_cast<ArgumentKind>( step >> 8 );
		const uint32_t index = step & 0xFF;

		switch ( kind ) {

			case ArgumentKind::Slot:
				slots[slotCount++] = argument( index );
				break;

			case ArgumentKind::Zero:
				slots[slotCount++] = 0;
				break;

			case ArgumentKind::LowHalf:
				slots[slotCount++] = argument( index ) & 0xFFFFFFFF;
				break;

			case ArgumentKind::Bits8: {
				uint64_t bits = 0;
				for ( uint32_t bit = 0; bit < 8; bit++ ) {
					if ( argument( index + bit ) & 0xFF ) {
						bits |= 1ull << bit;
					}
				}
				slots[slotCount++] = bits;
				break;
			}

			case ArgumentKind::Constant:
				slots[slotCount++] = g_nativeMappingConstants[index];
				break;

			case ArgumentKind::HighHalf:
				slots[slotCount - 1] |= argument( index ) << 32;
				break;

			case ArgumentKind::Thousandth:
				slots[slotCount++] = ScaleFloatSlot( argument( index ), 0.001f );
				break;

			case ArgumentKind::Radians:
				slots[slotCount++] = RadiansSlot( argument( index ) );
				break;

			case ArgumentKind::TaskHeading:
				slots[slotCount++] = TaskHeadingSlot( argument( index ) );
				break;

			case ArgumentKind::RadiansVector:
				slots[slotCount++] = PackVectorXY( RadiansSlot( argument( index ) ), RadiansSlot( argument( index + 1 ) ) );
				slots[slotCount++] = RadiansSlot( argument( index + 2 ) );
				break;

			case ArgumentKind::Entity: {
				const EntityReference reference = GetReference( static_cast<int>( argument( index ) ) );
				slots[slotCount++] = reference.lo;
				slots[slotCount++] = reference.hi;
				break;
			}

			case ArgumentKind::PlayerPed:
			case ArgumentKind::LocalPlayerPed: {
				const EntityReference reference = GetPlayerPed( kind == ArgumentKind::PlayerPed ? argument( index ) : 0 );
				slots[slotCount++] = reference.lo;
				slots[slotCount++] = reference.hi;
				break;
			}

			case ArgumentKind::Vector:
				slots[slotCount++] = PackVectorXY( argument( index ), argument( index + 1 ) );
				slots[slotCount++] = argument( index + 2 ) & 0xFFFFFFFF;
				break;

			case ArgumentKind::Hash:
				slots[slotCount++] = WidenHash( static_cast<uint32_t>( argument( index ) ) );
				break;

			case ArgumentKind::Control: {
				control = static_cast<uint32_t>( argument( index ) );
				controlSlot = static_cast<int>( slotCount );
				slots[slotCount++] = WidenHash( control < static_cast<uint32_t>( g_controlActionCount ) ? g_controlActions[control] : control );
				break;
			}

			case ArgumentKind::NameHash:
				slots[slotCount++] = WidenHash( HashName( reinterpret_cast<const char *>( argument( index ) ) ) );
				break;

			case ArgumentKind::CombatFlag:
			case ArgumentKind::CombatFloat: {
				const uint32_t id = static_cast<uint32_t>( argument( index ) );
				const int translated = kind == ArgumentKind::CombatFlag ? TranslateCombatId( CombatFlags, id )
					: TranslateCombatId( CombatFloats, id );
				if ( index >= pushedCount || translated < 0 ) {
					context.ClearResult();
					return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
				}
				slots[slotCount++] = static_cast<uint32_t>( translated );
				break;
			}

			case ArgumentKind::EntityPointer:
			case ArgumentKind::VectorPointer:
			case ArgumentKind::HashPointer:
			case ArgumentKind::HeadingPointer: {

				void * const target = reinterpret_cast<void *>( argument( index ) );
				if ( target == nullptr ) {
					slots[slotCount++] = 0;
					break;
				}

				Pointer & pointer = pointers[pointerCount++];
				pointer.kind = kind;
				pointer.target = target;

				if ( kind == ArgumentKind::EntityPointer ) {
					const EntityReference reference = GetReference( *static_cast<int *>( target ) );
					pointer.value[0] = reference.lo;
					pointer.value[1] = reference.hi;
				} else if ( kind == ArgumentKind::VectorPointer ) {
					const uint64_t * vector = static_cast<uint64_t *>( target );
					pointer.value[0] = PackVectorXY( vector[0], vector[1] );
					pointer.value[1] = vector[2] & 0xFFFFFFFF;
				} else if ( kind == ArgumentKind::HeadingPointer ) {
					pointer.value[0] = 0;
				} else {
					pointer.value[0] = WidenHash( *static_cast<uint32_t *>( target ) );
				}

				slots[slotCount++] = reinterpret_cast<uint64_t>( pointer.value );
				break;
			}
		}
	}

	std::fill_n( slots + slotCount, MaxResultSlots, 0 );
	NativeFrame frame = { slots, slots + slotCount, slotCount, 0 };

	// A read of a disabled control that has a device binding is answered from the devices alone, so that one press is
	// not also reported by the title's own action on another frame.
	const bool fromDevices = controlSlot >= 0 && m_devices.Answer( mapping.hashV, control, Script::Current(), slots[slotCount] );
	if ( !fromDevices ) {
		VehicleSearch::Invoke( mapping.hashV, native.handler, &frame );
	}

	// A control read also asks the control's other actions, until one answers differently from an idle control.
	if ( !fromDevices && controlSlot >= 0 && std::ranges::find( ControlReadNatives, mapping.hashVI ) != std::end( ControlReadNatives ) ) {

		const uint64_t idle = mapping.hashVI == ControlReleasedNative ? 1 : 0;
		const ControlAlternate * const end = g_controlAlternates + g_controlAlternateCount;
		const ControlAlternate * alternate = std::lower_bound( g_controlAlternates, end, control, []( const ControlAlternate & entry, uint32_t value ) { return entry.control < value; } );

		const ControlAlternate * const first = alternate;
		for ( ; alternate != end && alternate->control == control && ( slots[slotCount] & 0xFFFFFFFF ) == idle; ++alternate ) {
			slots[controlSlot] = WidenHash( alternate->action );
			std::fill_n( slots + slotCount, MaxResultSlots, 0 );
			frame = { slots, slots + slotCount, slotCount, 0 };
			native.handler( &frame );
		}

		// A release of one action is not a release of the control while another of its actions is still pressed.
		const NativeHandlerFunction pressed = mapping.hashVI == ControlJustReleasedNative && ( slots[slotCount] & 0xFFFFFFFF ) != 0 ? Handler( ControlPressedNative ) : nullptr;
		if ( pressed != nullptr && first != end && first->control == control ) {

			const uint32_t primary = control < static_cast<uint32_t>( g_controlActionCount ) ? g_controlActions[control] : control;
			bool held = false;
			for ( const ControlAlternate * action = nullptr; !held; ) {
				const uint32_t hash = action == nullptr ? primary : action->action;
				uint64_t probe[2 + MaxResultSlots] = { slots[0], WidenHash( hash ) };
				NativeFrame probeFrame = { probe, probe + 2, 2, 0 };
				pressed( &probeFrame );
				held = ( probe[2] & 0xFFFFFFFF ) != 0;

				action = action == nullptr ? first : action + 1;
				if ( action == end || action->control != control ) {
					break;
				}
			}

			if ( held ) {
				slots[slotCount] = 0;
			}
		}
	}

	for ( int i = 0; i < pointerCount; i++ ) {

		const Pointer & pointer = pointers[i];

		if ( pointer.kind == ArgumentKind::EntityPointer ) {
			*static_cast<int *>( pointer.target ) = GetHandle( { pointer.value[0], pointer.value[1] } );
		} else if ( pointer.kind == ArgumentKind::VectorPointer ) {
			uint64_t * vector = static_cast<uint64_t *>( pointer.target );
			vector[0] = pointer.value[0] & 0xFFFFFFFF;
			vector[1] = pointer.value[0] >> 32;
			vector[2] = pointer.value[1] & 0xFFFFFFFF;
		} else if ( pointer.kind == ArgumentKind::HeadingPointer ) {
			float heading;
			std::memcpy( &heading, pointer.value, sizeof( heading ) );
			*static_cast<float *>( pointer.target ) = HeadingDegrees( heading );
		} else {
			*static_cast<uint32_t *>( pointer.target ) = NarrowHash( pointer.value[0] );
		}
	}

	const uint64_t * const produced = slots + slotCount;
	uint64_t * const results = reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	results[1] = 0;
	results[2] = 0;

	switch ( mapping.result ) {

		case ResultKind::Raw:
			results[0] = produced[0];
			break;

		case ResultKind::Entity:
			results[0] = static_cast<uint32_t>( GetHandle( { produced[0], produced[1] } ) );
			break;

		case ResultKind::Vector:
			results[0] = produced[0] & 0xFFFFFFFF;
			results[1] = produced[0] >> 32;
			results[2] = produced[1] & 0xFFFFFFFF;
			break;

		case ResultKind::Hash:
			results[0] = NarrowHash( produced[0] );
			break;

		case ResultKind::Thousandfold:
			results[0] = ScaleFloatSlot( produced[0], 1000.0f );
			break;

		case ResultKind::Degrees:
			results[0] = ScaleFloatSlot( produced[0], DegreesPerRadian );
			break;

		case ResultKind::Heading: {
			float heading;
			std::memcpy( &heading, produced, sizeof( heading ) );
			heading = HeadingDegrees( heading );
			results[0] = 0;
			std::memcpy( results, &heading, sizeof( heading ) );
			break;
		}

		case ResultKind::DegreesVector:
			results[0] = ScaleFloatSlot( produced[0], DegreesPerRadian );
			results[1] = ScaleFloatSlot( produced[0] >> 32, DegreesPerRadian );
			results[2] = ScaleFloatSlot( produced[1], DegreesPerRadian );
			break;
	}

	return results;
}
