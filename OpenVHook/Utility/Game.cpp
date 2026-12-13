#include "Game.h"
#include "PEImage.h"

#include <algorithm>
#include <array>
#include <intrin.h>
#include <mutex>
#include <span>
#include <string_view>

namespace {

	using namespace Utility;

	// Everything that tells one supported title from another.
	struct GameTitle {
		GameId							id;
		const char *					name;

		// Executable names the title ships under.
		std::span<const char * const>	modules;

		// Sections that together mark the title's image when it is mapped under some other name; empty when the
		// title is only ever one of its modules.
		std::span<const char * const>	markerSections;

		// Section holding the title's code; null when the code runs from the image base for SizeOfCode bytes.
		const char *					codeSection;
	};

	const char * const ModulesVI[] = {
		"GTA6.exe",
		"GTA6_Enhanced.exe",
		"game_scarlett_master.exe",
	};

	// Sections the GDK toolchain adds to the builds of this title.
	const char * const MarkerSectionsVI[] = {
		".xbld",
		".retplne",
	};

	const char * const ModulesV[] = {
		"GTA5.exe",
		"GTA5_Enhanced.exe",
	};

	// In detection order.
	const GameTitle Titles[] = {
		{ GameId::GTAVI,	"Grand Theft Auto VI",	ModulesVI,	MarkerSectionsVI,	".text" },
		{ GameId::GTAV,		"Grand Theft Auto V",	ModulesV,	{},						nullptr },
	};
}

