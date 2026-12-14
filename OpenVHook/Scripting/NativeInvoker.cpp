#include "NativeInvoker.h"
#include "..\Utility\Log.h"

#include <algorithm>
#include <cstring>

using namespace Utility;
using namespace rage;

namespace {

	using five::scrCommandHash;

	uint64_t ScaleFloatSlot( uint64_t slot, float factor ) {

		float value;
		std::memcpy( &value, &slot, sizeof( value ) );
		value *= factor;

		uint32_t bits;
		std::memcpy( &bits, &value, sizeof( bits ) );
		return bits;
	}

	// The generator keeps every mapping within these.
	constexpr uint32_t MaxSlots = 64;
	constexpr uint32_t MaxResultSlots = 4;
	constexpr int MaxPointers = 8;

	// VI_GET_PED_VITAL, VI_GET_PED_VITAL_MAX and VI_SET_PED_VITAL address one of a ped's six armour slots; an absent
	// slot reads -1 and ignores writes.
	constexpr uint64_t PedArmourSlotNative = 0x8A0D044446E8FB87;
	constexpr uint64_t PedArmourSlotMaxNative = 0x9B2B5774602469A3;
	constexpr uint64_t SetPedArmourSlotNative = 0xC3357AF4A6E5DEC9;
	constexpr int PedArmourSlotCount = 6;

	struct CompositeNative {
		uint64_t						hashV;
		NativeInvoker::Composite		composite;
	};

	constexpr CompositeNative g_compositeNatives[] = {
		{ 0x9483AF821605B1D8, NativeInvoker::Composite::GetPedArmour },
		{ 0xCEA04D83135264CC, NativeInvoker::Composite::SetPedArmour },
		{ 0x5BA652A0CD14DF2F, NativeInvoker::Composite::AddArmourToPed },
	};

	// The low 32 bits of the field address and key mask both halves of a value.
	uint64_t Decode( const uint64_t & value, uint32_t key ) {

		const uint32_t mask = static_cast<uint32_t>( reinterpret_cast<uintptr_t>( &value ) ) ^ key;
		return value ^ ( uint64_t( mask ) << 32 ) ^ mask;
	}

	template<typename Bucket>
	bool MatchesHead( const Bucket & bucket, size_t index ) {

		const uint32_t count = bucket.Count();
		return count && count <= std::size( bucket.handlers ) && ( bucket.Hash( 0 ) & 0xFF ) == index;
	}

	template<typename Bucket>
	five::NativeHandlerFunction Lookup( const Bucket * bucket, uint64_t hash ) {

		for ( ; bucket; bucket = bucket->Next() ) {
			const uint32_t count = bucket->Count();
			if ( count > std::size( bucket->handlers ) ) {
				return nullptr;
			}
			for ( uint32_t i = 0; i < count; ++i ) {
				if ( bucket->Hash( i ) == hash ) {
					return bucket->handlers[i];
				}
			}
		}
		return nullptr;
	}

	// The row of the native a hash names in any revision up to lastRevision; null when there is none.
	const uint64_t * FindRevisionRow( uint64_t hash, int lastRevision ) {

		if ( !hash ) {
			return nullptr;
		}

		for ( const auto & row : g_nativeRevisions ) {
			const auto end = row + lastRevision + 1;
			if ( std::find( row, end, hash ) != end ) {
				return row;
			}
		}
		return nullptr;
	}

	const NativeMapping * FindBySdkHash( uint64_t hash ) {

		const NativeMapping * const end = g_nativeMappings + g_nativeMappingCount;
		const NativeMapping * found = std::lower_bound( g_nativeMappings, end, hash, []( const NativeMapping & mapping, uint64_t value ) { return mapping.hashV < value; } );
		return found != end && found->hashV == hash ? found : nullptr;
	}

	uint64_t PackVectorXY( uint64_t x, uint64_t y ) {

		return ( x & 0xFFFFFFFF ) | ( y << 32 );
	}
}

int NativeInvoker::RevisionForBuild( int build ) {

	// Both storefronts change their hashes at the same build.
	static constexpr int firstBuild[] = {
		335, 350, 372, 393, 463, 505, 573, 617, 678, 757, 791, 877, 944, 1011,
		1103, 1180, 1290, 1365, 1493, 1604, 1737, 1868, 2060, 2189, 2372, 2545, 2802, 2944,
	};
	static_assert( std::size( firstBuild ) == NativeRevisionCount );

	const auto next = std::ranges::upper_bound( firstBuild, build );
	return next == firstBuild ? NativeRevisionCount - 1 : static_cast<int>( next - firstBuild ) - 1;
}

