#pragma once

#include "..\OpenVHook.h"

namespace Utility {

	std::string	GetFilename(std::string filename);
	std::string	GetFilenameWithoutExtension(std::string filename);

	// Both are fixed for the life of the process and worked out once.
	const std::string &	GetRunningExecutableFolder();
	const std::string &	GetOurModuleFolder();
	std::string	GetModuleName( const HMODULE module );
	std::string	GetModuleFullName(const HMODULE module);
	std::string	GetModuleNameWithoutExtension( const HMODULE module );

	struct FileVersion {
		uint16_t major, minor, build, patch;
	};

	FileVersion ReadFileVersion( uintptr_t imageBase );

	void		SetOurModuleHandle( const HMODULE module );
	HMODULE		GetOurModuleHandle();

	std::wstring Utf8ToWide(const std::string& string);
	std::string  WideToUtf8(const std::wstring& wstring);

	/* General Misc */
	template <typename T>
	inline void SafeRelease(T *&p)
	{
		if (nullptr != p)
		{
			p->Release();
			p = nullptr;
		}
	}
}
