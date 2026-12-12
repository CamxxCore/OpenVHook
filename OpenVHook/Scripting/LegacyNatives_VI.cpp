#include "LegacyNatives_VI.h"
#include "NativeHashMap.h"

using namespace rage::six;

namespace {

	// The generator keeps every table entry within these.
	constexpr uint32_t MaxSlots = 64;
	constexpr uint32_t MaxResultSlots = 4;
	constexpr int MaxPointers = 8;

	const LegacyNative * FindBySdkHash( uint64_t hash ) {

		const LegacyNative * const end = g_legacyNatives + g_legacyNativeCount;
		const LegacyNative * found = std::lower_bound( g_legacyNatives, end, hash, []( const LegacyNative & native, uint64_t value ) { return native.hashV < value; } );
		return found != end && found->hashV == hash ? found : nullptr;
	}

	uint64_t PackVectorXY( uint64_t x, uint64_t y ) {

		return ( x & 0xFFFFFFFF ) | ( y << 32 );
	}
}

const LegacyNative * LegacyNatives_VI::Find( uint64_t hash ) {

	if ( const LegacyNative * native = FindBySdkHash( hash ) ) {
		return native;
	}

	// A script built against a later SDK names the native by another hash of the same row.
	for ( int i = 0; i < NativeHashMapCount; i++ ) {

		const uint64_t * row = g_nativeHashMap[i];
		if ( std::find( row, row + NativeHashMapDepth, hash ) == row + NativeHashMapDepth ) {
			continue;
		}

		for ( int j = 0; j < NativeHashMapDepth; j++ ) {
			if ( const LegacyNative * native = row[j] ? FindBySdkHash( row[j] ) : nullptr ) {
				return native;
			}
		}
		return nullptr;
	}

	return nullptr;
}

int LegacyNatives_VI::GetHandle( const EntityReference & reference ) {

	if ( reference.lo == 0 && reference.hi == 0 ) {
		return 0;
	}

	auto known = m_handles.find( { reference.lo, reference.hi } );
	if ( known != m_handles.end() ) {
		return known->second;
	}

	m_references.push_back( reference );
	const int handle = static_cast<int>( m_references.size() );
	m_handles.emplace( std::make_pair( reference.lo, reference.hi ), handle );
	return handle;
}

LegacyNatives_VI::EntityReference LegacyNatives_VI::GetReference( int handle ) const {

	if ( handle <= 0 || static_cast<size_t>( handle ) > m_references.size() ) {
		return {};
	}
	return m_references[handle - 1];
}

LegacyNatives_VI::EntityReference LegacyNatives_VI::GetPlayerPed( uint64_t player ) const {

	if ( m_playerPedNative == nullptr ) {
		return {};
	}

	uint64_t slots[1 + MaxResultSlots] = { player };
	NativeFrame frame = { slots, slots + 1, 1, 0 };
	m_playerPedNative( &frame );
	return { slots[1], slots[2] };
}

uint32_t LegacyNatives_VI::NarrowHash( uint64_t hash ) {

	const uint32_t narrow = static_cast<uint32_t>( hash );
	if ( hash >> 32 ) {
		m_wideHashes[narrow] = hash;
	}
	return narrow;
}

uint64_t LegacyNatives_VI::WidenHash( uint32_t hash ) const {

	auto known = m_wideHashes.find( hash );
	return known != m_wideHashes.end() ? known->second : hash;
}

