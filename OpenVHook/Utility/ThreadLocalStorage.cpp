#include "ThreadLocalStorage.h"

#include <intrin.h>

static Utility::ThreadLocalStorage::Accessor tlsArrayAccessor;

void Utility::ThreadLocalStorage::SetAccessor( Accessor accessor ) {

	tlsArrayAccessor = accessor;
}

bool Utility::ThreadLocalStorage::HasAccessor() {

	return tlsArrayAccessor != nullptr;
}

char * Utility::ThreadLocalStorage::GetModuleBlock() {

	char ** tlsArray = tlsArrayAccessor ? tlsArrayAccessor() : reinterpret_cast<char **>( __readgsqword( 0x58 ) );
	return tlsArray[0];
}
