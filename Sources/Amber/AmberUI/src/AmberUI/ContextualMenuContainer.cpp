#include "Amberpch.h"

#include "AmberUI/ContextualMenuContainer.h"

void AmberUI::ContextualMenuContainer::DrawContextualMenu()
{
	if (ContextualMenu)
	{
		ContextualMenu->Draw();
	}
}
