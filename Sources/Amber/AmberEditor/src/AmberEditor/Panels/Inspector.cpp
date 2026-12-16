#include "Amberpch.h"

#include "AmberEditor/Panels/Inspector.h"

#include "AmberCore/API/IInspectorItem.h"
#include "AmberCore/ECS/Components/CAudioListener.h"
#include "AmberCore/ECS/Components/CAudioSource.h"
#include "AmberCore/ECS/Components/CCamera.h"
#include "AmberCore/ECS/Components/CCharacterController.h"
#include "AmberCore/ECS/Components/CDirectionalLight.h"
#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"
#include "AmberCore/ECS/Components/CPhysicalBox.h"
#include "AmberCore/ECS/Components/CPhysicalCapsule.h"
#include "AmberCore/ECS/Components/CPhysicalObject.h"
#include "AmberCore/ECS/Components/CPhysicalSphere.h"
#include "AmberCore/ECS/Components/CPointLight.h"
#include "AmberCore/ECS/Components/CSpotLight.h"
#include "AmberCore/Helpers/GUIDrawer.h"
#include "AmberEditor/Core/EditorAction.h"
#include "AmberEditor/Data/EditorConstants.h"
#include "AmberUI/WidgetContainer.h"
#include "AmberUI/Widgets/Button.h"
#include "AmberUI/Widgets/Column.h"
#include "AmberUI/Widgets/ComboBox.h"
#include "AmberUI/Widgets/GroupCollapsible.h"
#include "AmberUI/Widgets/InputText.h"
#include "AmberUI/Widgets/Separator.h"

