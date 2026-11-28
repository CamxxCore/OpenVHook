#ifndef __THREAD_LOCAL_STORAGE_H__
#define __THREAD_LOCAL_STORAGE_H__

#include "..\OpenVHook.h"

namespace Utility {

	// The game module's static TLS block for the calling thread, read through the title's TLS accessor function when it
	// uses one instead of gs:[58h].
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

#endif // __THREAD_LOCAL_STORAGE_H__
