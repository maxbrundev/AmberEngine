#include "Amberpch.h"

#include "AmberUI/Widgets/ButtonSmall.h"

#include "AmberUI/Tools/Converter.h"

AmberUI::Widgets::ButtonSmall::ButtonSmall(const std::string& p_label) :
Label(p_label)
{
	const ImGuiStyle& style = ImGui::GetStyle();

	IdleBackgroundColor = Tools::Converter::ToColor(style.Colors[ImGuiCol_Button]);
	HoveredBackgroundColor = Tools::Converter::ToColor(style.Colors[ImGuiCol_ButtonHovered]);
	ClickedBackgroundColor = Tools::Converter::ToColor(style.Colors[ImGuiCol_ButtonActive]);
	TextColor = Tools::Converter::ToColor(style.Colors[ImGuiCol_Text]);
}

void AmberUI::Widgets::ButtonSmall::DrawImplementation()
{
	ImGuiStyle& style = ImGui::GetStyle();

	const ImVec4 defaultIdleColor = style.Colors[ImGuiCol_Button];
	const ImVec4 defaultHoveredColor = style.Colors[ImGuiCol_ButtonHovered];
	const ImVec4 defaultClickedColor = style.Colors[ImGuiCol_ButtonActive];
	const ImVec4 defaultTextColor = style.Colors[ImGuiCol_Text];

	style.Colors[ImGuiCol_Button] = Tools::Converter::ToImVec4(IdleBackgroundColor);
	style.Colors[ImGuiCol_ButtonHovered] = Tools::Converter::ToImVec4(HoveredBackgroundColor);
	style.Colors[ImGuiCol_ButtonActive] = Tools::Converter::ToImVec4(ClickedBackgroundColor);
	style.Colors[ImGuiCol_Text] = Tools::Converter::ToImVec4(TextColor);

	if (ImGui::SmallButton((Label + m_widgetID).c_str()))
	{
		ClickedEvent.Invoke();
	}

	style.Colors[ImGuiCol_Button] = defaultIdleColor;
	style.Colors[ImGuiCol_ButtonHovered] = defaultHoveredColor;
	style.Colors[ImGuiCol_ButtonActive] = defaultClickedColor;
	style.Colors[ImGuiCol_Text] = defaultTextColor;
}
