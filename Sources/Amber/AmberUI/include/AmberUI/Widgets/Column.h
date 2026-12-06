#pragma once

#include "AmberUI/WidgetContainer.h"
#include "AmberUI/Widgets/AWidget.h"

namespace AmberUI::Widgets
{
	template <size_t _Size>
	class Columns : public AWidget, public WidgetContainer
	{
	public:
		Columns()
		{
			Widths.fill(-1.f);
		}

		virtual ~Columns() override = default;

	protected:
		virtual void DrawImplementation() override
		{
			ImGui::Columns(static_cast<int>(_Size), ("##" + m_widgetID).c_str(), false);

			int counter = 0;

			CollectGarbage();

			for (auto it = m_widgets.begin(); it != m_widgets.end();)
			{
				it->get()->Draw();

				++it;

				if (it != m_widgets.end())
				{
					if (Widths[counter] != -1.0f)
					{
						ImGui::SetColumnWidth(counter, Widths[counter]);
					}

					ImGui::NextColumn();
				}

				++counter;

				if (counter == _Size)
				{
					counter = 0;
				}
			}

			// Reset to a single column so the layout of the following widgets is not broken.
			ImGui::Columns(1);
		}

	public:
		std::array<float, _Size> Widths;
	};
}
