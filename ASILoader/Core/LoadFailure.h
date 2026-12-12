#pragma once

#include <Windows.h>
#include <Strsafe.h>

#include <cstring>

// Explains a failed LoadLibrary. Shared by the ASI loader and OpenVHook, so it depends on nothing but Windows.
namespace LoadFailure {

constexpr DWORD MapOnly = LOAD_LIBRARY_AS_IMAGE_RESOURCE | LOAD_LIBRARY_AS_DATAFILE;

struct MissingImport {
	char name[MAX_PATH];
	char importer[MAX_PATH];
};

// Walks the imports of an image mapped with MapOnly, and theirs, for the first DLL Windows cannot find. A module
// already in the process counts as found, as it does for the real load.
inline bool FindMissingImport( HMODULE image, const char* importer, MissingImport& missing, int depth = 4 ) {
	const BYTE* base = reinterpret_cast<const BYTE*>( reinterpret_cast<ULONG_PTR>( image ) & ~static_cast<ULONG_PTR>( 3 ) );

	__try {
		const auto* dosHeader = reinterpret_cast<const IMAGE_DOS_HEADER*>( base );
		const auto* ntHeaders = reinterpret_cast<const IMAGE_NT_HEADERS64*>( base + dosHeader->e_lfanew );
		if ( dosHeader->e_magic != IMAGE_DOS_SIGNATURE || ntHeaders->Signature != IMAGE_NT_SIGNATURE ||
			 ntHeaders->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ) {
			return false;
		}

		const DWORD imports = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
		if ( imports == 0 ) {
			return false;
		}

		for ( auto* library = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>( base + imports ); library->Name != 0; ++library ) {
			const char* name = reinterpret_cast<const char*>( base + library->Name );

			// API set names resolve inside the loader, not to files.
			if ( _strnicmp( name, "api-ms-", 7 ) == 0 || _strnicmp( name, "ext-ms-", 7 ) == 0 || GetModuleHandleA( name ) != nullptr ) {
				continue;
			}

			const HMODULE dependency = LoadLibraryExA( name, nullptr, MapOnly );
			if ( dependency == nullptr ) {
				StringCchCopyA( missing.name, ARRAYSIZE( missing.name ), name );
				StringCchCopyA( missing.importer, ARRAYSIZE( missing.importer ), importer );
				return true;
			}

			const bool found = depth > 0 && FindMissingImport( dependency, name, missing, depth - 1 );
			FreeLibrary( dependency );
			if ( found ) {
				return true;
			}
		}
	} __except ( EXCEPTION_EXECUTE_HANDLER ) {
	}

	return false;
}

// image is the file that failed to load, mapped with MapOnly, or null when it cannot be mapped.
inline void Describe( DWORD error, HMODULE image, wchar_t* text, size_t capacity ) {
	const DWORD flags = FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS | FORMAT_MESSAGE_MAX_WIDTH_MASK;
	const DWORD size = static_cast<DWORD>( capacity );
	DWORD length = FormatMessageW( flags, nullptr, error, MAKELANGID( LANG_ENGLISH, SUBLANG_ENGLISH_US ), text, size, nullptr );
	if ( length == 0 ) {
		length = FormatMessageW( flags, nullptr, error, 0, text, size, nullptr );
	}
	while ( length > 0 && text[length - 1] == L' ' ) {
		text[--length] = L'\0';
	}
	if ( length == 0 ) {
		StringCchCopyW( text, capacity, L"no description." );
	}

	// Windows reports a missing import as the module itself not being found.
	MissingImport missing = {};
	if ( error != ERROR_MOD_NOT_FOUND || image == nullptr || !FindMissingImport( image, "", missing ) ) {
		return;
	}

	wchar_t detail[2 * MAX_PATH + 64];
	if ( missing.importer[0] != '\0' ) {
		StringCchPrintfW( detail, ARRAYSIZE( detail ), L" Cannot find %hs, which %hs imports.", missing.name, missing.importer );
	} else {
		StringCchPrintfW( detail, ARRAYSIZE( detail ), L" Cannot find %hs, which it imports.", missing.name );
	}
	StringCchCatW( text, capacity, detail );
}

// The system's text for the error LoadLibrary gave for the file at path and, when an import is missing, its name.
inline void Describe( DWORD error, const wchar_t* path, wchar_t* text, size_t capacity ) {
	const HMODULE image = LoadLibraryExW( path, nullptr, MapOnly );
	Describe( error, image, text, capacity );
	if ( image != nullptr ) {
		FreeLibrary( image );
	}
}

inline void Describe( DWORD error, const char* path, wchar_t* text, size_t capacity ) {
	const HMODULE image = LoadLibraryExA( path, nullptr, MapOnly );
	Describe( error, image, text, capacity );
	if ( image != nullptr ) {
		FreeLibrary( image );
	}
}

}
