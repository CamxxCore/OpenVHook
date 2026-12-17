#include "Angles.h"
#include "VCompat.h"

#include <algorithm>
#include <cstring>
#include <random>

using namespace rage::six;

namespace {

	constexpr uint32_t MaxResultSlots = 4;

	// The most arguments a native composed here takes.
	constexpr uint32_t MaxArguments = 10;

	// The engine gives -1 when no node is that close.
	constexpr int NoVehicleNode = -1;

	uint64_t FloatSlot( float value ) {

		uint32_t bits;
		std::memcpy( &bits, &value, sizeof( bits ) );
		return bits;
	}

	float SlotFloat( uint64_t slot ) {

		float value;
		std::memcpy( &value, &slot, sizeof( value ) );
		return value;
	}

	std::mt19937 & Random() {

		static std::mt19937 generator( std::random_device{}() );
		return generator;
	}
}

uint64_t * VScriptCompat::InvokeWorld( Composite composite, NativeContext & context ) {

	// The results can share the arguments' storage, so the arguments are taken first.
	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	uint64_t arguments[MaxArguments] = {};
	std::copy_n( pushed, (std::min)( pushedCount, MaxArguments ), arguments );
	const auto argument = [&]( uint32_t index ) { return arguments[index]; };

	uint64_t * const results = reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	results[0] = 0;
	results[1] = 0;
	results[2] = 0;

	const uint64_t positionXY = ( argument( 0 ) & 0xFFFFFFFF ) | ( argument( 1 ) << 32 );
	const uint64_t positionZ = argument( 2 ) & 0xFFFFFFFF;

	switch ( composite ) {

		case Composite::ClosestVehicleNode:
		case Composite::ClosestVehicleNodeWithHeading: {

			// The plain native's node flags follow the position output; the other's follow its heading and lane outputs.
			const bool withHeading = composite == Composite::ClosestVehicleNodeWithHeading;
			float heading = 0.0f;
			int lanes = 0;
			// The engine counts from 1; Grand Theft Auto V takes 0 for the closest too.
			const uint64_t nth = (std::max)( static_cast<int>( argument( 3 ) ), 1 );
			uint64_t slots[6 + MaxResultSlots] = { positionXY, positionZ, nth,
				reinterpret_cast<uint64_t>( &heading ), reinterpret_cast<uint64_t>( &lanes ), argument( withHeading ? 7 : 5 ) & 0xFFFFFFFF };
			NativeFrame frame = { slots, slots + 6, 6, 0 };
			m_vehicleNodeId( &frame );

			const int node = static_cast<int>( slots[6] );
			if ( node == NoVehicleNode ) {
				break;
			}

			alignas( 16 ) float position[4] = {};
			uint64_t positionSlots[2 + MaxResultSlots] = { static_cast<uint32_t>( node ), reinterpret_cast<uint64_t>( position ) };
			NativeFrame positionFrame = { positionSlots, positionSlots + 2, 2, 0 };
			m_vehicleNodePosition( &positionFrame );

			// Scripts pass one buffer for all three outputs and read the position, so it is written last.
			if ( withHeading ) {
				if ( float * const out = reinterpret_cast<float *>( argument( 5 ) ) ) *out = HeadingDegrees( heading );
				if ( int * const out = reinterpret_cast<int *>( argument( 6 ) ) ) *out = lanes;
			}
			if ( uint64_t * const out = reinterpret_cast<uint64_t *>( argument( 4 ) ) ) {
				out[0] = FloatSlot( position[0] );
				out[1] = FloatSlot( position[1] );
				out[2] = FloatSlot( position[2] );
			}
			results[0] = 1;
			break;
		}

		case Composite::GroundZ: {

			float height = 0.0f;
			alignas( 16 ) float normal[4] = {};
			uint64_t slots[4 + MaxResultSlots] = { positionXY, positionZ, reinterpret_cast<uint64_t>( &height ), reinterpret_cast<uint64_t>( normal ) };
			NativeFrame frame = { slots, slots + 4, 4, 0 };
			m_groundZ( &frame );

			if ( ( slots[4] & 0xFF ) != 0 ) {
				if ( float * const out = reinterpret_cast<float *>( argument( 3 ) ) ) *out = height;
				results[0] = 1;
			}
			break;
		}

		case Composite::RandomInt: {

			// The end of the range is exclusive.
			const int first = static_cast<int>( argument( 0 ) );
			const int end = static_cast<int>( argument( 1 ) );
			const int value = end > first ? std::uniform_int_distribution<int>( first, end - 1 )( Random() ) : first;
			results[0] = static_cast<uint32_t>( value );
			break;
		}

		case Composite::RandomFloat: {

			const float first = SlotFloat( argument( 0 ) );
			const float end = SlotFloat( argument( 1 ) );
			results[0] = FloatSlot( end > first ? std::uniform_real_distribution<float>( first, end )( Random() ) : first );
			break;
		}

		default:
			break;
	}

	return results;
}
