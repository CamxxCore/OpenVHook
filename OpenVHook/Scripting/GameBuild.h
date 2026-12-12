#ifndef __GAME_BUILD_H__
#define __GAME_BUILD_H__

#include "..\OpenVHook.h"

// Which Grand Theft Auto V build is running, as an index into the SDK's eGameVersion. The SDK has no entries for
// any other title.
namespace GameBuild {

	// -1 when the build is not recognised.
	int			Detect( uintptr_t imageBase );

	std::string	Name( int version );

	// Column of the native hash map that holds the build's hashes; the newest column for an unrecognised build.
	int			HashMapDepth( int version );
}

#endif // __GAME_BUILD_H__
