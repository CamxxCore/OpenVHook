#include "GameBuild.h"
#include "..\Utility\General.h"

namespace {

	struct Version {
		const char * name;
		int build;
		int patch;
		bool unified;
	};

	constexpr Version Versions[] = {
#define OVH_GAME_VERSION(name, build, patch, unified) { #name, build, patch, unified },
#include "../../SDK/inc/gameVersions.inc"
#undef OVH_GAME_VERSION
	};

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
}

GameBuild::Identity GameBuild::FromId( int version ) {

	if ( version < 0 || version >= std::ssize( Versions ) ) {
		return { -1, 0, "VER_UNK" };
	}
	return { version, Versions[version].build, Versions[version].name };
}

GameBuild::Identity GameBuild::FromFileVersion( int build, int patch ) {

	for ( int id = 0; id < std::ssize( Versions ); ++id ) {
		const Version & item = Versions[id];
		if ( item.unified && item.build == build && item.patch == patch ) {
			return FromId( id );
		}
	}
	return { -1, build, "VER_UNK" };
}

GameBuild::Identity GameBuild::Detect( uintptr_t imageBase ) {

	const auto file = Utility::ReadFileVersion( imageBase );
	if ( file.major == 1 && file.minor == 0 && file.build > LastFingerprintBuild ) {
		return FromFileVersion( file.build, file.patch );
	}
	return FromId( OriginalId( imageBase ) );
}
