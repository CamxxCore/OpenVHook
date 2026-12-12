#include "Log.h"

#include <Strsafe.h>

#include <cstdarg>

namespace {

HANDLE g_file = INVALID_HANDLE_VALUE;

}

void ASILoader::Log::Open( const Path& file ) {
	g_file = CreateFileW(
		file.Text(),
		FILE_APPEND_DATA,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		nullptr,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		nullptr );
}

void ASILoader::Log::Write( const wchar_t* format, ... ) {
	wchar_t message[2048];
	va_list arguments;
	va_start( arguments, format );
	StringCchVPrintfW( message, ARRAYSIZE( message ) - 1, format, arguments );
	va_end( arguments );
	StringCchCatW( message, ARRAYSIZE( message ), L"\n" );
	OutputDebugStringW( message );

	if ( g_file == INVALID_HANDLE_VALUE ) {
		return;
	}

	char encoded[ARRAYSIZE( message ) * 3];
	const int length = WideCharToMultiByte(
		CP_UTF8, 0, message, -1, encoded, static_cast<int>( sizeof( encoded ) ), nullptr, nullptr );
	if ( length > 1 ) {
		DWORD bytesWritten = 0;
		WriteFile( g_file, encoded, static_cast<DWORD>( length - 1 ), &bytesWritten, nullptr );
	}
}