const scrCommandHash::EncodedBucket * scrCommandHash::EncodedBucket::Next() const {

	return reinterpret_cast<const EncodedBucket *>( Decode( next, static_cast<uint32_t>( nextKey ) ) );
}

uint32_t scrCommandHash::EncodedBucket::Count() const {

	return count ^ countKey ^ static_cast<uint32_t>( reinterpret_cast<uintptr_t>( &count ) );
}

uint64_t scrCommandHash::EncodedBucket::Hash( uint32_t index ) const {

	return Decode( hashes[index].value, hashes[index].key );
}

uint64_t NativeInvoker::TranslateHash( uint64_t hash, int revision ) {

	if ( !hash || revision < 0 || revision >= NativeRevisionCount ) {
		return 0;
	}
	if ( revision == 0 ) {
		return hash;
	}

	// An SDK can name a native by any earlier alias. Zero in the target column
	// means the native is absent in that revision.
	const uint64_t * row = FindRevisionRow( hash, revision );
	return row ? row[revision] : 0;
}

NativeInvoker::Composite NativeInvoker::FindComposite( uint64_t hash ) {

	const auto find = []( uint64_t candidate ) {

		for ( const CompositeNative & composite : g_compositeNatives ) {
			if ( composite.hashV == candidate ) {
				return composite.composite;
			}
		}
		return Composite::None;
	};

	if ( const Composite composite = find( hash ); composite != Composite::None ) {
		return composite;
	}

	// A script built against a later SDK names the native by another hash of the same row.
	if ( const uint64_t * row = FindRevisionRow( hash, NativeRevisionCount - 1 ) ) {
		for ( int i = 0; i < NativeRevisionCount; i++ ) {
			if ( const Composite composite = row[i] ? find( row[i] ) : Composite::None; composite != Composite::None ) {
				return composite;
			}
		}
	}

	return Composite::None;
}

const NativeMapping * NativeInvoker::FindMapping( uint64_t hash ) {

	if ( const NativeMapping * mapping = FindBySdkHash( hash ) ) {
		return mapping;
	}

	// A script built against a later SDK names the native by another hash of the same row.
	if ( const uint64_t * row = FindRevisionRow( hash, NativeRevisionCount - 1 ) ) {
		for ( int i = 0; i < NativeRevisionCount; i++ ) {
			if ( const NativeMapping * mapping = row[i] ? FindBySdkHash( row[i] ) : nullptr ) {
				return mapping;
			}
		}
	}

	return nullptr;
}

NativeInvoker::Layout NativeInvoker::DetectLayout( const scrCommandHash & table ) {

	// Both formats fit the count and first hash in the smaller allocation.
	// Check the occupied heads before following any link.
	bool plain = true, encoded = true;
	for ( size_t i = 0; i < std::size( table.buckets ); ++i ) {
		const void * head = table.buckets[i];
		if ( head ) {
			plain = plain && MatchesHead( *static_cast<const scrCommandHash::PlainBucket *>( head ), i );
			encoded = encoded && MatchesHead( *static_cast<const scrCommandHash::EncodedBucket *>( head ), i );
		}
	}
	if ( plain == encoded ) {
		return Layout::Unknown;
	}
	return plain ? Layout::Plain : Layout::Encoded;
}

bool NativeInvoker::Bind( const scrCommandHash & table, int revision, five::NativeHandlerFunction setVectorResults ) {

	m_bound = false;
	m_natives.clear();
	m_handlers.clear();
	m_layout = DetectLayout( table );
	m_table = &table;
	m_setVectorResults = setVectorResults;
	m_revision = revision;
	m_bound = m_layout != Layout::Unknown;
	return m_bound;
}

void NativeInvoker::Bind( HandlerMap handlers ) {

	m_bound = false;
	m_natives.clear();
	m_table = nullptr;
	m_layout = Layout::Unknown;
	m_handlers = std::move( handlers );
	m_bound = true;
}

void * NativeInvoker::FindHandler( uint64_t hash ) const {

	if ( !m_bound ) {
		return nullptr;
	}

	if ( m_table == nullptr ) {
		const auto known = m_handlers.find( hash );
		return known != m_handlers.end() ? known->second : nullptr;
	}

	hash = TranslateHash( hash, m_revision );
	if ( !hash ) {
		return nullptr;
	}

	const void * head = m_table->buckets[hash & 0xFF];
	if ( m_layout == Layout::Plain ) {
		return Lookup( static_cast<const scrCommandHash::PlainBucket *>( head ), hash );
	}
	return Lookup( static_cast<const scrCommandHash::EncodedBucket *>( head ), hash );
}

