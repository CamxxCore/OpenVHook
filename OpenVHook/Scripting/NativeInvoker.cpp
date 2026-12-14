#include "NativeInvoker.h"

#include <algorithm>

using namespace rage;

namespace {

	using five::scrCommandHash;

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
	const uint64_t * row = ::FindRevisionRow( hash, revision );
	return row ? row[revision] : 0;
}

const uint64_t * NativeInvoker::FindRevisionRow( uint64_t hash ) {

	return ::FindRevisionRow( hash, NativeRevisionCount - 1 );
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

void NativeInvoker::SetExtension( NativeExtension * extension ) {

	m_extension = extension;
	m_natives.clear();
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

NativeInvoker::Native NativeInvoker::Resolve( uint64_t hash ) const {

	if ( void * handler = FindHandler( hash ) ) {
		return { handler, nullptr };
	}
	if ( m_extension != nullptr ) {
		void * handler = nullptr;
		const void * extended = m_extension->Resolve( hash, handler );
		return { extended ? handler : nullptr, extended };
	}
	return {};
}

const NativeInvoker::Native * NativeInvoker::Find( uint64_t hash ) {

	if ( !m_bound ) {
		return nullptr;
	}

	auto known = m_natives.find( hash );
	if ( known == m_natives.end() ) {
		known = m_natives.emplace( hash, Resolve( hash ) ).first;
	}
	return known->second.handler || known->second.extended ? &known->second : nullptr;
}

uint64_t * NativeInvoker::Invoke( const Native & native, NativeContext & context ) {

	if ( native.extended != nullptr ) {
		return m_extension->Invoke( native.extended, context );
	}

	if ( m_table != nullptr ) {
		reinterpret_cast<five::NativeHandlerFunction>( native.handler )( &context );
		if ( m_setVectorResults ) {
			m_setVectorResults( &context );
		}
		return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	}

	auto args = reinterpret_cast<uint64_t *>( context.GetArgumentPointer() );
	six::NativeFrame frame = { args, args + context.GetArgumentCount(), static_cast<uint32_t>( context.GetArgumentCount() ), 0 };
	reinterpret_cast<six::NativeHandlerFunction>( native.handler )( &frame );
	return reinterpret_cast<uint64_t *>( frame.results );
}
