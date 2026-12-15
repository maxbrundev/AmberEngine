#include "Amberpch.h"

#include "AmberUI/Widgets/CheckBox.h"

#include "imgui_internal.h"

AmberUI::Widgets::CheckBox::CheckBox(bool p_value, const std::string& p_label) :
DataWidget<bool>(Value),
Value(p_value),
HasMixedValue(false),
Label(p_label)
{
}

void AmberUI::Widgets::CheckBox::DrawImplementation()
{
	bool previousValue = Value;

	CheckMixedValueEvent.Invoke(HasMixedValue);

	ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, HasMixedValue);

	ImGui::Checkbox((Label + m_widgetID).c_str(), &Value);

	ImGui::PopItemFlag();

	if (Value != previousValue)
	{
		NotifyChange();
	}
}
