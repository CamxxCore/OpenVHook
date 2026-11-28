#ifndef __HOOKING_H__
#define __HOOKING_H__

#include "..\OpenVHook.h"

namespace Utility {

	// Hooks are created disabled and take effect together on ApplyHooks.
	bool CreateHook( void * target, void * detour, void ** original );
	bool ApplyHooks();

	// The function pointer holds the target on entry and the trampoline on success.
	template<typename T>
	bool CreateHook( T & function, T detour ) {

		return CreateHook( reinterpret_cast<void *>( function ), reinterpret_cast<void *>( detour ), reinterpret_cast<void **>( &function ) );
	}
}

#endif // __HOOKING_H__
