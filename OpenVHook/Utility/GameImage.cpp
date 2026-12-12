#include "GameImage.h"
#include "PEImage.h"

namespace {

	using namespace Utility;

	bool IsReadable( const MEMORY_BASIC_INFORMATION & mbi ) {

		const DWORD readable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
			PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

		return mbi.State == MEM_COMMIT && ( mbi.Protect & readable ) != 0 && ( mbi.Protect & PAGE_GUARD ) == 0;
	}

	// Base of the first mapped image that carries every one of the sections; 0 when there is none.
	uintptr_t FindImageWithSections( std::span<const char * const> sections ) {

		if ( sections.empty() ) {
			return 0;
		}

		SYSTEM_INFO systemInfo;
		GetSystemInfo( &systemInfo );

		auto address = reinterpret_cast<uintptr_t>( systemInfo.lpMinimumApplicationAddress );
		const auto limit = reinterpret_cast<uintptr_t>( systemInfo.lpMaximumApplicationAddress );

		MEMORY_BASIC_INFORMATION mbi;
		while ( address < limit && VirtualQuery( reinterpret_cast<LPCVOID>( address ), &mbi, sizeof( mbi ) ) == sizeof( mbi ) ) {

			const auto regionBase = reinterpret_cast<uintptr_t>( mbi.BaseAddress );
			if ( mbi.BaseAddress == mbi.AllocationBase && IsReadable( mbi ) ) {
				const PEImage candidate( regionBase, mbi.RegionSize );
				if ( candidate.IsValid() && candidate.HasSections( sections ) ) {
					return regionBase;
				}
			}

			address = regionBase + mbi.RegionSize;
		}

		return 0;
	}

	uintptr_t FindTitleImage( const GameTitle & title ) {

		const uintptr_t marked = FindImageWithSections( title.markerSections );
		if ( marked != 0 ) {
			return marked;
		}

		for ( const char * moduleName : title.modules ) {
			const auto module = reinterpret_cast<uintptr_t>( GetModuleHandleA( moduleName ) );
			if ( module != 0 ) {
				return module;
			}
		}

		return 0;
	}

	GameImage MakeGameImage( uintptr_t base, const GameTitle & title ) {

		GameImage image;

		const PEImage pe( base );
		if ( !pe.IsValid() ) {
			return image;
		}

		const IMAGE_SECTION_HEADER * code = title.codeSection ? pe.FindSection( title.codeSection ) : nullptr;
		image.id = title.id;
		image.base = base;
		image.codeBegin = code ? base + code->VirtualAddress : base;
		image.codeEnd = code ? image.codeBegin + code->Misc.VirtualSize : base + pe.SizeOfCode();
		return image;
	}

	GameImage DetectGameImage() {

		for ( const GameTitle & title : GetGameTitles() ) {
			const uintptr_t base = FindTitleImage( title );
			if ( base != 0 ) {
				return MakeGameImage( base, title );
			}
		}

		return GameImage();
	}
}

Utility::GameImage Utility::TryGetGameImage() {

	static std::mutex lock;
	static GameImage established;

	std::lock_guard<std::mutex> guard( lock );
	if ( established.id == GameId::Unknown ) {
		established = DetectGameImage();
	}
	return established;
}

const Utility::GameImage & Utility::GetGameImage() {

	static const GameImage image = [] {
		for ( ;; ) {
			const GameImage established = TryGetGameImage();
			if ( established.id != GameId::Unknown ) {
				return established;
			}

			Sleep( 100 );
		}
	}();
	return image;
}

uintptr_t Utility::FindFunctionStart( uintptr_t address ) {

	static const PEImage image( GetGameImage().base );
	return image.FindFunctionStart( address );
}
