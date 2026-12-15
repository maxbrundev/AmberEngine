#pragma once

#include <AmberCore/API/ISerializable.h>
#include <AmberUI/WidgetContainer.h>

namespace AmberCore::ECS::Components
{
	class AComponent;
}

namespace AmberCore::API
{
	class IInspectorItem : public ISerializable
	{
	public:
		virtual void OnInspector(AmberUI::WidgetContainer& p_root) = 0;
		virtual void OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components) = 0;
	};
}
