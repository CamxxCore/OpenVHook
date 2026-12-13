#pragma once

#include "..\OpenVHook.h"

#include <span>

namespace Utility {

	struct FileVersion {
		uint16_t major, minor, build, patch;
	};

	// Read-only view of a PE32+ image mapped into this process. A view of anything else is invalid and finds nothing.
	class PEImage {
	public:

		PEImage() = default;

		// readableSize bounds how far the headers may be read from base.
		explicit PEImage( uintptr_t base, size_t readableSize = SIZE_MAX );

		bool							IsValid() const { return m_ntHeaders != nullptr; }
		uintptr_t						Base() const { return m_base; }
		uint32_t						SizeOfCode() const;
		uint32_t						SizeOfImage() const;

		const IMAGE_SECTION_HEADER *	FindSection( const char * name ) const;
		bool							HasSections( std::span<const char * const> names ) const;

		// Start of the function containing an address, from the unwind data; 0 when no function covers it.
		uintptr_t						FindFunctionStart( uintptr_t address ) const;

		// Read from the version resource of the mapped image, so nothing is loaded from disk; all zero when the
		// image has none.
		FileVersion						GetFileVersion() const;

	private:

		uintptr_t						m_base = 0;
		const IMAGE_NT_HEADERS64 *		m_ntHeaders = nullptr;
	};
}