// A hash that is none of Grand Theft Auto VI's is taken for a Grand Theft Auto V native.
NativeInvoker::Native NativeInvoker::Resolve( uint64_t hash ) const {

	if ( void * handler = FindHandler( hash ) ) {
		return { handler, nullptr };
	}
	if ( m_table != nullptr ) {
		return {};
	}

	const Composite composite = FindComposite( hash );
	if ( composite != Composite::None ) {
		if ( !FindHandler( PedArmourSlotNative ) || !FindHandler( PedArmourSlotMaxNative ) || !FindHandler( SetPedArmourSlotNative ) ) {
			LOG_WARNING( "Native %llX is composed of natives this build lacks; calls return zero", hash );
			return {};
		}
		return { FindHandler( PedArmourSlotNative ), nullptr, composite };
	}

	const NativeMapping * mapping = FindMapping( hash );
	if ( mapping == nullptr ) {
		LOG_WARNING( "Native %llX is not in this build and maps to no native of it; calls return zero", hash );
		return {};
	}

	void * handler = FindHandler( mapping->hashVI );
	if ( handler == nullptr ) {
		LOG_WARNING( "Native %llX maps to %llX, which this build lacks; calls return zero", hash, mapping->hashVI );
		return {};
	}

	LOG_DEBUG( "Grand Theft Auto V native %llX is called as %llX", hash, mapping->hashVI );
	return { handler, mapping };
}

const NativeInvoker::Native * NativeInvoker::Find( uint64_t hash ) {

	if ( !m_bound ) {
		return nullptr;
	}

	auto known = m_natives.find( hash );
	if ( known == m_natives.end() ) {
		known = m_natives.emplace( hash, Resolve( hash ) ).first;
	}
	return known->second.handler ? &known->second : nullptr;
}

uint64_t * NativeInvoker::Invoke( const Native & native, NativeContext & context ) {

	if ( m_table != nullptr ) {
		reinterpret_cast<five::NativeHandlerFunction>( native.handler )( &context );
		if ( m_setVectorResults ) {
			m_setVectorResults( &context );
		}
		return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	}

	if ( native.composite != Composite::None ) {
		return InvokeComposite( native.composite, context );
	}

	const auto handler = reinterpret_cast<six::NativeHandlerFunction>( native.handler );
	if ( native.mapping != nullptr ) {
		return InvokeMapped( *native.mapping, handler, context );
	}

	auto args = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	six::NativeFrame frame = { args, args + context.GetArgumentCount(), static_cast<uint32_t>( context.GetArgumentCount() ), 0 };
	handler( &frame );
	return reinterpret_cast<uint64_t *>( frame.results );
}