uint64_t * LegacyNatives_VI::Invoke( const LegacyNative & native, NativeHandlerFunction handler, NativeContext & context ) {

	uint64_t * const pushed = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const auto argument = [=]( uint32_t index ) { return index < pushedCount ? pushed[index] : 0; };

	// A pointer argument points the native at a converted copy, which is converted back after the call.
	struct Pointer {
		LegacyStep	kind;
		void *		target;
		uint64_t	value[2];
	};

	uint64_t slots[MaxSlots + MaxResultSlots] = {};
	uint32_t slotCount = 0;
	Pointer pointers[MaxPointers] = {};
	int pointerCount = 0;

	for ( uint32_t i = 0; i < native.stepCount; i++ ) {

		const uint16_t step = g_legacyNativeSteps[native.firstStep + i];
		const LegacyStep kind = static_cast<LegacyStep>( step >> 8 );
		const uint32_t index = step & 0xFF;

		switch ( kind ) {

			case LegacyStep::Slot:
				slots[slotCount++] = argument( index );
				break;

			case LegacyStep::Zero:
				slotCount++;
				break;

			case LegacyStep::LowHalf:
				slots[slotCount++] = argument( index ) & 0xFFFFFFFF;
				break;

			case LegacyStep::HighHalf:
				slots[slotCount - 1] |= argument( index ) << 32;
				break;

			case LegacyStep::Entity: {
				const EntityReference reference = GetReference( static_cast<int>( argument( index ) ) );
				slots[slotCount++] = reference.lo;
				slots[slotCount++] = reference.hi;
				break;
			}

			case LegacyStep::PlayerPed: {
				const EntityReference reference = GetPlayerPed( argument( index ) );
				slots[slotCount++] = reference.lo;
				slots[slotCount++] = reference.hi;
				break;
			}

			case LegacyStep::Vector:
				slots[slotCount++] = PackVectorXY( argument( index ), argument( index + 1 ) );
				slots[slotCount++] = argument( index + 2 ) & 0xFFFFFFFF;
				break;

			case LegacyStep::Hash:
				slots[slotCount++] = WidenHash( static_cast<uint32_t>( argument( index ) ) );
				break;

			case LegacyStep::EntityPointer:
			case LegacyStep::VectorPointer:
			case LegacyStep::HashPointer: {

				void * const target = reinterpret_cast<void *>( argument( index ) );
				if ( target == nullptr ) {
					slotCount++;
					break;
				}

				Pointer & pointer = pointers[pointerCount++];
				pointer.kind = kind;
				pointer.target = target;

				if ( kind == LegacyStep::EntityPointer ) {
					const EntityReference reference = GetReference( *static_cast<int *>( target ) );
					pointer.value[0] = reference.lo;
					pointer.value[1] = reference.hi;
				} else if ( kind == LegacyStep::VectorPointer ) {
					const uint64_t * vector = static_cast<uint64_t *>( target );
					pointer.value[0] = PackVectorXY( vector[0], vector[1] );
					pointer.value[1] = vector[2] & 0xFFFFFFFF;
				} else {
					pointer.value[0] = WidenHash( *static_cast<uint32_t *>( target ) );
				}

				slots[slotCount++] = reinterpret_cast<uint64_t>( pointer.value );
				break;
			}
		}
	}

	NativeFrame frame = { slots, slots + slotCount, slotCount, 0 };
	handler( &frame );

	for ( int i = 0; i < pointerCount; i++ ) {

		const Pointer & pointer = pointers[i];

		if ( pointer.kind == LegacyStep::EntityPointer ) {
			*static_cast<int *>( pointer.target ) = GetHandle( { pointer.value[0], pointer.value[1] } );
		} else if ( pointer.kind == LegacyStep::VectorPointer ) {
			uint64_t * vector = static_cast<uint64_t *>( pointer.target );
			vector[0] = pointer.value[0] & 0xFFFFFFFF;
			vector[1] = pointer.value[0] >> 32;
			vector[2] = pointer.value[1] & 0xFFFFFFFF;
		} else {
			*static_cast<uint32_t *>( pointer.target ) = NarrowHash( pointer.value[0] );
		}
	}

	const uint64_t * const produced = slots + slotCount;
	uint64_t * const results = reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	results[1] = 0;
	results[2] = 0;

	switch ( native.result ) {

		case LegacyResult::Raw:
			results[0] = produced[0];
			break;

		case LegacyResult::Entity:
			results[0] = static_cast<uint32_t>( GetHandle( { produced[0], produced[1] } ) );
			break;

		case LegacyResult::Vector:
			results[0] = produced[0] & 0xFFFFFFFF;
			results[1] = produced[0] >> 32;
			results[2] = produced[1] & 0xFFFFFFFF;
			break;

		case LegacyResult::Hash:
			results[0] = NarrowHash( produced[0] );
			break;
	}

	return results;
}
