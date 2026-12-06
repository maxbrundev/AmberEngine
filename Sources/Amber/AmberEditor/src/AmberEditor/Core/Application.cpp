#include "Amberpch.h"

#include "AmberEditor/Core/Application.h"

#include "AmberCore/SceneSystem/Scene.h"
#include "AmberCore/SceneSystem/SceneManager.h"
#include "AmberEditor/Core/EditorAction.h"
#include "AmberTools/Time/Clock.h"

AmberEditor::Core::Application::Application(const std::string& p_projectPath, const std::string& p_projectName) :
m_context(p_projectPath, p_projectName),
m_editor(m_context),
m_isRunning(true)
{
}

void AmberEditor::Core::Application::Initialize()
{
}

void AmberEditor::Core::Application::Run()
{
	AmberTools::Time::Clock clock;

	while (IsRunning())
	{
		m_editor.PreUpdate();
		m_editor.Update(clock.GetDeltaTime());
		m_editor.PostUpdate();

		clock.Update();
	}
}

bool AmberEditor::Core::Application::IsRunning() const
{
	return m_isRunning && m_context.Window->IsActive();
}
