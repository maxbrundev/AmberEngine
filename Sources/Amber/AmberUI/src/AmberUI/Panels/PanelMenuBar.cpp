#include "Amberpch.h"

#include "AmberUI/Panels/PanelMenuBar.h"

void AmberUI::Panels::PanelMenuBar::DrawImplementation()
{
	if (!Widgets.empty() && ImGui::BeginMainMenuBar())
	{
		DrawWidgets();
		ImGui::EndMainMenuBar();
	}
}
