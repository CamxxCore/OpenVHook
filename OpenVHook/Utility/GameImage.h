#ifndef __GAME_IMAGE_H__
#define __GAME_IMAGE_H__

#include "..\OpenVHook.h"

namespace Utility {

	enum class GameId {
		Unknown,
		GTAV,
		GTAVI,
	};

	struct GameImage {
		uintptr_t	base = 0;
		uintptr_t	codeBegin = 0;
		uintptr_t	codeEnd = 0;
		GameId		id = GameId::Unknown;
	};

	// The Xbox Series build is mapped by a translation layer instead of being the process main module.
	const GameImage & GetGameImage();

	const char * GameIdToString( GameId id );
}

#endif // __GAME_IMAGE_H__