AmberEditor::Panels::Inspector::Inspector(const std::string& p_title, bool p_opened, AmberUI::Panels::PanelSettings p_panelSettings) :
AmberUI::Panels::APanelWindow(p_title, p_opened, p_panelSettings)
{
	m_inspectorHeader = &CreateWidget<AmberUI::Widgets::Group>();
	m_inspectorHeader->Enabled = false;
	m_actorInfo = &CreateWidget<AmberUI::Widgets::Group>();

	auto& headerColumns = m_inspectorHeader->CreateWidget<AmberUI::Widgets::Columns<2>>();

	using StringSetter = void (AmberCore::ECS::Actor::*)(const std::string&);
	using StringGetter = const std::string& (AmberCore::ECS::Actor::*)() const;

	auto stringGatherer = [this](StringGetter p_stringGetter)
	{
		if (m_targetActors.empty())
		{
			return "%undef%";
		}

		const std::string& stringValue = (m_targetActors.front().Actor->*p_stringGetter)();

		for (TargetActor& targetActor : m_targetActors)
		{
			if (targetActor.Actor == m_targetActors.front().Actor)
			{
				continue;
			}

			if ((targetActor.Actor->*p_stringGetter)() != stringValue)
			{
				return "--";
			}
		}

		return stringValue.c_str();
	};

	auto stringProvider = [this](const std::string& p_stringValue, StringSetter p_stringSetter, bool p_allowEmptyValue)
	{
		if (!p_allowEmptyValue && p_stringValue.empty())
		{
			return;
		}

		for (TargetActor& targetActor : m_targetActors)
		{
			(targetActor.Actor->*p_stringSetter)(p_stringValue);
		}
	};

	auto nameGatherer = [stringGatherer]
	{
		return stringGatherer(&AmberCore::ECS::Actor::GetName);
	};
	auto nameProvider = [stringProvider](const std::string& p_newName)
	{
		stringProvider(p_newName, &AmberCore::ECS::Actor::SetName, false);
	};
	AmberCore::Helpers::GUIDrawer::DrawString(headerColumns, "Name", nameGatherer, nameProvider);

	auto tagGatherer = [stringGatherer]
	{
		return stringGatherer(&AmberCore::ECS::Actor::GetTag);
	};
	auto tagProvider = [stringProvider](const std::string& p_newName)
	{
		stringProvider(p_newName, &AmberCore::ECS::Actor::SetTag, true);
	};
	AmberCore::Helpers::GUIDrawer::DrawString(headerColumns, "Tag", tagGatherer, tagProvider);

	auto activeGatherer = [this] { return !m_targetActors.empty() ? m_targetActors.front().Actor->IsSelfActive() : false; };
	auto activeProvider = [this](bool p_active)
	{
		for (TargetActor& targetActor : m_targetActors)
		{
			targetActor.Actor->SetActive(p_active);
		}
	};

	AmberUI::Widgets::CheckBox& activeCheckBox = AmberCore::Helpers::GUIDrawer::DrawBoolean(headerColumns, "Active", activeGatherer, activeProvider);

	activeCheckBox.CheckMixedValueEvent += [this](bool& p_hasMixedValue)
	{
		p_hasMixedValue = false;

		if (m_targetActors.empty())
		{
			return;
		}

		bool isActive = m_targetActors.front().Actor->IsSelfActive();

		for (TargetActor& targetActor : m_targetActors)
		{
			if (targetActor.Actor == m_targetActors.front().Actor)
			{
				continue;
			}

			if (targetActor.Actor->IsSelfActive() != isActive)
			{
				p_hasMixedValue = true;
				break;
			}
		}
	};

	{
		auto& componentSelectorWidget = m_inspectorHeader->CreateWidget<AmberUI::Widgets::ComboBox>(0);
		componentSelectorWidget.LineBreak = false;
		componentSelectorWidget.Choices.emplace(0, "Model Renderer");
		componentSelectorWidget.Choices.emplace(1, "Camera");
		componentSelectorWidget.Choices.emplace(2, "Physical Box");
		componentSelectorWidget.Choices.emplace(3, "Physical Sphere");
		componentSelectorWidget.Choices.emplace(4, "Physical Capsule");
		componentSelectorWidget.Choices.emplace(5, "Point Light");
		componentSelectorWidget.Choices.emplace(6, "Directional Light");
		componentSelectorWidget.Choices.emplace(7, "Spot Light");
		componentSelectorWidget.Choices.emplace(8, "Ambient Box Light");
		componentSelectorWidget.Choices.emplace(9, "Ambient Sphere Light");
		componentSelectorWidget.Choices.emplace(10, "Material Renderer");
		componentSelectorWidget.Choices.emplace(11, "Audio Source");
		componentSelectorWidget.Choices.emplace(12, "Audio Listener");
		componentSelectorWidget.Choices.emplace(13, "Character Controller");

		auto& addComponentButton = m_inspectorHeader->CreateWidget<AmberUI::Widgets::Button>("Add Component", glm::vec2{ 100.f, 0 });
		addComponentButton.SetBackgroundColor(AmberEditor::Data::EditorConstants::BUTTON_ACTION_COLOR);
		addComponentButton.TextColor = AmberRendering::Data::Color::WHITE;
		addComponentButton.ClickedEvent += [&componentSelectorWidget, this]
		{
			for (TargetActor& targetActor : m_targetActors)
			{
				switch (componentSelectorWidget.CurrentChoice)
				{
				case 0: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CModelRenderer>(); targetActor.Actor->AddComponent<AmberCore::ECS::Components::CMaterialRenderer>(); break;
				case 1: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CCamera>();					break;
				case 2: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CPhysicalBox>();			break;
				case 3: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CPhysicalSphere>();			break;
				case 4: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CPhysicalCapsule>();		break;
				case 5: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CPointLight>();				break;
				case 6: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CDirectionalLight>();		break;
				case 7: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CSpotLight>();				break;
				case 8: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CAmbientBoxLight>();		break;
				case 9: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CAmbientSphereLight>();		break;
				case 10: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CMaterialRenderer>();		break;
				case 11: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CAudioSource>();			break;
				case 12: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CAudioListener>();			break;
				case 13: targetActor.Actor->AddComponent<AmberCore::ECS::Components::CCharacterController>();	break;
				}
			}

			componentSelectorWidget.ValueChangedEvent.Invoke(componentSelectorWidget.CurrentChoice);
		};

		componentSelectorWidget.ValueChangedEvent += [this, &addComponentButton](int p_value)
		{
			bool isComponentPresentOnAll = true;

			for (TargetActor& targetActor : m_targetActors)
			{
				bool isComponentFound = false;

				switch (p_value)
				{
				case 0: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CModelRenderer>();			break;
				case 1: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CCamera>();					break;
				case 2: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CPhysicalObject>();			break;
				case 3: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CPhysicalObject>();			break;
				case 4: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CPhysicalObject>();			break;
				case 5: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CPointLight>();				break;
				case 6: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CDirectionalLight>();		break;
				case 7: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CSpotLight>();				break;
				case 8: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CAmbientBoxLight>();			break;
				case 9: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CAmbientSphereLight>();		break;
				case 10: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CMaterialRenderer>();		break;
				case 11: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CAudioSource>();			break;
				case 12: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CAudioListener>();			break;
				case 13: isComponentFound = targetActor.Actor->GetComponent<AmberCore::ECS::Components::CCharacterController>();	break;
				}

				if (!isComponentFound)
				{
					isComponentPresentOnAll = false;
					break;
				}
			}

			addComponentButton.Disabled = isComponentPresentOnAll;
		};

		m_componentSelectorWidget = &componentSelectorWidget;
	}

	{
		auto& scriptSelectorWidget = m_inspectorHeader->CreateWidget<AmberUI::Widgets::InputText>("");
		scriptSelectorWidget.LineBreak = false;

		scriptSelectorWidget.AddDragDropTarget("File").DataReceivedEvent += [&scriptSelectorWidget](std::pair<std::string, AmberUI::Widgets::Group*> p_data)
		{
			scriptSelectorWidget.Content = EDITOR_EXEC(GetScriptPath(p_data.first));
		};

		auto& addScriptButton = m_inspectorHeader->CreateWidget<AmberUI::Widgets::Button>("Add Script", glm::vec2{ 100.0f, 0.0f });
		addScriptButton.SetBackgroundColor(AmberEditor::Data::EditorConstants::BUTTON_ACTION_COLOR);
		addScriptButton.TextColor = AmberRendering::Data::Color::WHITE;
		addScriptButton.ClickedEvent += [&scriptSelectorWidget, this]
		{
			for (TargetActor& targetActor : m_targetActors)
			{
				targetActor.Actor->AddBehavior(scriptSelectorWidget.Content);
			}
		};
	}

	m_inspectorHeader->CreateWidget<AmberUI::Widgets::Separator>();

	AmberCore::ECS::Actor::DESTROY_EVENT += [this](const AmberCore::ECS::Actor& p_destroyed)
	{
		for (TargetActor& targetActor : m_targetActors)
		{
			if (targetActor.Actor == &p_destroyed)
			{
				Unfocus();
				break;
			}
		}
	};
}

