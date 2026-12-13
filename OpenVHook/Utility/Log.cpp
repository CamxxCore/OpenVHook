#include "Log.h"
#include "General.h"

#include <time.h>
#include <fstream>
#include <mutex>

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

	static Log g_log;

	Log::Log() {

		m_colorByType[Utility::LogTypePrint] =		ConsoleForeground::White;
		m_colorByType[Utility::LogTypeDebug] =		ConsoleForeground::Gray;
		m_colorByType[Utility::LogTypeWarning] =	ConsoleForeground::Yellow;
		m_colorByType[Utility::LogTypeError] =		ConsoleForeground::Red;
		m_colorByType[Utility::LogTypeFile] =		ConsoleForeground::White;

		m_labelByType[Utility::LogTypePrint] =		"";
		m_labelByType[Utility::LogTypeDebug] =		" [Debug]";
		m_labelByType[Utility::LogTypeWarning]	=	" [Warning]";
		m_labelByType[Utility::LogTypeError] =     " [Error]";
		m_labelByType[Utility::LogTypeFile] =		"";
	}

	Log::~Log() {

	}

	void Log::Write( LogType logType, const char * format, ... ) {

		char message[2048] = { 0 };
		va_list arguments;

		va_start( arguments, format );
		vsnprintf( message, sizeof( message ), format, arguments );
		va_end( arguments );

		GetConsole()->SetTextColor( m_colorByType[logType] );

		char line[sizeof( message ) + 64] = { 0 };

#ifdef _DEBUG
		if (logType != LogTypeFile) {
			snprintf( line, sizeof( line ), "%s %s\n", GetTimeFormatted().c_str(), message );
			// Print to console
			fputs( line, stdout );
		}
#endif

#ifndef _DEBUG
		if ( logType == LogTypeDebug ) {
			return;
		}
#endif

		snprintf( line, sizeof( line ), "%s%s %s\n", GetTimeFormatted().c_str(), m_labelByType[logType].c_str(), message );
		// Write to log file
		LogToFile( line );
	}

	const std::string Log::GetTimeFormatted() const {

		struct tm timeStruct;
		time_t currTime = time( NULL );
		localtime_s( &timeStruct, &currTime );

		char line[48];
		sprintf_s( line, "[%02d:%02d:%02d]", timeStruct.tm_hour, timeStruct.tm_min, timeStruct.tm_sec );
		return line;
	}

	void Log::LogToFile( const char * line ) {

		static const std::string fileName = GetOurModuleFolder() + "\\OpenVHook.log";

		// Startup and plugin registration can append concurrently. Keep the
		// first-entry separator and the complete write under the same lock.
		static std::mutex fileMutex;
		std::lock_guard<std::mutex> guard( fileMutex );
		std::ofstream logFile;
		logFile.open( fileName, std::ios_base::app );
		if ( m_firstEntry ) {

			logFile << std::endl;
			m_firstEntry = false;
		}
		logFile << line;
	}

	Log * GetLog() {

		return &g_log;
	}
}
