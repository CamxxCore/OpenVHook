#include "Log.h"
#include "Path.h"
#include "PluginLoader.h"

#include <cstring>
#include <span>

extern "C" {

// Mirrors ProxyExport in Proxy.inc. symbol follows the GetProcAddress contract.
struct ProxyExport {
	FARPROC target;
	const char* symbol;
};

extern const wchar_t g_proxyName[];
extern ProxyExport g_proxyExports[];
extern ProxyExport g_proxyExportsEnd[];

volatile LONG g_pluginLoadStarted = 0;

void ASILoader_EnsureLoaded();

}

namespace {

using ASILoader::Path;
namespace Log = ASILoader::Log;

using SystemTimeQuery = VOID ( WINAPI* )( LPFILETIME );

Path g_loaderDirectory;
void** g_timeImport = nullptr;
SystemTimeQuery g_systemTimeQuery = nullptr;

bool BindProxyExports() {
	const Path systemLibrary = Path::SystemDirectory() / g_proxyName;
	const HMODULE library = LoadLibraryW( systemLibrary.Text() );
	Log::Write( L"LIB: \"%s\" => %p", systemLibrary.Text(), library );
	if ( library == nullptr ) {
		return false;
	}

	for ( ProxyExport& entry : std::span( g_proxyExports, g_proxyExportsEnd ) ) {
		const FARPROC address = GetProcAddress( library, entry.symbol );
		if ( address != nullptr ) {
			entry.target = address;
		}

		if ( IS_INTRESOURCE( entry.symbol ) ) {
			Log::Write( L"API: #%u => %p", static_cast<unsigned>( reinterpret_cast<ULONG_PTR>( entry.symbol ) ), address );
		} else {
			Log::Write( L"API: \"%hs\" => %p", entry.symbol, address );
		}
	}

	return true;
}

void** FindImport( HMODULE module, const char* name ) {
	__try {
		auto* base = reinterpret_cast<BYTE*>( module );
		const auto* dosHeader = reinterpret_cast<const IMAGE_DOS_HEADER*>( base );
		const auto* ntHeaders = reinterpret_cast<const IMAGE_NT_HEADERS*>( base + dosHeader->e_lfanew );
		const DWORD imports = ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
		if ( imports == 0 ) {
			return nullptr;
		}

		for ( auto* library = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>( base + imports ); library->Name != 0; ++library ) {
			if ( library->OriginalFirstThunk == 0 ) {
				continue;
			}

			auto* lookup = reinterpret_cast<IMAGE_THUNK_DATA*>( base + library->OriginalFirstThunk );
			auto* address = reinterpret_cast<IMAGE_THUNK_DATA*>( base + library->FirstThunk );
			for ( ; lookup->u1.AddressOfData != 0; ++lookup, ++address ) {
				if ( IMAGE_SNAP_BY_ORDINAL( lookup->u1.Ordinal ) ) {
					continue;
				}

				const auto* import = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>( base + lookup->u1.AddressOfData );
				if ( std::strcmp( import->Name, name ) == 0 ) {
					return reinterpret_cast<void**>( &address->u1.Function );
				}
			}
		}
	} __except ( EXCEPTION_EXECUTE_HANDLER ) {
	}

	return nullptr;
}

// Swaps *slot from expected to replacement; a slot someone else has since rewritten is left alone.
bool ReplaceImport( void** slot, void* expected, void* replacement ) {
	DWORD protection = 0;
	if ( !VirtualProtect( slot, sizeof( *slot ), PAGE_READWRITE, &protection ) ) {
		return false;
	}

	const bool replaced = InterlockedCompareExchangePointer( slot, replacement, expected ) == expected;
	VirtualProtect( slot, sizeof( *slot ), protection, &protection );
	return replaced;
}

VOID WINAPI LoadOnFirstTimeQuery( LPFILETIME systemTime ) {
	ASILoader_EnsureLoaded();
	g_systemTimeQuery( systemTime );
}

// The host's C runtime queries the system time while starting up, after every static import
// has initialized and outside the loader lock. The host's import points into this module from
// here on, so the module is pinned.
bool InstallLoadTrigger( HMODULE self ) {
	g_timeImport = FindImport( GetModuleHandleW( nullptr ), "GetSystemTimeAsFileTime" );
	if ( g_timeImport == nullptr ) {
		return false;
	}

	HMODULE pinned = nullptr;
	if ( !GetModuleHandleExW( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>( self ), &pinned ) ) {
		return false;
	}

	g_systemTimeQuery = static_cast<SystemTimeQuery>( *g_timeImport );
	return ReplaceImport( g_timeImport, g_systemTimeQuery, &LoadOnFirstTimeQuery );
}

void RetireLoadTrigger() {
	if ( g_systemTimeQuery != nullptr ) {
		ReplaceImport( g_timeImport, &LoadOnFirstTimeQuery, g_systemTimeQuery );
	}
}

}

extern "C" void ASILoader_EnsureLoaded() {
	if ( InterlockedCompareExchange( &g_pluginLoadStarted, 1, 0 ) == 0 ) {
		RetireLoadTrigger();
		ASILoader::PluginLoader::Load( g_loaderDirectory );
	}
}

BOOL APIENTRY DllMain( HMODULE module, DWORD reason, LPVOID ) {
	if ( reason != DLL_PROCESS_ATTACH ) {
		return TRUE;
	}

	g_loaderDirectory = Path::OfModule( module ).Parent();
	Log::Open( g_loaderDirectory / L"asiloader.log" );
	Log::Write( L"// OPENVHOOK ASI LOADER as %s (build %hs)", g_proxyName, __DATE__ );
	Log::Write( L"// Host: %s", Path::OfModule( nullptr ).Text() );
	Log::Write( L"// Loader root: %s", g_loaderDirectory.Text() );

	if ( !BindProxyExports() ) {
		Log::Write( L"FATAL: The system %s is unavailable", g_proxyName );
		return FALSE;
	}

	if ( !InstallLoadTrigger( module ) ) {
		Log::Write( L"LOADER: Host timing import unavailable; the first proxy API call starts plugin loading" );
	}

	return TRUE;
}
