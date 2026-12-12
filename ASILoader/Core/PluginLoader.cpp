#include "PluginLoader.h"

#include "LoadFailure.h"
#include "Log.h"

#include <cwchar>

namespace {

using ASILoader::Path;
namespace Log = ASILoader::Log;

constexpr wchar_t ScriptHookName[] = L"ScriptHookV.dll";

// Plugins sit beside ScriptHookV.dll or in one of these folders under it; OpenVHook searches the same places.
constexpr const wchar_t* PluginFolders[] = {
	L"asi",
	L"plugins",
};

constexpr const wchar_t* GameModules[] = {
	L"GTA6.exe",
	L"GTA6_Enhanced.exe",
	L"game_scarlett_master.exe",
};

// Distinct directories in priority order.
class SearchRoots {
public:
	void Add( const Path& root ) {
		if ( root.IsEmpty() || m_count == ARRAYSIZE( m_roots ) ) {
			return;
		}

		for ( const Path& known : *this ) {
			if ( known == root ) {
				return;
			}
		}

		m_roots[m_count++] = root;
	}

	const Path* begin() const { return m_roots; }
	const Path* end() const { return m_roots + m_count; }

private:
	Path m_roots[ARRAYSIZE( GameModules ) + 3];
	size_t m_count = 0;
};

SearchRoots CollectRoots( const Path& loaderDirectory ) {
	SearchRoots roots;
	roots.Add( Path::FromEnvironment( L"OPENVHOOK_ASI_DIR" ) );
	roots.Add( loaderDirectory );

	for ( const wchar_t* name : GameModules ) {
		if ( const HMODULE module = GetModuleHandleW( name ) ) {
			roots.Add( Path::OfModule( module ).Parent() );
		}
	}

	roots.Add( Path::OfModule( nullptr ).Parent() );
	return roots;
}

void LogLoadFailure( const wchar_t* fileName, const Path& file, DWORD error ) {
	wchar_t reason[1024];
	LoadFailure::Describe( error, file.Text(), reason, ARRAYSIZE( reason ) );
	Log::Write( L"     \"%s\" failed to load: error %lu, %s", fileName, error, reason );
}

HMODULE FindScriptHook( const SearchRoots& roots ) {
	if ( const HMODULE loaded = GetModuleHandleW( ScriptHookName ) ) {
		return loaded;
	}

	for ( const Path& root : roots ) {
		const Path candidate = root / ScriptHookName;
		if ( !candidate.IsFile() ) {
			continue;
		}

		Log::Write( L"LOADER: Loading \"%s\"", candidate.Text() );
		if ( const HMODULE module = LoadLibraryW( candidate.Text() ) ) {
			return module;
		}

		LogLoadFailure( ScriptHookName, candidate, GetLastError() );
	}

	return nullptr;
}

bool DelegatePluginLoading( HMODULE scriptHook ) {
	using EnsureLoaded = BOOL ( * )();
	const auto ensureLoaded = reinterpret_cast<EnsureLoaded>( GetProcAddress( scriptHook, "OpenVHook_EnsureASILoaded" ) );
	return ensureLoaded != nullptr && ensureLoaded() != FALSE;
}

// A "*.asi" search also matches longer extensions through 8.3 short names.
bool IsPlugin( const WIN32_FIND_DATAW& entry ) {
	if ( ( entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) != 0 ) {
		return false;
	}

	const wchar_t* extension = std::wcsrchr( entry.cFileName, L'.' );
	return extension != nullptr && CompareStringOrdinal( extension, -1, L".asi", -1, TRUE ) == CSTR_EQUAL;
}

void LoadPlugin( const Path& directory, const wchar_t* fileName ) {
	if ( GetModuleHandleW( fileName ) != nullptr ) {
		Log::Write( L"ASI: \"%s\" is already loaded; skipping the copy in \"%s\"", fileName, directory.Text() );
		return;
	}

	const Path plugin = directory / fileName;
	Log::Write( L"ASI: Loading \"%s\"", plugin.Text() );
	if ( const HMODULE module = LoadLibraryW( plugin.Text() ) ) {
		Log::Write( L"     \"%s\" => %p", fileName, module );
	} else {
		LogLoadFailure( fileName, plugin, GetLastError() );
	}
}

void LoadPlugins( const Path& directory ) {
	WIN32_FIND_DATAW entry = {};
	const HANDLE search = FindFirstFileW( ( directory / L"*.asi" ).Text(), &entry );
	if ( search == INVALID_HANDLE_VALUE ) {
		return;
	}

	do {
		if ( IsPlugin( entry ) ) {
			LoadPlugin( directory, entry.cFileName );
		}
	} while ( FindNextFileW( search, &entry ) );

	FindClose( search );
}

}

void ASILoader::PluginLoader::Load( const Path& loaderDirectory ) {
	const SearchRoots roots = CollectRoots( loaderDirectory );

	const HMODULE scriptHook = FindScriptHook( roots );
	if ( scriptHook != nullptr && DelegatePluginLoading( scriptHook ) ) {
		Log::Write( L"LOADER: Plugin loading delegated to %s => %p", ScriptHookName, scriptHook );
		return;
	}

	Log::Write( L"LOADER: No OpenVHook plugin owner found; loading *.asi plugins" );
	if ( roots.begin() != roots.end() ) {
		const Path& root = *roots.begin();
		Log::Write( L"LOADER: Searching \"%s\"", root.Text() );
		LoadPlugins( root );
		for ( const wchar_t* folder : PluginFolders ) {
			LoadPlugins( root / folder );
		}
	}

	Log::Write( L"LOADER: Finished loading *.asi plugins" );
}
