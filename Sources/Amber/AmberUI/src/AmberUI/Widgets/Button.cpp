#include "Amberpch.h"

#include "AmberUI/Widgets/Button.h"

#include "imgui_internal.h"

AmberUI::Widgets::Button::Button(const std::string& p_label, const glm::vec2& p_size, bool p_disabled) :
Label(p_label),
Size(p_size),
Disabled(p_disabled)
{
	const ImGuiStyle& style = ImGui::GetStyle();

	IdleBackgroundColor = AmberRendering::Data::Color(style.Colors[ImGuiCol_Button].x, style.Colors[ImGuiCol_Button].y, style.Colors[ImGuiCol_Button].z);
	HoveredBackgroundColor = AmberRendering::Data::Color(style.Colors[ImGuiCol_ButtonHovered].x, style.Colors[ImGuiCol_ButtonHovered].y, style.Colors[ImGuiCol_ButtonHovered].z);
	ClickedBackgroundColor = AmberRendering::Data::Color(style.Colors[ImGuiCol_ButtonActive].x, style.Colors[ImGuiCol_ButtonActive].y, style.Colors[ImGuiCol_ButtonActive].z);
	TextColor = AmberRendering::Data::Color(style.Colors[ImGuiCol_Text].x, style.Colors[ImGuiCol_Text].y, style.Colors[ImGuiCol_Text].z);
}

void AmberUI::Widgets::Button::SetBackgroundColor(const AmberRendering::Data::Color& p_color)
{
	IdleBackgroundColor = p_color;
	HoveredBackgroundColor = AmberRendering::Data::Color::Mix(p_color, AmberRendering::Data::Color::WHITE, 0.2f);
	ClickedBackgroundColor = AmberRendering::Data::Color::Mix(p_color, AmberRendering::Data::Color::BLACK, 0.2f);
}

void AmberUI::Widgets::Button::DrawImplementation()
{
	ImGuiStyle& style = ImGui::GetStyle();

	const ImVec4 defaultIdleColor = style.Colors[ImGuiCol_Button];
	const ImVec4 defaultHoveredColor = style.Colors[ImGuiCol_ButtonHovered];
	const ImVec4 defaultClickedColor = style.Colors[ImGuiCol_ButtonActive];
	const ImVec4 defaultTextColor = style.Colors[ImGuiCol_Text];

	if (Disabled)
	{
		style.Colors[ImGuiCol_Text] = style.Colors[ImGuiCol_TextDisabled];
	}
	else
	{
		style.Colors[ImGuiCol_Button] = ImVec4(IdleBackgroundColor.r, IdleBackgroundColor.g, IdleBackgroundColor.b, IdleBackgroundColor.a);
		style.Colors[ImGuiCol_ButtonHovered] = ImVec4(HoveredBackgroundColor.r, HoveredBackgroundColor.g, HoveredBackgroundColor.b, HoveredBackgroundColor.a);
		style.Colors[ImGuiCol_ButtonActive] = ImVec4(ClickedBackgroundColor.r, ClickedBackgroundColor.g, ClickedBackgroundColor.b, ClickedBackgroundColor.a);
		style.Colors[ImGuiCol_Text] = ImVec4(TextColor.r, TextColor.g, TextColor.b, TextColor.a);
	}

	if (ImGui::ButtonEx((Label + m_widgetID).c_str(), ImVec2(Size.x, Size.y), Disabled ? ImGuiButtonFlags_Disabled : 0))
	{
		ClickedEvent.Invoke();
	}

	style.Colors[ImGuiCol_Button] = defaultIdleColor;
	style.Colors[ImGuiCol_ButtonHovered] = defaultHoveredColor;
	style.Colors[ImGuiCol_ButtonActive] = defaultClickedColor;
	style.Colors[ImGuiCol_Text] = defaultTextColor;
}