int NativeInvoker::GetHandle( const EntityReference & reference ) {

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

NativeInvoker::EntityReference NativeInvoker::GetReference( int handle ) const {

	if ( handle <= 0 || static_cast<size_t>( handle ) > m_references.size() ) {
		return {};
	}
	return m_references[handle - 1];
}

NativeInvoker::EntityReference NativeInvoker::GetPlayerPed( uint64_t player ) const {

	const auto playerPed = reinterpret_cast<six::NativeHandlerFunction>( FindHandler( g_playerPedNative ) );
	if ( playerPed == nullptr ) {
		return {};
	}

	uint64_t slots[1 + MaxResultSlots] = { player };
	six::NativeFrame frame = { slots, slots + 1, 1, 0 };
	playerPed( &frame );
	return { slots[1], slots[2] };
}

uint32_t NativeInvoker::NarrowHash( uint64_t hash ) {

	const uint32_t narrow = static_cast<uint32_t>( hash );
	if ( hash >> 32 ) {
		m_wideHashes[narrow] = hash;
	}
	return narrow;
}

uint64_t NativeInvoker::WidenHash( uint32_t hash ) const {

	auto known = m_wideHashes.find( hash );
	return known != m_wideHashes.end() ? known->second : hash;
}

uint64_t * NativeInvoker::InvokeComposite( Composite composite, NativeContext & context ) {

	const uint64_t * const pushed = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const EntityReference ped = GetReference( pushedCount > 0 ? static_cast<int>( pushed[0] ) : 0 );
	const int amount = pushedCount > 1 ? static_cast<int>( pushed[1] ) : 0;

	const auto readSlot = [&]( uint64_t native, int slot ) {

		uint64_t slots[3 + MaxResultSlots] = { ped.lo, ped.hi, static_cast<uint64_t>( slot ) };
		six::NativeFrame frame = { slots, slots + 3, 3, 0 };
		reinterpret_cast<six::NativeHandlerFunction>( FindHandler( native ) )( &frame );

		float value;
		std::memcpy( &value, &slots[3], sizeof( value ) );
		return value;
	};

	const auto writeSlot = [&]( int slot, float value ) {

		uint64_t slots[4 + MaxResultSlots] = { ped.lo, ped.hi, 0, static_cast<uint64_t>( slot ) };
		std::memcpy( &slots[2], &value, sizeof( value ) );
		six::NativeFrame frame = { slots, slots + 4, 4, 0 };
		reinterpret_cast<six::NativeHandlerFunction>( FindHandler( SetPedArmourSlotNative ) )( &frame );
	};

	const auto total = [&]() {

		float sum = 0.0f;
		for ( int slot = 0; slot < PedArmourSlotCount; slot++ ) {
			sum += (std::max)( readSlot( PedArmourSlotNative, slot ), 0.0f );
		}
		return sum;
	};

	const auto spread = [&]( float remaining ) {

		for ( int slot = 0; slot < PedArmourSlotCount; slot++ ) {
			const float maximum = readSlot( PedArmourSlotMaxNative, slot );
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

		case Composite::None:
			break;
	}

	return results;
}

uint64_t * NativeInvoker::InvokeMapped( const NativeMapping & mapping, six::NativeHandlerFunction handler, NativeContext & context ) {

	uint64_t * const pushed = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	const auto argument = [=]( uint32_t index ) { return index < pushedCount ? pushed[index] : 0; };

	// A pointer argument points the native at a converted copy, which is converted back after the call.
	struct Pointer {
		ArgumentKind	kind;
		void *			target;
		uint64_t		value[2];
	};

	uint64_t slots[MaxSlots + MaxResultSlots] = {};
	uint32_t slotCount = 0;
	Pointer pointers[MaxPointers] = {};
	int pointerCount = 0;

	for ( uint32_t i = 0; i < mapping.stepCount; i++ ) {

		const uint16_t step = g_nativeMappingSteps[mapping.firstStep + i];
		const ArgumentKind kind = static_cast<ArgumentKind>( step >> 8 );
		const uint32_t index = step & 0xFF;

		switch ( kind ) {

			case ArgumentKind::Slot:
				slots[slotCount++] = argument( index );
				break;

			case ArgumentKind::Zero:
				slotCount++;
				break;

			case ArgumentKind::LowHalf:
				slots[slotCount++] = argument( index ) & 0xFFFFFFFF;
				break;

			case ArgumentKind::HighHalf:
				slots[slotCount - 1] |= argument( index ) << 32;
				break;

			case ArgumentKind::Thousandth:
				slots[slotCount++] = ScaleFloatSlot( argument( index ), 0.001f );
				break;

			case ArgumentKind::Entity: {
				const EntityReference reference = GetReference( static_cast<int>( argument( index ) ) );
				slots[slotCount++] = reference.lo;
				slots[slotCount++] = reference.hi;
				break;
			}

			case ArgumentKind::PlayerPed: {
				const EntityReference reference = GetPlayerPed( argument( index ) );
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
				const uint32_t control = static_cast<uint32_t>( argument( index ) );
				slots[slotCount++] = WidenHash( control < static_cast<uint32_t>( g_controlActionCount ) ? g_controlActions[control] : control );
				break;
			}

			case ArgumentKind::NameHash: {
				const char * const text = reinterpret_cast<const char *>( argument( index ) );
				uint32_t hash = 0;
				for ( const char * c = text; text != nullptr && *c; ++c ) {
					hash += static_cast<uint8_t>( *c >= 'A' && *c <= 'Z' ? *c + 32 : *c );
					hash += hash << 10;
					hash ^= hash >> 6;
				}
				hash += hash << 3;
				hash ^= hash >> 11;
				hash += hash << 15;
				slots[slotCount++] = WidenHash( hash );
				break;
			}

			case ArgumentKind::EntityPointer:
			case ArgumentKind::VectorPointer:
			case ArgumentKind::HashPointer: {

				void * const target = reinterpret_cast<void *>( argument( index ) );
				if ( target == nullptr ) {
					slotCount++;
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
				} else {
					pointer.value[0] = WidenHash( *static_cast<uint32_t *>( target ) );
				}

				slots[slotCount++] = reinterpret_cast<uint64_t>( pointer.value );
				break;
			}
		}
	}

	six::NativeFrame frame = { slots, slots + slotCount, slotCount, 0 };
	handler( &frame );

	for ( int i = 0; i < pointerCount; i++ ) {

		const Pointer & pointer = pointers[i];

		if ( pointer.kind == ArgumentKind::EntityPointer ) {
			*static_cast<int *>( pointer.target ) = GetHandle( { pointer.value[0], pointer.value[1] } );
		} else if ( pointer.kind == ArgumentKind::VectorPointer ) {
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
	}

	return results;
}
