#include "Amberpch.h"

#include "AmberEditor/Panels/ProfilerPanel.h"

#include "AmberDebug/Logger.h"
#include "AmberEditor/Data/EditorConstants.h"
#include "AmberUI/Widgets/CheckBox.h"
#include "AmberUI/Widgets/Separator.h"

AmberEditor::Panels::ProfilerPanel::ProfilerPanel(const std::string& p_title, bool p_opened, const AmberUI::Panels::PanelSettings& p_windowSettings, float p_frequency) :
AmberUI::Panels::APanelWindow(p_title, p_opened, p_windowSettings),
m_frequency(p_frequency)
{
	m_allowHorizontalScrollbar = true;

	CreateWidget<AmberUI::Widgets::Text>("Profiler state: ").LineBreak = false;
	CreateWidget<AmberUI::Widgets::CheckBox>(false, "").ValueChangedEvent += std::bind(&ProfilerPanel::Enable, this, std::placeholders::_1, false);

	m_fpsText = &CreateWidget<AmberUI::Widgets::TextColored>("");
	m_captureResumeButton = &CreateWidget<AmberUI::Widgets::Button>("Capture");
	m_captureResumeButton->SetBackgroundColor(AmberEditor::Data::EditorConstants::BUTTON_ACTION_COLOR);
	m_captureResumeButton->ClickedEvent += [this]
	{
		m_profilingMode = m_profilingMode == EProfilingMode::CAPTURE ? EProfilingMode::DEFAULT : EProfilingMode::CAPTURE;
		m_captureResumeButton->Label = m_profilingMode == EProfilingMode::CAPTURE ? "Resume" : "Capture";
	};
	m_elapsedFramesText = &CreateWidget<AmberUI::Widgets::TextColored>("", AmberRendering::Data::Color(1.f, 0.8f, 0.01f, 1));
	m_elapsedTimeText = &CreateWidget<AmberUI::Widgets::TextColored>("", AmberRendering::Data::Color(1.f, 0.8f, 0.01f, 1));
	m_separator = &CreateWidget<AmberUI::Widgets::Separator>();
	m_actionList = &CreateWidget<AmberUI::Widgets::Columns<5>>();
	m_actionList->Widths = { 300.f, 100.f, 100.f, 100.f, 200.f };

	Enable(false, true);
}

void AmberEditor::Panels::ProfilerPanel::Update(float p_deltaTime)
{
	m_timer += p_deltaTime;
	m_fpsTimer += p_deltaTime;

	while (m_fpsTimer >= 0.07f)
	{
		m_fpsText->Content = "FPS: " + std::to_string(static_cast<int>(1.0f / p_deltaTime));
		m_fpsTimer -= 0.07f;
	}

	if (m_profiler.IsEnabled())
	{
		m_profiler.Update(p_deltaTime);

		while (m_timer >= m_frequency)
		{
			if (m_profilingMode == EProfilingMode::DEFAULT)
			{
				AmberTools::Analytics::Profiling::ProfilerReport report = m_profiler.GenerateReport();
				m_profiler.ClearHistory();
				m_actionList->RemoveAllWidgets();

				m_elapsedFramesText->Content = "Elapsed frames: " + std::to_string(report.ElapsedFrames);
				m_elapsedTimeText->Content = "Elapsed time: " + std::to_string(report.ElapsedTime);

				m_actionList->CreateWidget<AmberUI::Widgets::Text>("Action");
				m_actionList->CreateWidget<AmberUI::Widgets::Text>("Total duration");
				m_actionList->CreateWidget<AmberUI::Widgets::Text>("Frame duration");
				m_actionList->CreateWidget<AmberUI::Widgets::Text>("Frame load");
				m_actionList->CreateWidget<AmberUI::Widgets::Text>("Total calls");

				for (AmberTools::Analytics::Profiling::ProfilerReport::Action& action : report.Actions)
				{
					AmberRendering::Data::Color color = CalculateActionColor(action.Percentage);
					m_actionList->CreateWidget<AmberUI::Widgets::TextColored>(action.Name, color);
					m_actionList->CreateWidget<AmberUI::Widgets::TextColored>(std::to_string(action.Duration) + "s", color);
					m_actionList->CreateWidget<AmberUI::Widgets::TextColored>(std::to_string(action.Duration / action.Calls) + "s", color);
					m_actionList->CreateWidget<AmberUI::Widgets::TextColored>(std::to_string(action.Percentage) + "%%", color);
					m_actionList->CreateWidget<AmberUI::Widgets::TextColored>(std::to_string(action.Calls) + " calls", color);
				}
			}

			m_timer -= m_frequency;
		}
	}
}

void AmberEditor::Panels::ProfilerPanel::Enable(bool p_value, bool p_disableLog)
{
	if (p_value)
	{
		if (!p_disableLog)
		{
			AE_LOG_INFO("Profiling started!");
		}
		AmberTools::Analytics::Profiling::Profiler::Enable();
	}
	else
	{
		if (!p_disableLog)
		{
			AE_LOG_INFO("Profiling stopped!");
		}

		AmberTools::Analytics::Profiling::Profiler::Disable();
		m_profiler.ClearHistory();
		m_actionList->RemoveAllWidgets();
	}

	m_captureResumeButton->Enabled = p_value;
	m_elapsedFramesText->Enabled = p_value;
	m_elapsedTimeText->Enabled = p_value;
	m_separator->Enabled = p_value;
}

AmberRendering::Data::Color AmberEditor::Panels::ProfilerPanel::CalculateActionColor(double p_percentage) const
{
	if (p_percentage <= 25.0f)
	{
		return { 0.0f, 1.0f, 0.0f, 1.0f };
	}
	else if (p_percentage <= 50.0f)
	{
		return { 1.0f, 1.0f, 0.0f, 1.0f };
	}
	else if (p_percentage <= 75.0f)
	{
		return { 1.0f, 0.6f, 0.0f, 1.0f };
	}
	else
	{
		return { 1.0f, 0.0f, 0.0f, 1.0f };
	}
}

std::string AmberEditor::Panels::ProfilerPanel::GenerateActionString(
	AmberTools::Analytics::Profiling::ProfilerReport::Action& p_action)
{
	std::string result;

	result += "[" + p_action.Name + "]";
	result += std::to_string(p_action.Duration) + "s (total) | ";
	result += std::to_string(p_action.Duration / p_action.Calls) + "s (per call) | ";
	result += std::to_string(p_action.Percentage) + "%% | ";
	result += std::to_string(p_action.Calls) + " calls";

	return result;
}