AmberEditor::Panels::Inspector::~Inspector()
{
	Unfocus();
}

void AmberEditor::Panels::Inspector::FocusActor(AmberCore::ECS::Actor& p_actor)
{
	Unfocus();

	TargetActor targetActor;
	targetActor.Actor = &p_actor;

	targetActor.ComponentAddedListener = p_actor.ComponentAddedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
	targetActor.ComponentRemovedListener = p_actor.ComponentRemovedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
	targetActor.BehaviorAddedListener = p_actor.BehaviorAddedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
	targetActor.BehaviorRemovedListener = p_actor.BehaviorRemovedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };

	m_targetActors.push_back(targetActor);

	m_inspectorHeader->Enabled = true;

	m_componentSelectorWidget->ValueChangedEvent.Invoke(m_componentSelectorWidget->CurrentChoice);

	CreateActorsInspector();
}

void AmberEditor::Panels::Inspector::FocusActors(const std::vector<AmberCore::ECS::Actor*>& p_actors)
{
	Unfocus();

	for (AmberCore::ECS::Actor* actor : p_actors)
	{
		TargetActor targetActor;
		targetActor.Actor = actor;

		targetActor.ComponentAddedListener = actor->ComponentAddedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
		targetActor.ComponentRemovedListener = actor->ComponentRemovedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
		targetActor.BehaviorAddedListener = actor->BehaviorAddedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };
		targetActor.BehaviorRemovedListener = actor->BehaviorRemovedEvent += [this](auto& p_unused) { EDITOR_EXEC(DelayAction([this] { Refresh(); })); };

		m_targetActors.push_back(targetActor);
	}

	m_inspectorHeader->Enabled = true;

	m_componentSelectorWidget->ValueChangedEvent.Invoke(m_componentSelectorWidget->CurrentChoice);

	CreateActorsInspector();
}

