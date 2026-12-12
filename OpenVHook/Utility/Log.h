#pragma once

#include "..\OpenVHook.h"

#define LOG_PRINT( format, ...)	GetLog()->Write( LogType::LogTypePrint,	format, ##__VA_ARGS__ )
#define LOG_DEBUG( format, ...)	GetLog()->Write( LogType::LogTypeDebug,	format, ##__VA_ARGS__ )
#define LOG_WARNING( format, ...)	GetLog()->Write( LogType::LogTypeWarning,	format, ##__VA_ARGS__ )
#define LOG_ERROR( format, ...)	GetLog()->Write( LogType::LogTypeError,	format, ##__VA_ARGS__ )
#define LOG_FILE( format, ...)	GetLog()->Write( LogType::LogTypeFile,	format, ##__VA_ARGS__ )

namespace Utility {

	enum LogType {
		LogTypePrint,
		LogTypeDebug,
		LogTypeWarning,
		LogTypeError,
		LogTypeFile,
	};

	class Log {
	public:

		Log();
		~Log();

		void				Write( LogType logType, const char * format, ... );
				
	private:

		void				LogToFile( const char * line );

		const std::string	GetTimeFormatted() const;


		std::map<int32_t, int32_t>		m_colorByType;
		std::map<int32_t, std::string>	m_labelByType;
		bool				m_firstEntry = true;
	};

	Log *					GetLog();
}