const char * Utility::GameIdToString( GameId id ) {

	for ( const GameTitle & title : Titles ) {
		if ( title.id == id ) {
			return title.name;
		}
	}

	return "unknown";
}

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

		for ( const GameTitle & title : Titles ) {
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

namespace {

	using Utility::GameBuild::Identity;

	// Indexed by SDK ID.
	constexpr auto Versions = [] {
		auto versions = std::to_array<Identity>( {
#define OVH_GAME_VERSION(name, build, patch, unified) { 0, build, patch, unified, #name },
#include "../../SDK/inc/gameVersions.inc"
#undef OVH_GAME_VERSION
		} );
		for ( int id = 0; id < std::ssize( versions ); ++id ) {
			versions[id].version = id;
		}
		return versions;
	}();

	struct BuildSignature {
		uint32_t	value;
		int			version;
	};

	// The dword at image base + 0x870000 of each build that it identifies on its own.
	const BuildSignature Signatures[] = {
		{ 0xE8012024,  0 }, { 0x00A29410,  1 }, { 0x7D2205FF,  2 }, { 0x00000001,  3 },
		{ 0x0001ECB9,  4 }, { 0x100FF360,  5 }, { 0x8B48FF79,  7 }, { 0xC4834800,  9 },
		{ 0x0F000001, 10 }, { 0xC86E0F66, 11 }, { 0x57085889, 12 }, { 0x28C48348, 13 },
		{ 0x4DE2E800, 14 }, { 0x8948C88B, 15 }, { 0xF4397715, 16 }, { 0x48FFF41E, 17 },
		{ 0x36CB0305, 18 }, { 0xB95A0589, 19 }, { 0x8B48C88B, 20 }, { 0xE80C75D2, 21 },
		{ 0x158B48FF, 22 }, { 0x0137978C, 23 }, { 0xB86AE800, 24 }, { 0x158B4800, 25 },
		{ 0x3B830000, 26 }, { 0x75C68441, 27 }, { 0x828B1C74, 28 }, { 0x0D8B4800, 29 },
		{ 0x3C244C10, 30 }, { 0xB2F4E30D, 31 }, { 0x3DCF2715, 32 }, { 0x5C0FF300, 33 },
		{ 0x8B4801B0, 34 }, { 0x89587500, 35 }, { 0xC4834801, 36 }, { 0xF36C5010, 37 },
		{ 0x83483024, 38 }, { 0x003B8005, 39 }, { 0x248489CF, 40 }, { 0x02C0EB25, 41 },
		{ 0x410102A4, 42 }, { 0xD0590FC5, 43 }, { 0x00A7E2B9, 44 }, { 0x8B4C0000, 45 },
		{ 0x280F3465, 46 }, { 0xFFFA3468, 47 }, { 0x48C48B48, 48 }, { 0xE8304789, 49 },
		{ 0x8B480477, 50 }, { 0xEBE06529, 51 }, { 0x0FF30440, 52 }, { 0x700F4166, 53 },
		{ 0x8B484874, 54 }, { 0x088693E8, 55 }, { 0xCB8B48D7, 56 }, { 0x89480446, 57 },
		{ 0xA0C18148, 58 }, { 0x7738432F, 59 }, { 0x3944F98B, 61 }, { 0x126AE900, 63 },
		{ 0xC1000000, 64 }, { 0x01428D41, 65 }, { 0x33450158, 66 }, { 0x0DE80000, 67 },
		{ 0x448D48CA, 68 },
	};

	// The last storefront-specific build identified by a code fingerprint.
	constexpr int LastFingerprintBuild = 2245;

	int OriginalId( uintptr_t base ) {

		const auto * words = reinterpret_cast<const uint32_t *>( base );
		const uint32_t signature = words[0x870000 / sizeof( uint32_t )];
		switch ( signature ) {
			case 0:          return words[0xB00000 / sizeof( uint32_t )] == 0x7F58E3E8 ? 60 : 62;
			case 0x89605189: return words[0x1433B08 / sizeof( uint32_t )] == 0x245C8948 ? 6 : 8;
		}
		const auto match = std::ranges::find( Signatures, signature, &BuildSignature::value );
		return match == std::end( Signatures ) ? -1 : match->version;
	}

	Identity Unlisted( int build, int patch ) {

		Identity unlisted = Utility::GameBuild::Unknown;
		unlisted.build = build;
		unlisted.patch = patch;
		return unlisted;
	}
}

Utility::GameBuild::Identity Utility::GameBuild::FromId( int version ) {

	return version >= 0 && version < std::ssize( Versions ) ? Versions[version] : Unknown;
}

Utility::GameBuild::Identity Utility::GameBuild::FromFileVersion( int build, int patch, bool steam ) {

	for ( const Identity & known : Versions ) {
		if ( known.build == build && known.patch == patch &&
			( known.unified || std::string_view( known.name ).ends_with( "_STEAM" ) == steam ) ) {
			return known;
		}
	}

	return Unlisted( build, patch );
}

Utility::GameBuild::Identity Utility::GameBuild::Detect( uintptr_t imageBase ) {

	const FileVersion file = PEImage( imageBase ).GetFileVersion();
	const bool versioned = file.major == 1 && file.minor == 0;
	if ( versioned && file.build > LastFingerprintBuild ) {
		// The Steam release is the one that carries the Steam client library.
		return FromFileVersion( file.build, file.patch, GetModuleHandleA( "steam_api64.dll" ) != nullptr );
	}

	const Identity fingerprinted = FromId( OriginalId( imageBase ) );
	return fingerprinted.version == Unknown.version && versioned ? Unlisted( file.build, file.patch ) : fingerprinted;
}

static Utility::ThreadLocalStorage::Accessor g_tlsArrayAccessor;

void Utility::ThreadLocalStorage::SetAccessor( Accessor accessor ) {

	g_tlsArrayAccessor = accessor;
}

bool Utility::ThreadLocalStorage::HasAccessor() {

	return g_tlsArrayAccessor != nullptr;
}

Utility::ThreadLocalStorage::Accessor Utility::ThreadLocalStorage::GetAccessor() {

	return g_tlsArrayAccessor;
}

char * Utility::ThreadLocalStorage::GetModuleBlock() {

	char ** tlsArray = g_tlsArrayAccessor ? g_tlsArrayAccessor() : reinterpret_cast<char **>( __readgsqword( 0x58 ) );
	return tlsArray[0];
}
