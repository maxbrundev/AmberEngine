#pragma once

#include "AmberTools/Eventing/Event.h"
#include "AmberUI/Widgets/Group.h"

namespace AmberUI::Widgets
{
	class GroupCollapsible : public Group
	{
	public:
		GroupCollapsible(const std::string& p_name = "");
		virtual ~GroupCollapsible() override = default;

	protected:
		virtual void DrawImplementation() override;

	public:
		std::string Name;
		bool Closable = false;
		bool Opened = true;
		bool Collapsed = false;
		AmberTools::Eventing::Event<> CloseEvent;
		AmberTools::Eventing::Event<> OpenEvent;
	};
}