void AmberEditor::Panels::Inspector::Unfocus()
{
	if (!m_targetActors.empty())
	{
		for (TargetActor& targetActor : m_targetActors)
		{
			targetActor.Actor->ComponentAddedEvent -= targetActor.ComponentAddedListener;
			targetActor.Actor->ComponentRemovedEvent -= targetActor.ComponentRemovedListener;
			targetActor.Actor->BehaviorAddedEvent -= targetActor.BehaviorAddedListener;
			targetActor.Actor->BehaviorRemovedEvent -= targetActor.BehaviorRemovedListener;
		}

		m_targetActors.clear();

		m_inspectorHeader->Enabled = false;

		m_actorInfo->RemoveAllWidgets();
	}
}

const std::vector<AmberEditor::Panels::Inspector::TargetActor>& AmberEditor::Panels::Inspector::GetTargetActors() const
{
	return m_targetActors;
}

void AmberEditor::Panels::Inspector::CreateActorsInspector()
{
	if (m_targetActors.empty())
	{
		return;
	}

	std::map<std::string, std::vector<AmberCore::ECS::Components::AComponent*>> commonComponents;
	std::map<std::string, std::vector<AmberCore::ECS::Components::Behavior*>> commonBehaviors;

	TargetActor& targetActor = m_targetActors.front();

	const std::vector<std::shared_ptr<AmberCore::ECS::Components::AComponent>>& targetActorComponents = targetActor.Actor->GetComponents();

	for (const std::shared_ptr<AmberCore::ECS::Components::AComponent>& targetActorComponent : targetActorComponents)
	{
		bool isComponentPresentOnAll = true;

		std::vector<AmberCore::ECS::Components::AComponent*> foundComponents;

		foundComponents.reserve(m_targetActors.size());
		foundComponents.push_back(targetActorComponent.get());

		for (TargetActor& targetActorOther : m_targetActors)
		{
			if (targetActor.Actor != targetActorOther.Actor)
			{
				const std::vector<std::shared_ptr<AmberCore::ECS::Components::AComponent>>& targetActorComponentsOther = targetActorOther.Actor->GetComponents();

				bool isComponentFound = false;

				for (const std::shared_ptr<AmberCore::ECS::Components::AComponent>& targetActorComponentOther : targetActorComponentsOther)
				{
					if (targetActorComponent->GetName() == targetActorComponentOther->GetName())
					{
						foundComponents.push_back(targetActorComponentOther.get());
						isComponentFound = true;
						break;
					}
				}

				if (!isComponentFound)
				{
					isComponentPresentOnAll = false;
					break;
				}
			}
		}

		if (isComponentPresentOnAll)
		{
			commonComponents[targetActorComponent->GetName()] = std::move(foundComponents);
		}
	}

	std::unordered_map<std::string, AmberCore::ECS::Components::Behavior>& targetActorBehaviors = targetActor.Actor->GetBehaviors();

	for (auto& targetActorBehavior : targetActorBehaviors)
	{
		std::vector<AmberCore::ECS::Components::Behavior*> foundBehaviors;

		foundBehaviors.reserve(m_targetActors.size());
		foundBehaviors.push_back(&targetActorBehavior.second);

		bool isBehaviorPresentOnAll = true;

		for (TargetActor& targetActorOther : m_targetActors)
		{
			if (targetActor.Actor != targetActorOther.Actor)
			{
				std::unordered_map<std::string, AmberCore::ECS::Components::Behavior>& targetActorBehaviorsOther = targetActorOther.Actor->GetBehaviors();

				bool isBehaviorFound = false;

				for (auto& targetActorBehaviorOther : targetActorBehaviorsOther)
				{
					if (targetActorBehavior.first == targetActorBehaviorOther.first)
					{
						foundBehaviors.push_back(&targetActorBehaviorOther.second);
						isBehaviorFound = true;
						break;
					}
				}

				if (!isBehaviorFound)
				{
					isBehaviorPresentOnAll = false;
					break;
				}
			}
		}

		if (isBehaviorPresentOnAll)
		{
			commonBehaviors[targetActorBehavior.first] = std::move(foundBehaviors);
		}
	}

	DrawCommonComponents(commonComponents.at("Transform"));

	for (auto& [name, instances] : commonComponents)
	{
		if (name != "Transform")
		{
			DrawCommonComponents(instances);
		}
	}

	for (auto& [name, behaviors] : commonBehaviors)
	{
		DrawCommonBehaviors(behaviors);
	}
}

