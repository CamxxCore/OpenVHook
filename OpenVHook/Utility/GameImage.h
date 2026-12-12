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

	// Grand Theft Auto VI is found by its GDK build sections anywhere in the address space; Grand Theft Auto V is the
	// process main module.
	GameImage TryGetGameImage();
	const GameImage & GetGameImage();

	const char * GameIdToString( GameId id );

	// Start of the game function containing an address, from the image's unwind data; 0 when no function covers it.
	uintptr_t FindFunctionStart( uintptr_t address );
}

#endif // __GAME_IMAGE_H__
