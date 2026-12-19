#include "Amberpch.h"

#define _CRT_SECURE_NO_WARNINGS // Enables getenv.

#include "AmberDebug/FileHandler.h"

#include <fstream>
#include <iostream>

#include "AmberDebug/HandlerHeader.h"
#include "AmberTools/Time/Date.h"

std::string AmberDebug::FileHandler::APP_LAUNCH_DATE = AmberTools::Time::Date::GetDateAsString();
std::string const AmberDebug::FileHandler::LOG_EXTENSION = ".aelog";

std::string AmberDebug::FileHandler::LOG_FILE_PATH = std::string(getenv("APPDATA")) + std::string("\\AmberEngine\\Editor\\Log\\") + APP_LAUNCH_DATE + LOG_EXTENSION;

std::ofstream AmberDebug::FileHandler::OUTPUT_FILE;

void AmberDebug::FileHandler::Log(const LogData& p_logData)
{
	if (!OUTPUT_FILE.is_open())
	{
		std::error_code err;
		std::filesystem::create_directories(std::filesystem::path(LOG_FILE_PATH).parent_path(), err);

		OUTPUT_FILE.open(LOG_FILE_PATH, std::ios_base::app);
	}

	if (OUTPUT_FILE.is_open())
	{
		OUTPUT_FILE << GetLogHeader(p_logData.LogLevel) << p_logData.Date << " " << p_logData.Message << std::endl;
	}
	else
	{
		std::cout << "Unable to create log file" << std::endl;
	}
}

std::string& AmberDebug::FileHandler::GetLogFilePath()
{
	return LOG_FILE_PATH;
}

void AmberDebug::FileHandler::SetLogFilePath(const std::string& p_path)
{
	const size_t separatorIndex = p_path.find_last_of('/');
	const size_t fileNameIndex = separatorIndex == std::string::npos ? 0 : separatorIndex + 1;

	std::string fileName = p_path.substr(fileNameIndex);

	LOG_FILE_PATH = p_path.substr(0, fileNameIndex) + APP_LAUNCH_DATE + fileName;
}

std::string AmberDebug::FileHandler::GetLogHeader(ELogLevel p_logLevel)
{
	switch (p_logLevel)
	{
	case ELogLevel::LOG_DEFAULT: return HandlerHeader::DEFAULT_HEADER;
	case ELogLevel::LOG_INFO:    return HandlerHeader::INFO_HEADER;
	case ELogLevel::LOG_WARNING: return HandlerHeader::WARNING_HEADER;
	case ELogLevel::LOG_ERROR:   return HandlerHeader::ERROR_HEADER;
	}

	return "";
}
