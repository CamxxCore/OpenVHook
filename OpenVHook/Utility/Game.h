#pragma once

#include "..\OpenVHook.h"

// Which title is running, where its image lies in memory, which build it is, and its thread-local storage.
namespace Utility {

	enum class GameId {
		Unknown,
		GTAV,
		GTAVI,
	};

	const char * GameIdToString( GameId id );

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

	namespace GameBuild {

		// One entry of the SDK's eGameVersion. Storefronts can share a file version but have separate SDK IDs; a
		// unified entry is the only one for its file version. A build the SDK does not list has Unknown's version
		// and name with its own build and patch, which still select the native revision.
		struct Identity {
			int				version;
			int				build;
			int				patch;
			bool			unified;
			const char *	name;
		};

		inline constexpr Identity Unknown{ -1, 0, 0, false, "VER_UNK" };

		Identity Detect( uintptr_t imageBase );

		// steam picks between the entries of a file version that the storefronts do not share.
		Identity FromFileVersion( int build, int patch, bool steam );
		Identity FromId( int version );
	}

	// The game module's static TLS block for the calling thread, read through the title's TLS accessor function when
	// it uses one instead of gs:[58h].
	class ThreadLocalStorage {
	public:

		typedef char ** ( *Accessor )( );

		static void		SetAccessor( Accessor accessor );
		static bool		HasAccessor();
		static Accessor	GetAccessor();
		static char *	GetModuleBlock();

		template<typename T>
		static T & Get( uint32_t offset ) {

			return *reinterpret_cast<T *>( GetModuleBlock() + offset );
		}
	};
}
