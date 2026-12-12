#ifndef __PATTERN_H__
#define __PATTERN_H__

#include "..\OpenVHook.h"
#include "GameImage.h"
#include "Log.h"

// from boost someplace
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

	class executable_meta {
	private:

		uintptr_t	m_begin;
		uintptr_t	m_scanBegin;
		uintptr_t	m_end;

	public:

		executable_meta()
			: m_begin( 0 ), m_scanBegin( 0 ), m_end( 0 ) {
		}

		void EnsureInit();

		inline uintptr_t begin() { return m_begin; }
		inline uintptr_t scanBegin() { return m_scanBegin; }
		inline uintptr_t end() { return m_end; }
	};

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

		// Target of the rel32 operand at offset, for instructions that end with that operand (call, jmp, rip-relative loads).
		template<typename T>
		T * resolve( int offset ) {

			int32_t * relative = get<int32_t>( offset );
			if ( relative == nullptr ) {
				return nullptr;
			}

			return reinterpret_cast<T *>( reinterpret_cast<char *>( relative + 1 ) + *relative );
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

	// Target of the rel32 operand at operandOffset in the only match of a signature, moved on by trailingBytes when the
	// instruction continues past the operand. Logs and returns null when the title lacks the signature.
	template<typename T>
	T * LocateOperand( const char * name, const std::string & signature, int operandOffset, int trailingBytes = 0 ) {

		char * target = pattern( signature ).count( 1 ).get( 0 ).resolve<char>( operandOffset );
		if ( target == nullptr ) {
			LOG_ERROR( "Unable to find %s", name );
			return nullptr;
		}

		target += trailingBytes;
		LOG_DEBUG( "%s\t 0x%p (0x%.8X)", name, target, static_cast<uint32_t>( reinterpret_cast<uintptr_t>( target ) - GetGameImage().base ) );
		return reinterpret_cast<T *>( target );
	}
}

#endif // __PATTERN_H__