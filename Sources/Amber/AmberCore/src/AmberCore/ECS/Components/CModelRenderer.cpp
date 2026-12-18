#include "Amberpch.h"

#include "AmberCore/ECS/Components/CModelRenderer.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/Helpers/GUIDrawer.h"
#include "AmberCore/Helpers/Serializer.h"
#include "AmberCore/ResourceManagement/ModelManager.h"
#include "AmberUI/Widgets/Button.h"
#include "AmberUI/Widgets/ComboBox.h"

AmberCore::ECS::Components::CModelRenderer::CModelRenderer(Actor& p_owner) :
AComponent(p_owner)
{
	m_modelChangedEvent += [this]
	{
		if (CMaterialRenderer* const materialRenderer = Owner.GetComponent<CMaterialRenderer>())
		{
			materialRenderer->UpdateMaterialList();
		}
	};
}

void AmberCore::ECS::Components::CModelRenderer::SetModel(AmberRendering::Resources::Model* p_model)
{
	m_model = p_model;
	m_modelChangedEvent.Invoke();
}

AmberRendering::Resources::Model* AmberCore::ECS::Components::CModelRenderer::GetModel() const
{
	return m_model;
}

void AmberCore::ECS::Components::CModelRenderer::SetFrustumBehavior(AmberRendering::Settings::EFrustumBehavior p_boundingMode)
{
	m_frustumBehavior = p_boundingMode;
}

AmberRendering::Settings::EFrustumBehavior AmberCore::ECS::Components::CModelRenderer::GetFrustumBehavior() const
{
	return m_frustumBehavior;
}

void AmberCore::ECS::Components::CModelRenderer::SetFrustumBounding(AmberRendering::Settings::EFrustumBounding p_boundingMode)
{
	m_frustumBounding = p_boundingMode;
}

AmberRendering::Settings::EFrustumBounding AmberCore::ECS::Components::CModelRenderer::GetFrustumBounding() const
{
	return m_frustumBounding;
}

const AmberRendering::Geometry::BoundingSphere& AmberCore::ECS::Components::CModelRenderer::GetCustomBoundingSphere() const
{
	return m_customBoundingSphere;
}

void AmberCore::ECS::Components::CModelRenderer::SetCustomBoundingSphere(const AmberRendering::Geometry::BoundingSphere& p_boundingSphere)
{
	m_customBoundingSphere = p_boundingSphere;
}

std::string AmberCore::ECS::Components::CModelRenderer::GetName()
{
	return "Model Renderer";
}

void AmberCore::ECS::Components::CModelRenderer::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeModel(p_doc, p_node, "model", m_model);
	Helpers::Serializer::SerializeInt(p_doc, p_node, "frustum_behavior", static_cast<int>(m_frustumBehavior));
	Helpers::Serializer::SerializeInt(p_doc, p_node, "frustum_bounding", static_cast<int>(m_frustumBounding));
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "custom_bounding_sphere_position", m_customBoundingSphere.Position);
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "custom_bounding_sphere_radius", m_customBoundingSphere.Radius);
}

void AmberCore::ECS::Components::CModelRenderer::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	int frustumBehavior = static_cast<int>(m_frustumBehavior);
	int frustumBounding = static_cast<int>(m_frustumBounding);

	Helpers::Serializer::DeserializeModel(p_doc, p_node, "model", m_model);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "frustum_behavior", frustumBehavior);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "frustum_bounding", frustumBounding);
	Helpers::Serializer::DeserializeVec3(p_doc, p_node, "custom_bounding_sphere_position", m_customBoundingSphere.Position);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "custom_bounding_sphere_radius", m_customBoundingSphere.Radius);

	m_frustumBehavior = static_cast<AmberRendering::Settings::EFrustumBehavior>(frustumBehavior);
	m_frustumBounding = static_cast<AmberRendering::Settings::EFrustumBounding>(frustumBounding);
}

