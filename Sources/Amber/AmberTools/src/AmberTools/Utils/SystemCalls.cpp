#include "Amberpch.h"

#include "AmberTools/Utils/SystemCalls.h"

#include <Windows.h>

#include "AmberTools/Utils/PathParser.h"

void AmberTools::Utils::SystemCalls::ShowInExplorer(const std::string& p_path)
{
	ShellExecuteA(NULL, "open", PathParser::MakeWindowsStyle(p_path).c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void AmberTools::Utils::SystemCalls::OpenFile(const std::string& p_file, const std::string& p_workingDir)
{
	ShellExecuteA(NULL, "open", PathParser::MakeWindowsStyle(p_file).c_str(), NULL,
		p_workingDir.empty() ? NULL : PathParser::MakeWindowsStyle(p_workingDir).c_str(),
		SW_SHOWNORMAL);
}

void AmberTools::Utils::SystemCalls::EditFile(const std::string& p_file)
{
	ShellExecuteW(NULL, NULL, std::wstring(p_file.begin(), p_file.end()).c_str(), NULL, NULL, SW_NORMAL);
}

void AmberTools::Utils::SystemCalls::OpenURL(const std::string& p_url)
{
	ShellExecuteA(0, 0, p_url.c_str(), 0, 0, SW_SHOW);
}
