#include "GameTitle.h"

namespace {

	using namespace Utility;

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

	const GameTitle Titles[] = {
		{ GameId::GTAVI,	"Grand Theft Auto VI",	ModulesVI,	MarkerSectionsVI,	".text" },
		{ GameId::GTAV,		"Grand Theft Auto V",	ModulesV,	{},						nullptr },
	};
}

std::span<const Utility::GameTitle> Utility::GetGameTitles() {

	return Titles;
}

const char * Utility::GameIdToString( GameId id ) {

	for ( const GameTitle & title : Titles ) {
		if ( title.id == id ) {
			return title.name;
		}
	}

	return "unknown";
}
