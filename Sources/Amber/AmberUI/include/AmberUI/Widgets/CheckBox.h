#pragma once

#include "AmberUI/Widgets/DataWidget.h"

namespace AmberUI::Widgets
{
	class CheckBox : public DataWidget<bool>
	{
	public:
		CheckBox(bool p_value = false, const std::string& p_label = "");

	protected:
		void DrawImplementation() override;

	public:
		bool Value;
		bool HasMixedValue;
		std::string Label;

		AmberTools::Eventing::Event<bool&> CheckMixedValueEvent;
	};
}
