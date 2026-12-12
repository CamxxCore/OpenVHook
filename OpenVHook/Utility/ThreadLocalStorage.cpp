#include "ThreadLocalStorage.h"

#include <intrin.h>

static Utility::ThreadLocalStorage::Accessor g_tlsArrayAccessor;

void Utility::ThreadLocalStorage::SetAccessor( Accessor accessor ) {

	g_tlsArrayAccessor = accessor;
}

bool Utility::ThreadLocalStorage::HasAccessor() {

	return g_tlsArrayAccessor != nullptr;
}

char * Utility::ThreadLocalStorage::GetModuleBlock() {

	char ** tlsArray = g_tlsArrayAccessor ? g_tlsArrayAccessor() : reinterpret_cast<char **>( __readgsqword( 0x58 ) );
	return tlsArray[0];
}
