#ifndef __PE_IMAGE__
#define __PE_IMAGE__

#include "..\OpenVHook.h"

#include <span>

namespace Utility {

	// Read-only view of a PE32+ image mapped into this process. A view of anything else is invalid and finds nothing.
	class PEImage {
	public:

		PEImage() = default;

		// readableSize bounds how far the headers may be read from base.
		explicit PEImage( uintptr_t base, size_t readableSize = SIZE_MAX );

		bool							IsValid() const { return ntHeaders != nullptr; }
		uintptr_t						Base() const { return base; }
		uint32_t						SizeOfCode() const;

		const IMAGE_SECTION_HEADER *	FindSection( const char * name ) const;
		bool							HasSections( std::span<const char * const> names ) const;

		// Start of the function containing an address, from the unwind data; 0 when no function covers it.
		uintptr_t						FindFunctionStart( uintptr_t address ) const;

	private:

		uintptr_t						base = 0;
		const IMAGE_NT_HEADERS64 *		ntHeaders = nullptr;
	};
}

#endif // __PE_IMAGE__
