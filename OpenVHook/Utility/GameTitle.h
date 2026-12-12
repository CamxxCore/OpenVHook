#ifndef __GAME_TITLE_H__
#define __GAME_TITLE_H__

#include "..\OpenVHook.h"

#include <span>

namespace Utility {

	enum class GameId {
		Unknown,
		GTAV,
		GTAVI,
	};

	// Everything that tells one supported title from another. Locating the title in memory is GameImage's job.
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

	// In detection order.
	std::span<const GameTitle> GetGameTitles();

	const char * GameIdToString( GameId id );
}

#endif // __GAME_TITLE_H__
