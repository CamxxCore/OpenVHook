#pragma once

#include <Windows.h>

#include <cstddef>

namespace ASILoader {

// Fixed-capacity path value. An operation that fails or overflows yields an empty path,
// which every consumer treats as "not available".
class Path {
public:
	static constexpr size_t Capacity = 1024;

	static Path OfModule( HMODULE module );
	static Path SystemDirectory();
	static Path FromEnvironment( const wchar_t* variable );

	Path Parent() const;
	Path operator/( const wchar_t* part ) const;

	bool IsEmpty() const { return m_text[0] == L'\0'; }
	bool IsFile() const;
	const wchar_t* Text() const { return m_text; }

	friend bool operator==( const Path& left, const Path& right );

private:
	wchar_t m_text[Capacity] = {};
};

}
