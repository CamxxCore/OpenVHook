#include "PEImage.h"

#include <algorithm>

namespace Utility {

	PEImage::PEImage( uintptr_t imageBase, size_t readableSize ) {

		if ( imageBase == 0 || readableSize < sizeof( IMAGE_DOS_HEADER ) ) {
			return;
		}

		auto dos = reinterpret_cast<const IMAGE_DOS_HEADER *>( imageBase );
		if ( dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 ) {
			return;
		}

		const size_t headersOffset = static_cast<size_t>( dos->e_lfanew );
		if ( headersOffset + sizeof( IMAGE_NT_HEADERS64 ) > readableSize ) {
			return;
		}

		auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>( imageBase + headersOffset );
		if ( nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ) {
			return;
		}

		const size_t sectionsOffset = headersOffset + offsetof( IMAGE_NT_HEADERS64, OptionalHeader ) + nt->FileHeader.SizeOfOptionalHeader;
		if ( sectionsOffset + nt->FileHeader.NumberOfSections * sizeof( IMAGE_SECTION_HEADER ) > readableSize ) {
			return;
		}

		m_base = imageBase;
		m_ntHeaders = nt;
	}

	uint32_t PEImage::SizeOfCode() const {

		return IsValid() ? m_ntHeaders->OptionalHeader.SizeOfCode : 0;
	}

	uint32_t PEImage::SizeOfImage() const {

		return IsValid() ? m_ntHeaders->OptionalHeader.SizeOfImage : 0;
	}

	const IMAGE_SECTION_HEADER * PEImage::FindSection( const char * name ) const {

		if ( !IsValid() ) {
			return nullptr;
		}

		auto section = IMAGE_FIRST_SECTION( m_ntHeaders );
		for ( WORD i = 0; i < m_ntHeaders->FileHeader.NumberOfSections; i++, section++ ) {
			if ( strncmp( reinterpret_cast<const char *>( section->Name ), name, IMAGE_SIZEOF_SHORT_NAME ) == 0 ) {
				return section;
			}
		}

		return nullptr;
	}

	bool PEImage::HasSections( std::span<const char * const> names ) const {

		return std::all_of( names.begin(), names.end(), [this]( const char * name ) { return FindSection( name ) != nullptr; } );
	}

	uintptr_t PEImage::FindFunctionStart( uintptr_t address ) const {

		if ( !IsValid() ) {
			return 0;
		}

		const IMAGE_DATA_DIRECTORY & directory = m_ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
		if ( directory.VirtualAddress == 0 ) {
			return 0;
		}

		auto functions = reinterpret_cast<const RUNTIME_FUNCTION *>( m_base + directory.VirtualAddress );
		auto functionsEnd = functions + directory.Size / sizeof( RUNTIME_FUNCTION );

		const DWORD rva = static_cast<DWORD>( address - m_base );
		auto next = std::upper_bound( functions, functionsEnd, rva, []( DWORD value, const RUNTIME_FUNCTION & function ) {
			return value < function.BeginAddress;
		} );

		if ( next == functions || rva >= ( next - 1 )->EndAddress ) {
			return 0;
		}
		return m_base + ( next - 1 )->BeginAddress;
	}

	FileVersion PEImage::GetFileVersion() const {

		if ( !IsValid() ) {
			return {};
		}

		// Resource 1 of type 16 is VS_VERSION_INFO of RT_VERSION.
		const HMODULE module = reinterpret_cast<HMODULE>( m_base );
		const HRSRC resource = FindResourceW( module, MAKEINTRESOURCEW( 1 ), MAKEINTRESOURCEW( 16 ) );
		const HGLOBAL loaded = resource ? LoadResource( module, resource ) : nullptr;
		const void * data = loaded ? LockResource( loaded ) : nullptr;

		// The fixed file info follows three words, the key "VS_VERSION_INFO" and padding to a 32-bit boundary.
		constexpr size_t fixedInfoOffset = 40;
		if ( data == nullptr || SizeofResource( module, resource ) < fixedInfoOffset + sizeof( VS_FIXEDFILEINFO ) ) {
			return {};
		}

		VS_FIXEDFILEINFO version;
		memcpy( &version, static_cast<const uint8_t *>( data ) + fixedInfoOffset, sizeof( version ) );
		if ( version.dwSignature != VS_FFI_SIGNATURE ) {
			return {};
		}
		return { HIWORD( version.dwFileVersionMS ), LOWORD( version.dwFileVersionMS ),
				 HIWORD( version.dwFileVersionLS ), LOWORD( version.dwFileVersionLS ) };
	}
}
