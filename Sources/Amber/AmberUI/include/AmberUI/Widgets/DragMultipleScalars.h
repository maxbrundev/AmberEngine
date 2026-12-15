#pragma once

#include "AmberTools/Eventing/Event.h"
#include "AmberUI/Widgets/DataWidget.h"

namespace AmberUI::Widgets
{
	template <typename T, size_t Size>
	class DragMultipleScalars : public DataWidget<std::array<T, Size>>
	{
		static_assert(Size > 1, "Invalid DragMultipleScalars Size (2 or more required)");

	public:
		DragMultipleScalars
		(
			ImGuiDataType_ p_dataType,
			T p_min,
			T p_max,
			T p_value,
			float p_speed,
			const std::string& p_label,
			const std::string& p_format
		) :
		DataWidget<std::array<T, Size>>(Values),
		Min(p_min),
		Max(p_max),
		Speed(p_speed),
		Label(p_label),
		Format(p_format),
		m_dataType(p_dataType)
		{
			Values.fill(p_value);
			MultipleValues.fill(false);
		}

		virtual ~DragMultipleScalars() override = default;

	protected:
		void DrawImplementation() override
		{
			if (Max < Min)
			{
				Max = Min;
			}

			for (size_t i = 0; i < Size; ++i)
			{
				if (Values[i] < Min)
				{
					Values[i] = Min;
				}
				else if (Values[i] > Max)
				{
					Values[i] = Max;
				}
			}

			MultipleValues.fill(false);

			CheckMultipleValuesEvent.Invoke(MultipleValues);

			const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
			const float itemWidth = (ImGui::CalcItemWidth() - spacing * (Size - 1)) / Size;

			ImGui::PushID((Label + this->m_widgetID).c_str());

			for (size_t i = 0; i < Size; ++i)
			{
				ImGui::PushID(static_cast<int>(i));

				if (i > 0)
				{
					ImGui::SameLine(0.0f, spacing);
				}

				ImGui::SetNextItemWidth(itemWidth);

				if (ImGui::DragScalar("", m_dataType, &Values[i], Speed, &Min, &Max, MultipleValues[i] ? "--" : Format.c_str()))
				{
					ValueChangedEvent.Invoke(Values);
					this->NotifyChange();
				}

				ImGui::PopID();
			}

			ImGui::PopID();
		}

	public:
		T Min;
		T Max;
		float Speed;
		std::array<T, Size> Values;
		std::array<bool, Size> MultipleValues;
		std::string Label;
		std::string Format;
		AmberTools::Eventing::Event<std::array<T, Size>&> ValueChangedEvent;
		AmberTools::Eventing::Event<std::array<bool, Size>&> CheckMultipleValuesEvent;

	protected:
		ImGuiDataType_ m_dataType;
	};
}
