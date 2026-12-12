#include "GameTitle.h"

namespace {

	using namespace Utility;

	const char * const gtaVIModules[] = {
		"GTA6.exe",
		"GTA6_Enhanced.exe",
		"game_scarlett_master.exe",
	};

	// Sections the GDK toolchain adds to the builds of this title.
	const char * const gtaVIMarkerSections[] = {
		".xbld",
		".retplne",
	};

	const char * const gtaVModules[] = {
		"GTA5.exe",
		"GTA5_Enhanced.exe",
	};

	const GameTitle titles[] = {
		{ GameId::GTAVI,	"Grand Theft Auto VI",	gtaVIModules,	gtaVIMarkerSections,	".text" },
		{ GameId::GTAV,		"Grand Theft Auto V",	gtaVModules,	{},						nullptr },
	};
}

std::span<const Utility::GameTitle> Utility::GetGameTitles() {

	return titles;
}

const char * Utility::GameIdToString( GameId id ) {

	for ( const GameTitle & title : titles ) {
		if ( title.id == id ) {
			return title.name;
		}
	}

	return "unknown";
}
