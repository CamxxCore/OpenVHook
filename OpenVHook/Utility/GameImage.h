#pragma once

#include "..\OpenVHook.h"
#include "GameTitle.h"

namespace Utility {

	struct GameImage {
		uintptr_t	base = 0;
		uintptr_t	codeBegin = 0;
		uintptr_t	codeEnd = 0;
		GameId		id = GameId::Unknown;
	};

	// A title is found by its marker sections anywhere in the address space, then as one of its named modules. Once
	// found it is established for the life of the process. TryGetGameImage answers at once, with an unknown image
	// while no title is present yet; GetGameImage waits for one.
	GameImage TryGetGameImage();
	const GameImage & GetGameImage();

	// Start of the game function containing an address, from the image's unwind data; 0 when no function covers it.
	uintptr_t FindFunctionStart( uintptr_t address );
}
