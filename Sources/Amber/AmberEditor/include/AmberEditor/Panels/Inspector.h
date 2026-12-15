#pragma once

#include "AmberCore/ECS/Actor.h"
#include "AmberUI/Panels/APanelWindow.h"
#include "AmberUI/Widgets/ComboBox.h"
#include "AmberUI/Widgets/Group.h"

namespace AmberEditor::Panels
{
	class Inspector : public AmberUI::Panels::APanelWindow
	{
	public:
		Inspector(const std::string& p_title, bool p_opened, AmberUI::Panels::PanelSettings p_panelSettings);
		virtual ~Inspector() override;

		void FocusActor(AmberCore::ECS::Actor& p_actor);
		void FocusActors(const std::vector<AmberCore::ECS::Actor*>& p_actors);
		void Unfocus();

		struct TargetActor
		{
			AmberCore::ECS::Actor* Actor;

			uint64_t ComponentAddedListener = 0;
			uint64_t ComponentRemovedListener = 0;
			uint64_t BehaviorAddedListener = 0;
			uint64_t BehaviorRemovedListener = 0;
		};

		const std::vector<TargetActor>& GetTargetActors() const;

		void CreateActorsInspector();

		void Refresh();

	private:
		void DrawCommonComponents(const std::vector<AmberCore::ECS::Components::AComponent*>& p_components) const;
		void DrawCommonBehaviors(const std::vector<AmberCore::ECS::Components::Behavior*>& p_behaviors) const;

	private:
		AmberUI::Widgets::Group* m_actorInfo;
		AmberUI::Widgets::Group* m_inspectorHeader;
		AmberUI::Widgets::ComboBox* m_componentSelectorWidget;

		std::vector<TargetActor> m_targetActors;
	};
}
