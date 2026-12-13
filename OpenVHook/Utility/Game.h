#pragma once

#include "..\OpenVHook.h"

#include <span>

// Which title is running, where its image lies in memory, which build it is, and its thread-local storage.
namespace Utility {

	enum class GameId {
		Unknown,
		GTAV,
		GTAVI,
	};

	// Everything that tells one supported title from another. GameImage is where the running title lies in memory.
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
		// unified entry is the only one for its file version.
		struct Identity {
			int				version;
			int				build;
			int				patch;
			bool			unified;
			const char *	name;
		};

		inline constexpr Identity Unknown{ -1, 0, 0, false, "VER_UNK" };

		Identity Detect( uintptr_t imageBase );
		Identity FromFileVersion( int build, int patch );
		Identity FromId( int version );
	}

	// The game module's static TLS block for the calling thread, read through the title's TLS accessor function when
	// it uses one instead of gs:[58h].
	class ThreadLocalStorage {
	public:

		typedef char ** ( *Accessor )( );

		static void		SetAccessor( Accessor accessor );
		static bool		HasAccessor();
		static char *	GetModuleBlock();

		template<typename T>
		static T & Get( uint32_t offset ) {

			return *reinterpret_cast<T *>( GetModuleBlock() + offset );
		}
	};
}
