#include "GameImage.h"

#include <algorithm>

namespace {

	bool IsReadable( const MEMORY_BASIC_INFORMATION & mbi ) {

		const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
			PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

		return mbi.State == MEM_COMMIT && ( mbi.Protect & readable ) != 0 && ( mbi.Protect & PAGE_GUARD ) == 0;
	}

	const IMAGE_NT_HEADERS64 * GetNtHeaders( uintptr_t base, size_t readableSize ) {

		auto dos = reinterpret_cast<const IMAGE_DOS_HEADER *>( base );
		if ( readableSize < sizeof( IMAGE_DOS_HEADER ) || dos->e_magic != IMAGE_DOS_SIGNATURE ) {
			return nullptr;
		}

		if ( dos->e_lfanew <= 0 || static_cast<size_t>( dos->e_lfanew ) + sizeof( IMAGE_NT_HEADERS64 ) > readableSize ) {
			return nullptr;
		}

		auto nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>( base + dos->e_lfanew );
		if ( nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ) {
			return nullptr;
		}

		return nt;
	}

	const IMAGE_SECTION_HEADER * FindSection( const IMAGE_NT_HEADERS64 * nt, const char * name ) {

		auto section = IMAGE_FIRST_SECTION( nt );
		for ( WORD i = 0; i < nt->FileHeader.NumberOfSections; i++, section++ ) {
			if ( strncmp( reinterpret_cast<const char *>( section->Name ), name, IMAGE_SIZEOF_SHORT_NAME ) == 0 ) {
				return section;
			}
		}

		return nullptr;
	}

	bool IsScarlettImage( const IMAGE_NT_HEADERS64 * nt ) {

		return FindSection( nt, ".xbld" ) != nullptr && FindSection( nt, ".retplne" ) != nullptr;
	}

	uintptr_t FindScarlettImage() {

		SYSTEM_INFO systemInfo;
		GetSystemInfo( &systemInfo );

		auto address = reinterpret_cast<uintptr_t>( systemInfo.lpMinimumApplicationAddress );
		const auto limit = reinterpret_cast<uintptr_t>( systemInfo.lpMaximumApplicationAddress );

		MEMORY_BASIC_INFORMATION mbi;
		while ( address < limit && VirtualQuery( reinterpret_cast<LPCVOID>( address ), &mbi, sizeof( mbi ) ) == sizeof( mbi ) ) {

			const auto regionBase = reinterpret_cast<uintptr_t>( mbi.BaseAddress );
			if ( mbi.BaseAddress == mbi.AllocationBase && IsReadable( mbi ) ) {
				auto nt = GetNtHeaders( regionBase, mbi.RegionSize );
				if ( nt != nullptr && IsScarlettImage( nt ) ) {
					return regionBase;
				}
			}

			address = regionBase + mbi.RegionSize;
		}

		return 0;
	}

	Utility::GameImage DetectGameImage() {

		Utility::GameImage image;

		const uintptr_t scarlettBase = FindScarlettImage();
		if ( scarlettBase != 0 ) {

			auto nt = GetNtHeaders( scarlettBase, SIZE_MAX );
			auto text = FindSection( nt, ".text" );

			image.id = Utility::GameId::GTAVI;
			image.base = scarlettBase;
			image.codeBegin = text ? scarlettBase + text->VirtualAddress : scarlettBase;
			image.codeEnd = text ? image.codeBegin + text->Misc.VirtualSize : scarlettBase + nt->OptionalHeader.SizeOfCode;
			return image;
		}

		const auto base = reinterpret_cast<uintptr_t>( GetModuleHandle( NULL ) );
		auto nt = GetNtHeaders( base, SIZE_MAX );

		image.id = Utility::GameId::GTAV;
		image.base = base;
		image.codeBegin = base;
		image.codeEnd = base + nt->OptionalHeader.SizeOfCode;
		return image;
	}
}

const Utility::GameImage & Utility::GetGameImage() {

	static const GameImage image = DetectGameImage();
	return image;
}

uintptr_t Utility::FindFunctionStart( uintptr_t address ) {

	const GameImage & image = GetGameImage();
	auto nt = GetNtHeaders( image.base, SIZE_MAX );
	const IMAGE_DATA_DIRECTORY & directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];

	auto functions = reinterpret_cast<const RUNTIME_FUNCTION *>( image.base + directory.VirtualAddress );
	auto functionsEnd = functions + directory.Size / sizeof( RUNTIME_FUNCTION );

	const DWORD rva = static_cast<DWORD>( address - image.base );
	auto next = std::upper_bound( functions, functionsEnd, rva, []( DWORD value, const RUNTIME_FUNCTION & function ) {
		return value < function.BeginAddress;
	} );

	if ( next == functions || rva >= ( next - 1 )->EndAddress ) {
		return 0;
	}
	return image.base + ( next - 1 )->BeginAddress;
}

const char * Utility::GameIdToString( GameId id ) {

	switch ( id ) {
		case GameId::GTAV:	return "Grand Theft Auto V";
		case GameId::GTAVI:	return "Grand Theft Auto VI";
		default:			return "unknown";
	}
}
