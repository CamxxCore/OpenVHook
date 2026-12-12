#pragma once

#include "..\OpenVHook.h"

namespace ConsoleForeground {
	enum {
		Black = 0,
		DarkBlue = FOREGROUND_BLUE,
		DarkGreen = FOREGROUND_GREEN,
		DarkCyan = FOREGROUND_GREEN | FOREGROUND_BLUE,
		DarkRed = FOREGROUND_RED,
		DarkMagenta = FOREGROUND_RED | FOREGROUND_BLUE,
		DarkYellow = FOREGROUND_RED | FOREGROUND_GREEN,
		DarkGray = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
		Gray = FOREGROUND_INTENSITY,
		Blue = FOREGROUND_INTENSITY | FOREGROUND_BLUE,
		Green = FOREGROUND_INTENSITY | FOREGROUND_GREEN,
		Cyan = FOREGROUND_INTENSITY | FOREGROUND_GREEN | FOREGROUND_BLUE,
		Red = FOREGROUND_INTENSITY | FOREGROUND_RED,
		Magenta = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_BLUE,
		Yellow = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN,
		White = FOREGROUND_INTENSITY | FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE,
	};
}

namespace ConsoleBackground {
	enum {
		Black = 0,
		DarkBlue = BACKGROUND_BLUE,
		DarkGreen = BACKGROUND_GREEN,
		DarkCyan = BACKGROUND_GREEN | BACKGROUND_BLUE,
		DarkRed = BACKGROUND_RED,
		DarkMagenta = BACKGROUND_RED | BACKGROUND_BLUE,
		DarkYellow = BACKGROUND_RED | BACKGROUND_GREEN,
		DarkGray = BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE,
		Gray = BACKGROUND_INTENSITY,
		Blue = BACKGROUND_INTENSITY | BACKGROUND_BLUE,
		Green = BACKGROUND_INTENSITY | BACKGROUND_GREEN,
		Cyan = BACKGROUND_INTENSITY | BACKGROUND_GREEN | BACKGROUND_BLUE,
		Red = BACKGROUND_INTENSITY | BACKGROUND_RED,
		Magenta = BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_BLUE,
		Yellow = BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_GREEN,
		White = BACKGROUND_INTENSITY | BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE,
	};
}

namespace Utility {

	class Console {
	public:

		void				Allocate();
		void				Deallocate();

		void				SetTitle( const std::string & title );
		const std::string	GetTitle();

		void				Clear();

		void				SetTextColor( const int color );
		void				SetBackgroundColor( const int color );

		bool				IsAllocated() const { return m_isAllocated; }

	private:

		bool				m_isAllocated = false;
		HANDLE				m_outputHandle = INVALID_HANDLE_VALUE;
	};

	Console *				GetConsole();
}
