#include "PEImage.h"

namespace Utility {

	PEImage::PEImage() {

	}

	PEImage::~PEImage() {

	}

	bool PEImage::Load( const std::string & path ) {

		filePath = path;

		std::ifstream inputFile( path, std::ios::binary );
		if ( inputFile.fail() ) {
			return false;
		}
		std::vector<char> bufferTemp( ( std::istreambuf_iterator<char>( inputFile ) ), ( std::istreambuf_iterator<char>() ) );
		fileBuffer.swap( bufferTemp );

		bool parseSuccess = ParsePE();
		if ( !parseSuccess ) {
			return false;
		}

		return true;
	}

	bool PEImage::ParsePE() {

		ntHeader = nullptr;
		if ( fileBuffer.size() < sizeof( IMAGE_DOS_HEADER ) ) {
			return false;
		}

		// Get DOS header
		const IMAGE_DOS_HEADER * dosHeader = reinterpret_cast<const IMAGE_DOS_HEADER*>( fileBuffer.data() );

		// Not a valid PE
		if ( dosHeader->e_magic != IMAGE_DOS_SIGNATURE ) {
			return false;
		}

		const size_t offset = static_cast<size_t>( dosHeader->e_lfanew );
		if ( offset > fileBuffer.size() || fileBuffer.size() - offset < sizeof( IMAGE_NT_HEADERS64 ) ) {
			return false;
		}

		// Get NT header
		auto header = reinterpret_cast<const IMAGE_NT_HEADERS64*>( fileBuffer.data() + offset );
		if ( header->Signature != IMAGE_NT_SIGNATURE || header->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ) {
			return false;
		}
		ntHeader = header;

		return true;
	}

	uint64_t PEImage::GetDirectoryAddress( int index ) {

		const IMAGE_DATA_DIRECTORY * dataDirectory = ntHeader->OptionalHeader.DataDirectory;

		return RVAToVA( dataDirectory[index].VirtualAddress );
	}

	uint64_t PEImage::RVAToVA( uint32_t rva ) const {

		const IMAGE_SECTION_HEADER * sectionHeader = reinterpret_cast<const IMAGE_SECTION_HEADER*>( ntHeader + 1 );
		for ( int i = 0; i < ntHeader->FileHeader.NumberOfSections; ++i, ++sectionHeader ) {

			if ( rva >= sectionHeader->VirtualAddress && rva <= sectionHeader->VirtualAddress + sectionHeader->Misc.VirtualSize ) {

				return reinterpret_cast<uint64_t>(fileBuffer.data())+( rva - sectionHeader->VirtualAddress + sectionHeader->PointerToRawData );
			}
		}

		return 0;
	}


}
