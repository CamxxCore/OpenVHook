#pragma once

#include "Path.h"

namespace ASILoader::Log {

void Open( const Path& file );
void Write( _Printf_format_string_ const wchar_t* format, ... );

}
