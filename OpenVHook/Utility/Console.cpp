#include "Console.h"

namespace Utility {

	static Console g_console;

	void Console::Allocate() {

		if ( m_isAllocated ) {
			return;
		}

		AllocConsole();
		SetConsoleTitle( "OpenVHook" );

		freopen( "CONOUT$", "w", stdout );
		freopen( "CONOUT$", "w", stderr );

		m_outputHandle = GetStdHandle( STD_OUTPUT_HANDLE );

		const int width = 110;
		const int height = 30;

		// Add some more scrolling
		COORD size;
		size.X = width;
		size.Y = height * 10;
		SetConsoleScreenBufferSize( m_outputHandle, size );

		// Resize our console window
		SMALL_RECT rect;
		rect.Left = rect.Top = 0;
		rect.Right = width - 1;
		rect.Bottom = height - 1;
		SetConsoleWindowInfo( m_outputHandle, TRUE, &rect );

		m_isAllocated = true;
	}

	void Console::Deallocate() {

		if ( !m_isAllocated ) {
			return;
		}

		FreeConsole();
	}

	void Console::SetTitle( const std::string & title ) {

		SetConsoleTitle( title.c_str() );
	}

	const std::string Console::GetTitle() {

		TCHAR title[MAX_PATH];
		GetConsoleTitle( title, MAX_PATH );

		return title;
	}

	void Console::Clear() {

		system( "cls" );
	}

	void Console::SetTextColor( const int color ) {

		if ( !m_isAllocated ) {
			return;
		}

		CONSOLE_SCREEN_BUFFER_INFO screenBuffer;
		GetConsoleScreenBufferInfo( m_outputHandle, &screenBuffer );

		WORD attributes = screenBuffer.wAttributes & ~FOREGROUND_RED & ~FOREGROUND_GREEN & ~FOREGROUND_BLUE & ~FOREGROUND_INTENSITY;
		attributes |= color;

		SetConsoleTextAttribute( m_outputHandle, attributes );
	}

	void Console::SetBackgroundColor( const int color ) {

		if ( !m_isAllocated ) {
			return;
		}

		CONSOLE_SCREEN_BUFFER_INFO screenBuffer;
		GetConsoleScreenBufferInfo( m_outputHandle, &screenBuffer );

		WORD attributes = screenBuffer.wAttributes & ~BACKGROUND_RED & ~BACKGROUND_GREEN & ~BACKGROUND_BLUE & ~BACKGROUND_INTENSITY;
		attributes |= color;

		SetConsoleTextAttribute( m_outputHandle, attributes );
	}

	Console * GetConsole() {

		return &g_console;
	}
}