#pragma once

#include <stdint.h>

namespace GameBuild {

	// Storefronts can share a file version but have separate SDK IDs.
	struct Identity {
		int				version;
		int				build;
		const char *	name;
	};

	Identity Detect( uintptr_t imageBase );
	Identity FromFileVersion( int build, int patch );
	Identity FromId( int version );
}
