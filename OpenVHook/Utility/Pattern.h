#pragma once

#include "..\OpenVHook.h"
#include "Game.h"
#include "Log.h"

// FNV-1
template <uint64_t FnvPrime, uint64_t OffsetBasis>
struct basic_fnv_1 {

	uint64_t operator()( std::string const& text ) const {

		uint64_t hash = OffsetBasis;
		for ( std::string::const_iterator it = text.begin(), end = text.end(); it != end; ++it ) {

			hash *= FnvPrime;
			hash ^= *it;
		}

		return hash;
	}
};

const uint64_t fnv_prime = 1099511628211u;
const uint64_t fnv_offset_basis = 14695981039346656037u;

typedef basic_fnv_1<fnv_prime, fnv_offset_basis> fnv_1;

namespace Utility {

	void TransformPattern( const std::string & pattern, std::string & data, std::string & mask );

	class pattern_match {
	private:

		void * m_pointer;

	public:

		inline pattern_match( void * pointer ) {

			m_pointer = pointer;
		}

		template<typename T>
		T * get( int offset ) {

			if ( m_pointer == nullptr ) {
				return nullptr;
			}

			char * ptr = reinterpret_cast<char*>( m_pointer );
			return reinterpret_cast<T*>( ptr + offset );
		}

		template<typename T>
		T * get() {

			return get<T>( 0 );
		}
	};

	typedef std::vector<pattern_match> matchVec;

	class pattern {
	private:

		std::string			m_bytes;
		std::string			m_mask;

		uint64_t			m_hash;

		size_t				m_size;

		matchVec			m_matches;

		bool				m_matched;

	private:

		void Initialize( const char* pattern, size_t length );

		bool ConsiderMatch( uintptr_t offset );

		void EnsureMatches( int maxCount );

	public:

		template<size_t Len>
		pattern( const char( &pattern )[Len] ) {

			Initialize( pattern, Len );
		}

		explicit pattern( const std::string & text ) {

			Initialize( text.c_str(), text.size() + 1 );
		}

		inline pattern & count( int expected ) {

			if ( !m_matched ) {
				EnsureMatches( expected );
			}

			return *this;
		}

		inline size_t size() {

			if ( !m_matched ) {
				EnsureMatches( INT_MAX );
			}

			return m_matches.size();
		}

		inline pattern_match & get( int index ) {

			if ( !m_matched ) {
				EnsureMatches( INT_MAX );
			}

			if ( m_matches.size() == 0 ) {

				m_matches.push_back( pattern_match( nullptr ) );
				return m_matches[0];
			}

			return m_matches[index];
		}

	public:
		// define a hint
		static void hint( uint64_t hash, uintptr_t address );
	};

	// Every lookup into the title's code goes through the functions below.

	// Target of the rel32 operand at this address, for instructions that end with that operand (call, jmp,
	// rip-relative loads).
	template<typename T>
	T * FollowOperand( const void * operand ) {

		const int32_t * relative = static_cast<const int32_t *>( operand );
		return reinterpret_cast<T *>( reinterpret_cast<uintptr_t>( relative + 1 ) + *relative );
	}

	// Address offset bytes into the only match of a signature; null when the title lacks the signature.
	template<typename T>
	T * FindOptionalPattern( const char * name, const std::string & signature, int offset = 0 ) {

		char * match = pattern( signature ).count( 1 ).get( 0 ).get<char>( offset );
		if ( match != nullptr ) {
			LOG_DEBUG( "%s\t 0x%p (0x%.8X)", name, match, static_cast<uint32_t>( reinterpret_cast<uintptr_t>( match ) - GetGameImage().base ) );
		}
		return reinterpret_cast<T *>( match );
	}

	// FindOptionalPattern for a signature the caller cannot do without: logs an error when the title lacks it.
	template<typename T>
	T * FindPattern( const char * name, const std::string & signature, int offset = 0 ) {

		T * match = FindOptionalPattern<T>( name, signature, offset );
		if ( match == nullptr ) {
			LOG_ERROR( "Unable to find %s", name );
		}
		return match;
	}

	// What the rel32 operand at operandOffset in the only match of a signature refers to, moved on by trailingBytes when
	// the instruction continues past the operand. Logs and returns null when the title lacks the signature.
	template<typename T>
	T * FindPatternDispl( const char * name, const std::string & signature, int operandOffset, int trailingBytes = 0 ) {

		const char * operand = FindPattern<char>( name, signature, operandOffset );
		return operand ? reinterpret_cast<T *>( FollowOperand<char>( operand ) + trailingBytes ) : nullptr;
	}

	// Every match of a signature, in address order.
	inline std::vector<uint8_t *> FindAllPatterns( const std::string & signature ) {

		pattern matches( signature );

		std::vector<uint8_t *> addresses( matches.size() );
		for ( size_t i = 0; i < addresses.size(); i++ ) {
			addresses[i] = matches.get( static_cast<int>( i ) ).get<uint8_t>();
		}
		return addresses;
	}
}
