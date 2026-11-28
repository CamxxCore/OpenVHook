#include "Hooking.h"
#include "Log.h"

#include <MinHook.h>

bool Utility::CreateHook( void * target, void * detour, void ** original ) {

	static const MH_STATUS initialized = MH_Initialize();
	if ( initialized != MH_OK ) {
		LOG_ERROR( "MinHook initialization failed: %s", MH_StatusToString( initialized ) );
		return false;
	}

	MH_STATUS status = MH_CreateHook( target, detour, original );
	if ( status == MH_OK ) {
		status = MH_QueueEnableHook( target );
	}

	if ( status != MH_OK ) {
		LOG_ERROR( "Unable to hook %p: %s", target, MH_StatusToString( status ) );
		return false;
	}
	return true;
}

bool Utility::ApplyHooks() {

	const MH_STATUS status = MH_ApplyQueued();
	if ( status != MH_OK ) {
		LOG_ERROR( "Unable to enable hooks: %s", MH_StatusToString( status ) );
		return false;
	}
	return true;
}
