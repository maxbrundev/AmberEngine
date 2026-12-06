#include "Amberpch.h"

#include <filesystem>
#include <fstream>

#include "AmberEditor/Core/Application.h"
#include "AmberEditor/Core/ProjectHub.h"
#include "AmberTools/Utils/Defines.h"
#include "AmberTools/Utils/String.h"

#undef APIENTRY
#include "Windows.h"

FORCE_DEDICATED_GPU

void UpdateWorkingDirectory(const std::string& p_executablePath)
{
	if (!IsDebuggerPresent())
	{
		std::filesystem::current_path(AmberTools::Utils::PathParser::GetContainingFolder(p_executablePath));
	}
}

int main(int argc, char** argv);
static void TryRun(const std::string& p_projectPath, const std::string& p_projectName);

#ifndef _DEBUG
INT WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, INT nCmdShow)
{
	return main(__argc, __argv);
}
#endif

int main(int argc, char** argv)
{
	UpdateWorkingDirectory(argv[0]);

	bool ready = false;
	std::string projectPath;
	std::string projectName;

	{
		AmberEditor::Core::ProjectHub hub;

		if (argc < 2)
		{
			// No project file was given as an argument, so the project hub is opened.
			std::tie(ready, projectPath, projectName) = hub.Run();
		}
		else
		{
			// A project file was given as an argument, so the project is opened directly.
			std::string projectFile = argv[1];

			if (AmberTools::Utils::PathParser::GetExtension(projectFile) == "abproject")
			{
				ready = true;
				projectPath = AmberTools::Utils::PathParser::GetContainingFolder(projectFile);
				projectName = AmberTools::Utils::PathParser::GetElementName(projectFile);
				AmberTools::Utils::String::Replace(projectName, ".abproject", "");
			}

			hub.RegisterProject(projectPath);
		}
	}

	if (ready)
	{
		TryRun(projectPath, projectName);
	}

	return EXIT_SUCCESS;
}

static void TryRun(const std::string& p_projectPath, const std::string& p_projectName)
{
	auto errorEvent = [](AmberWindowing::Context::EDeviceError, std::string p_errorMessage)
	{
		p_errorMessage = "AmberEngine requires OpenGL 4.3 or newer.\r\n" + p_errorMessage;
		MessageBox(0, p_errorMessage.c_str(), "Amber", MB_OK | MB_ICONSTOP);
	};

	std::unique_ptr<AmberEditor::Core::Application> app;

	try
	{
		uint64_t listenerId = AmberWindowing::Context::Device::ERROR_EVENT += errorEvent;
		app = std::make_unique<AmberEditor::Core::Application>(p_projectPath, p_projectName);
		AmberWindowing::Context::Device::ERROR_EVENT -= listenerId;
	}
	catch (...)
	{
	}

	if (app)
	{
		app->Initialize();
		app->Run();
	}
}