void AmberCore::ECS::Components::CModelRenderer::OnInspector(AmberUI::WidgetContainer& p_root)
{
	AmberCore::Helpers::GUIDrawer::DrawMesh(p_root, "Model", m_model, &m_modelChangedEvent);

	AmberCore::Helpers::GUIDrawer::CreateTitle(p_root, "Material Generation");
	auto& shaderChoice = p_root.CreateWidget<AmberUI::Widgets::ComboBox>(0);
	shaderChoice.Choices.emplace(0, "Standard");
	shaderChoice.Choices.emplace(1, "Standard PBR");
	shaderChoice.Choices.emplace(2, "Lambert");
	shaderChoice.Choices.emplace(3, "Unlit");

	p_root.CreateWidget<AmberUI::Widgets::Text>("");
	auto& generateMaterialsButton = p_root.CreateWidget<AmberUI::Widgets::Button>("Generate materials");
	generateMaterialsButton.ClickedEvent += [this, &shaderChoice]()
	{
		std::string shaderPath;

		switch (shaderChoice.CurrentChoice)
		{
		case 0:
			shaderPath = ":Shaders\\Standard.glsl";
			break;
		case 1:
			shaderPath = ":Shaders\\StandardPBR.glsl";
			break;
		case 2:
			shaderPath = ":Shaders\\Lambert.glsl";
			break;
		case 3:
			shaderPath = ":Shaders\\Unlit.glsl";
			break;
		}

		if (CMaterialRenderer* materialRenderer = Owner.GetComponent<CMaterialRenderer>())
		{
			materialRenderer->GenerateModelMaterials(shaderPath);
			materialRenderer->UpdateMaterialList();
		}
	};

	AmberCore::Helpers::GUIDrawer::CreateTitle(p_root, "Frustum Culling Behavior");
	auto& frustumMode = p_root.CreateWidget<AmberUI::Widgets::ComboBox>(static_cast<int>(m_frustumBehavior));
	frustumMode.Choices.emplace(0, "Disabled");
	frustumMode.Choices.emplace(1, "Cull model");
	frustumMode.Choices.emplace(2, "Cull model & sub-meshes");
	frustumMode.Choices.emplace(3, "Cull custom bounding sphere");

	AmberCore::Helpers::GUIDrawer::CreateTitle(p_root, "Frustum Culling Bounding Mode");
	auto& boundingMode = p_root.CreateWidget<AmberUI::Widgets::ComboBox>(static_cast<int>(m_frustumBounding));
	boundingMode.Choices.emplace(0, "Sphere");
	boundingMode.Choices.emplace(1, "AABB");
	boundingMode.Choices.emplace(2, "OBB");

	AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Bounding Sphere Center", [this]() { return m_customBoundingSphere.Position; }, [this](glm::vec3 p_position) { m_customBoundingSphere.Position = p_position; }, 0.05f);
	AmberUI::Widgets::AWidget& centerWidget = *p_root.GetWidgets()[p_root.GetWidgets().size() - 1];
	AmberUI::Widgets::AWidget& centerLabel = *p_root.GetWidgets()[p_root.GetWidgets().size() - 2];

	AmberCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Bounding Sphere Radius", [this]() { return m_customBoundingSphere.Radius; }, [this](float p_radius) { m_customBoundingSphere.Radius = p_radius; }, 0.1f);
	AmberUI::Widgets::AWidget& radiusWidget = *p_root.GetWidgets()[p_root.GetWidgets().size() - 1];
	AmberUI::Widgets::AWidget& radiusLabel = *p_root.GetWidgets()[p_root.GetWidgets().size() - 2];

	frustumMode.ValueChangedEvent += [this, &boundingMode, &centerWidget, &centerLabel, &radiusWidget, &radiusLabel](int p_choice)
	{
		m_frustumBehavior = static_cast<AmberRendering::Settings::EFrustumBehavior>(p_choice);
		centerWidget.Enabled = centerLabel.Enabled = radiusWidget.Enabled = radiusLabel.Enabled = p_choice == 3;

		int boundingModeCurrentChoice = p_choice == 3 ? 0 : boundingMode.CurrentChoice;

		if (boundingMode.CurrentChoice != boundingModeCurrentChoice)
		{
			boundingMode.CurrentChoice = boundingModeCurrentChoice;
			boundingMode.ValueChangedEvent.Invoke(boundingModeCurrentChoice);
		}
	};

	boundingMode.ValueChangedEvent += [this, &frustumMode](int p_choice)
	{
		m_frustumBounding = static_cast<AmberRendering::Settings::EFrustumBounding>(p_choice);

		int frustumModeCurrentChoice = p_choice > 0 && frustumMode.CurrentChoice == 3 ? 1 : frustumMode.CurrentChoice;

		if (frustumMode.CurrentChoice != frustumModeCurrentChoice)
		{
			frustumMode.CurrentChoice = frustumModeCurrentChoice;
			frustumMode.ValueChangedEvent.Invoke(frustumModeCurrentChoice);
		}
	};

	centerWidget.Enabled = centerLabel.Enabled = radiusWidget.Enabled = radiusLabel.Enabled = m_frustumBehavior == AmberRendering::Settings::EFrustumBehavior::CULL_CUSTOM;
}

void AmberCore::ECS::Components::CModelRenderer::OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components)
{
	OnInspector(p_root);
}
