#include "GameBuild.h"
#include "NativeHashMap.h"

#include <algorithm>

namespace {

	// In the order of the SDK's eGameVersion.
	const char * const VersionNames[] = {
		"VER_1_0_335_2_STEAM", "VER_1_0_335_2_NOSTEAM", "VER_1_0_350_1_STEAM",
		"VER_1_0_350_2_NOSTEAM", "VER_1_0_372_2_STEAM", "VER_1_0_372_2_NOSTEAM",
		"VER_1_0_393_2_STEAM", "VER_1_0_393_2_NOSTEAM", "VER_1_0_393_4_STEAM",
		"VER_1_0_393_4_NOSTEAM", "VER_1_0_463_1_STEAM", "VER_1_0_463_1_NOSTEAM",
		"VER_1_0_505_2_STEAM", "VER_1_0_505_2_NOSTEAM", "VER_1_0_573_1_STEAM",
		"VER_1_0_573_1_NOSTEAM", "VER_1_0_617_1_STEAM", "VER_1_0_617_1_NOSTEAM",
		"VER_1_0_678_1_STEAM", "VER_1_0_678_1_NOSTEAM", "VER_1_0_757_2_STEAM",
		"VER_1_0_757_2_NOSTEAM", "VER_1_0_757_4_STEAM", "VER_1_0_757_4_NOSTEAM",
		"VER_1_0_791_2_STEAM", "VER_1_0_791_2_NOSTEAM", "VER_1_0_877_1_STEAM",
		"VER_1_0_877_1_NOSTEAM", "VER_1_0_944_2_STEAM", "VER_1_0_944_2_NOSTEAM",
		"VER_1_0_1011_1_STEAM", "VER_1_0_1011_1_NOSTEAM", "VER_1_0_1032_1_STEAM",
		"VER_1_0_1032_1_NOSTEAM", "VER_1_0_1103_2_STEAM", "VER_1_0_1103_2_NOSTEAM",
		"VER_1_0_1180_2_STEAM", "VER_1_0_1180_2_NOSTEAM", "VER_1_0_1290_1_STEAM",
		"VER_1_0_1290_1_NOSTEAM", "VER_1_0_1365_1_STEAM", "VER_1_0_1365_1_NOSTEAM",
		"VER_1_0_1493_0_STEAM", "VER_1_0_1493_0_NOSTEAM", "VER_1_0_1493_1_STEAM",
		"VER_1_0_1493_1_NOSTEAM", "VER_1_0_1604_0_STEAM", "VER_1_0_1604_0_NOSTEAM",
		"VER_1_0_1604_1_STEAM", "VER_1_0_1604_1_NOSTEAM", "VER_1_0_1737_0_STEAM",
		"VER_1_0_1737_0_NOSTEAM", "VER_1_0_1737_6_STEAM", "VER_1_0_1737_6_NOSTEAM",
		"VER_1_0_1868_0_STEAM", "VER_1_0_1868_0_NOSTEAM", "VER_1_0_1868_1_STEAM",
		"VER_1_0_1868_1_NOSTEAM", "VER_1_0_1868_4_EGS", "VER_1_0_2060_0_STEAM",
		"VER_1_0_2060_0_NOSTEAM", "VER_1_0_2060_1_STEAM", "VER_1_0_2060_1_NOSTEAM",
		"VER_1_0_2189_0_STEAM", "VER_1_0_2189_0_NOSTEAM", "VER_1_0_2215_0_STEAM",
		"VER_1_0_2215_0_NOSTEAM", "VER_1_0_2245_0_STEAM", "VER_1_0_2245_0_NOSTEAM",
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

	// Last version that reads each column of the native hash map.
	const int LastVersionOfDepth[] = {
		1, 3, 5, 9, 11, 13, 15, 17, 19, 23, 25, 27,
		29, 33, 35, 37, 39, 41, 45, 49, 53, 58, 63, 68,
	};

	uint32_t ReadDword( uintptr_t imageBase, uintptr_t offset ) {

		return *reinterpret_cast<const uint32_t *>( imageBase + offset );
	}
}

int GameBuild::Detect( uintptr_t imageBase ) {

	const uint32_t signature = ReadDword( imageBase, 0x870000 );

	// Two signatures are shared by a pair of builds, which a second dword tells apart.
	if ( signature == 0 ) {
		return ReadDword( imageBase, 0xB00000 ) == 0x7F58E3E8 ? 60 : 62;
	}
	if ( signature == 0x89605189 ) {
		return ReadDword( imageBase, 0x1433B08 ) == 0x245C8948 ? 6 : 8;
	}

	for ( const BuildSignature & build : Signatures ) {
		if ( build.value == signature ) {
			return build.version;
		}
	}

	return -1;
}

std::string GameBuild::Name( int version ) {

	if ( version < 0 || version >= static_cast<int>( std::size( VersionNames ) ) ) {
		return std::to_string( version );
	}
	return VersionNames[version];
}

int GameBuild::HashMapDepth( int version ) {

	if ( version < 0 || version > LastVersionOfDepth[std::size( LastVersionOfDepth ) - 1] ) {
		return NativeHashMapDepth - 1;
	}
	return static_cast<int>( std::lower_bound( std::begin( LastVersionOfDepth ), std::end( LastVersionOfDepth ), version ) - std::begin( LastVersionOfDepth ) );
}
