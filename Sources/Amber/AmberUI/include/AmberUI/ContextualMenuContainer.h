#pragma once

#include "AmberUI/Widgets/AContextualMenu.h"

namespace AmberUI
{
	class ContextualMenuContainer
	{
	public:
		ContextualMenuContainer() = default;
		virtual ~ContextualMenuContainer() = default;

		void DrawContextualMenu();

		template <typename T, typename ... Args>
		T& CreateContextualMenu(Args&&... p_args)
		{
			ContextualMenu = std::make_unique<T>(p_args...);
			return *static_cast<T*>(ContextualMenu.get());
		}

	public:
		std::unique_ptr<Widgets::AContextualMenu> ContextualMenu;
	};
}