void AmberEditor::Panels::Inspector::Refresh()
{
	if (!m_targetActors.empty())
	{
		m_actorInfo->RemoveAllWidgets();
		CreateActorsInspector();
	}
}

void AmberEditor::Panels::Inspector::DrawCommonComponents(const std::vector<AmberCore::ECS::Components::AComponent*>& p_components) const
{
	if (auto inspectorItem = dynamic_cast<AmberCore::API::IInspectorItem*>(p_components.front()); inspectorItem != nullptr)
	{
		auto& header = m_actorInfo->CreateWidget<AmberUI::Widgets::GroupCollapsible>(p_components.front()->GetName());
		header.Closable = !dynamic_cast<AmberCore::ECS::Components::CTransform*>(p_components.front());
		header.CloseEvent += [this, p_components]
		{
			for (AmberCore::ECS::Components::AComponent* component : p_components)
			{
				component->Owner.RemoveComponent(*component);
			}

			m_componentSelectorWidget->ValueChangedEvent.Invoke(m_componentSelectorWidget->CurrentChoice);
		};
		auto& columns = header.CreateWidget<AmberUI::Widgets::Columns<2>>();
		columns.Widths[0] = 200;
		inspectorItem->OnInspector(columns, p_components);
	}
}

void AmberEditor::Panels::Inspector::DrawCommonBehaviors(const std::vector<AmberCore::ECS::Components::Behavior*>& p_behaviors) const
{
	if (auto inspectorItem = dynamic_cast<AmberCore::API::IInspectorItem*>(p_behaviors.front()); inspectorItem != nullptr)
	{
		auto& header = m_actorInfo->CreateWidget<AmberUI::Widgets::GroupCollapsible>(p_behaviors.front()->Name);
		header.Closable = true;
		header.CloseEvent += [this, p_behaviors]
		{
			for (AmberCore::ECS::Components::Behavior* behavior : p_behaviors)
			{
				behavior->Owner.RemoveBehavior(*behavior);
			}
		};
		auto& columns = header.CreateWidget<AmberUI::Widgets::Columns<2>>();
		columns.Widths[0] = 200;
		inspectorItem->OnInspector(columns);
	}
}
