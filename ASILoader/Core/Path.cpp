#include "Path.h"

#include <Strsafe.h>

using ASILoader::Path;

namespace {

bool IsSeparator( wchar_t character ) {
	return character == L'\\' || character == L'/';
}

bool Fits( DWORD length ) {
	return length != 0 && length < Path::Capacity;
}

}

Path Path::OfModule( HMODULE module ) {
	Path path;
	return Fits( GetModuleFileNameW( module, path.m_text, Capacity ) ) ? path : Path();
}

Path Path::SystemDirectory() {
	Path path;
	return Fits( GetSystemDirectoryW( path.m_text, Capacity ) ) ? path : Path();
}

Path Path::FromEnvironment( const wchar_t* variable ) {
	wchar_t value[Capacity] = {};
	if ( !Fits( GetEnvironmentVariableW( variable, value, Capacity ) ) ) {
		return Path();
	}

	Path path;
	DWORD length = GetFullPathNameW( value, Capacity, path.m_text, nullptr );
	if ( !Fits( length ) ) {
		return Path();
	}

	// Anything longer than a drive root ("C:\") loses its trailing separators.
	while ( length > 3 && IsSeparator( path.m_text[length - 1] ) ) {
		path.m_text[--length] = L'\0';
	}

	return path;
}

Path Path::Parent() const {
	Path parent = *this;
	wchar_t* lastSeparator = nullptr;
	for ( wchar_t* cursor = parent.m_text; *cursor != L'\0'; ++cursor ) {
		if ( IsSeparator( *cursor ) ) {
			lastSeparator = cursor;
		}
	}

	if ( lastSeparator == nullptr ) {
		return Path();
	}

	*lastSeparator = L'\0';
	return parent;
}

Path Path::operator/( const wchar_t* part ) const {
	Path joined;
	if ( IsEmpty() || FAILED( StringCchPrintfW( joined.m_text, Capacity, L"%s\\%s", m_text, part ) ) ) {
		return Path();
	}

	return joined;
}

bool Path::IsFile() const {
	const DWORD attributes = GetFileAttributesW( m_text );
	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY ) == 0;
}

bool ASILoader::operator==( const Path& left, const Path& right ) {
	return CompareStringOrdinal( left.m_text, -1, right.m_text, -1, TRUE ) == CSTR_EQUAL;
}
