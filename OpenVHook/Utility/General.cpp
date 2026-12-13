#include "General.h"

#pragma comment(lib, "version.lib")

static HMODULE g_ourModule;

static std::string ModulePath( const HMODULE module ) {

	char fileName[MAX_PATH];
	const DWORD length = GetModuleFileNameA( module, fileName, MAX_PATH );
	return std::string( fileName, length < MAX_PATH ? length : MAX_PATH - 1 );
}

std::string Utility::GetFilename( std::string filename )
{
	size_t lastIndex = filename.find_last_of("\\") + 1;
	return filename.substr(lastIndex, filename.length() - lastIndex);
}

std::string Utility::GetFilenameWithoutExtension( std::string filename )
{
	size_t lastIndex = filename.find_last_of(".");
	if (lastIndex == -1) {
		return filename;
	}

	return filename.substr(0, lastIndex);
}

static std::string FolderOf( const std::string & path ) {

	return path.substr( 0, path.find_last_of( "\\" ) );
}

const std::string & Utility::GetRunningExecutableFolder() {

	static const std::string folder = FolderOf( ModulePath( NULL ) );
	return folder;
}

// Found from an address inside this module, so it does not depend on SetOurModuleHandle having run.
const std::string & Utility::GetOurModuleFolder() {

	static const std::string folder = [] {
		HMODULE module = NULL;
		GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>( &FolderOf ), &module );
		return FolderOf( ModulePath( module ) );
	}();
	return folder;
}

std::string Utility::GetModuleFullName(const HMODULE module) {

	return ModulePath( module );
}

std::string Utility::GetModuleName(const HMODULE module) {

	return GetFilename(GetModuleFullName(module));
}

std::string Utility::GetModuleNameWithoutExtension( const HMODULE module ) {

	const std::string fileNameWithExtension = GetModuleName(module);
	return GetFilenameWithoutExtension(fileNameWithExtension);
}

Utility::FileVersion Utility::ReadFileVersion( uintptr_t imageBase ) {

	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW( reinterpret_cast<HMODULE>( imageBase ), path, MAX_PATH );
	if ( !length || length >= MAX_PATH ) {
		return {};
	}

	const DWORD size = GetFileVersionInfoSizeW( path, nullptr );
	std::vector<BYTE> data( size );
	void * value = nullptr;
	UINT bytes = 0;
	if ( !size || !GetFileVersionInfoW( path, 0, size, data.data() ) ||
		 !VerQueryValueW( data.data(), L"\\", &value, &bytes ) || bytes < sizeof( VS_FIXEDFILEINFO ) ) {
		return {};
	}

	const auto & version = *static_cast<const VS_FIXEDFILEINFO *>( value );
	if ( version.dwSignature != VS_FFI_SIGNATURE ) {
		return {};
	}
	return { HIWORD( version.dwFileVersionMS ), LOWORD( version.dwFileVersionMS ),
			 HIWORD( version.dwFileVersionLS ), LOWORD( version.dwFileVersionLS ) };
}

void Utility::SetOurModuleHandle( const HMODULE module ) {

	g_ourModule = module;
}

HMODULE Utility::GetOurModuleHandle() {

	return g_ourModule;
}

std::wstring Utility::Utf8ToWide(const std::string& str)
{
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

std::string Utility::WideToUtf8(const std::wstring& wstr)
{
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}
