#include "Amberpch.h"

#include "AmberCore/ECS/Components/CCamera.h"

#include "AmberCore/Helpers/GUIDrawer.h"
#include "AmberCore/Helpers/Serializer.h"
#include "AmberUI/Widgets/ComboBox.h"

AmberCore::ECS::Components::CCamera::CCamera(Actor& p_owner) :
AComponent(p_owner)
{
	SetClearColor({ 0.1921569f, 0.3019608f, 0.4745098f });
}

std::string AmberCore::ECS::Components::CCamera::GetName()
{
	return "Camera";
}

void AmberCore::ECS::Components::CCamera::SetFov(float p_value)
{
	m_camera.SetFov(p_value);
}

void AmberCore::ECS::Components::CCamera::SetSize(float p_value)
{
	m_camera.SetSize(p_value);
}

void AmberCore::ECS::Components::CCamera::SetNear(float p_value)
{
	m_camera.SetNear(p_value);
}

void AmberCore::ECS::Components::CCamera::SetFar(float p_value)
{
	m_camera.SetFar(p_value);
}

void AmberCore::ECS::Components::CCamera::SetClearColor(const glm::vec3& p_clearColor)
{
	m_camera.SetClearColor(p_clearColor);
}

void AmberCore::ECS::Components::CCamera::SetFrustumGeometryCulling(bool p_enable)
{
	m_camera.SetFrustumGeometryCulling(p_enable);
}

void AmberCore::ECS::Components::CCamera::SetFrustumLightCulling(bool p_enable)
{
	m_camera.SetFrustumLightCulling(p_enable);
}

bool AmberCore::ECS::Components::CCamera::HasFrustumGeometryCulling() const
{
	return m_camera.HasFrustumGeometryCulling();
}

bool AmberCore::ECS::Components::CCamera::HasFrustumLightCulling() const
{
	return m_camera.HasFrustumLightCulling();
}

void AmberCore::ECS::Components::CCamera::SetProjectionMode(AmberRendering::Settings::EProjectionMode p_projectionMode)
{
	m_camera.SetProjectionMode(p_projectionMode);
}

float AmberCore::ECS::Components::CCamera::GetFov() const
{
	return m_camera.GetFov();
}

float AmberCore::ECS::Components::CCamera::GetSize() const
{
	return m_camera.GetSize();
}

float AmberCore::ECS::Components::CCamera::GetNear() const
{
	return m_camera.GetNear();
}

float AmberCore::ECS::Components::CCamera::GetFar() const
{
	return m_camera.GetFar();
}

const glm::vec3& AmberCore::ECS::Components::CCamera::GetClearColor() const
{
	return m_camera.GetClearColor();
}

AmberRendering::Settings::EProjectionMode AmberCore::ECS::Components::CCamera::GetProjectionMode() const
{
	return m_camera.GetProjectionMode();
}

AmberRendering::Entities::Camera& AmberCore::ECS::Components::CCamera::GetCamera()
{
	return m_camera;
}

void AmberCore::ECS::Components::CCamera::OnInspector(AmberUI::WidgetContainer& p_root)
{
	AmberRendering::Settings::EProjectionMode currentProjectionMode = GetProjectionMode();

	AmberCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Field of view", std::bind(&CCamera::GetFov, this), std::bind(&CCamera::SetFov, this, std::placeholders::_1));
	AmberUI::Widgets::AWidget& fovWidget = *p_root.GetWidgets()[p_root.GetWidgets().size() - 1];
	AmberUI::Widgets::AWidget& fovWidgetLabel = *p_root.GetWidgets()[p_root.GetWidgets().size() - 2];
	fovWidget.Enabled = fovWidgetLabel.Enabled = currentProjectionMode == AmberRendering::Settings::EProjectionMode::PERSPECTIVE;

	AmberCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Size", std::bind(&CCamera::GetSize, this), std::bind(&CCamera::SetSize, this, std::placeholders::_1));
	AmberUI::Widgets::AWidget& sizeWidget = *p_root.GetWidgets()[p_root.GetWidgets().size() - 1];
	AmberUI::Widgets::AWidget& sizeWidgetLabel = *p_root.GetWidgets()[p_root.GetWidgets().size() - 2];
	sizeWidget.Enabled = sizeWidgetLabel.Enabled = currentProjectionMode == AmberRendering::Settings::EProjectionMode::ORTHOGRAPHIC;

	AmberCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Near", std::bind(&CCamera::GetNear, this), std::bind(&CCamera::SetNear, this, std::placeholders::_1));
	AmberCore::Helpers::GUIDrawer::DrawScalar<float>(p_root, "Far", std::bind(&CCamera::GetFar, this), std::bind(&CCamera::SetFar, this, std::placeholders::_1));
	AmberCore::Helpers::GUIDrawer::DrawColor(p_root, "Clear color", [this]() { return reinterpret_cast<const AmberRendering::Data::Color&>(GetClearColor()); }, [this](AmberRendering::Data::Color p_color) { SetClearColor({ p_color.r, p_color.g, p_color.b }); }, false);
	AmberCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Frustum Geometry Culling", std::bind(&CCamera::HasFrustumGeometryCulling, this), std::bind(&CCamera::SetFrustumGeometryCulling, this, std::placeholders::_1));
	AmberCore::Helpers::GUIDrawer::DrawBoolean(p_root, "Frustum Light Culling", std::bind(&CCamera::HasFrustumLightCulling, this), std::bind(&CCamera::SetFrustumLightCulling, this, std::placeholders::_1));

	AmberCore::Helpers::GUIDrawer::CreateTitle(p_root, "Projection Mode");
	auto& projectionMode = p_root.CreateWidget<AmberUI::Widgets::ComboBox>(static_cast<int>(GetProjectionMode()));
	projectionMode.Choices.emplace(0, "Perspective");
	projectionMode.Choices.emplace(1, "Orthographic");

	projectionMode.ValueChangedEvent += [this, &fovWidget, &fovWidgetLabel, &sizeWidget, &sizeWidgetLabel](int p_choice)
	{
		const auto newProjectionMode = static_cast<AmberRendering::Settings::EProjectionMode>(p_choice);
		SetProjectionMode(newProjectionMode);
		fovWidget.Enabled = fovWidgetLabel.Enabled = newProjectionMode == AmberRendering::Settings::EProjectionMode::PERSPECTIVE;
		sizeWidget.Enabled = sizeWidgetLabel.Enabled = newProjectionMode == AmberRendering::Settings::EProjectionMode::ORTHOGRAPHIC;
	};
}

void AmberCore::ECS::Components::CCamera::OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components)
{
	OnInspector(p_root);
}

void AmberCore::ECS::Components::CCamera::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "fov", m_camera.GetFov());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "size", m_camera.GetSize());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "near", m_camera.GetNear());
	Helpers::Serializer::SerializeFloat(p_doc, p_node, "far", m_camera.GetFar());
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "clear_color", m_camera.GetClearColor());
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "frustum_geometry_culling", m_camera.HasFrustumGeometryCulling());
	Helpers::Serializer::SerializeBoolean(p_doc, p_node, "frustum_light_culling", m_camera.HasFrustumLightCulling());
	Helpers::Serializer::SerializeInt(p_doc, p_node, "projection_mode", static_cast<int>(m_camera.GetProjectionMode()));
}

void AmberCore::ECS::Components::CCamera::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	float fov = m_camera.GetFov();
	float size = m_camera.GetSize();
	float nearPlane = m_camera.GetNear();
	float farPlane = m_camera.GetFar();
	glm::vec3 clearColor = m_camera.GetClearColor();
	bool frustumGeometryCulling = m_camera.HasFrustumGeometryCulling();
	bool frustumLightCulling = m_camera.HasFrustumLightCulling();
	int projectionMode = static_cast<int>(m_camera.GetProjectionMode());

	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "fov", fov);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "size", size);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "near", nearPlane);
	Helpers::Serializer::DeserializeFloat(p_doc, p_node, "far", farPlane);
	Helpers::Serializer::DeserializeVec3(p_doc, p_node, "clear_color", clearColor);
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "frustum_geometry_culling", frustumGeometryCulling);
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "frustum_light_culling", frustumLightCulling);
	Helpers::Serializer::DeserializeInt(p_doc, p_node, "projection_mode", projectionMode);

	m_camera.SetFov(fov);
	m_camera.SetSize(size);
	m_camera.SetNear(nearPlane);
	m_camera.SetFar(farPlane);
	m_camera.SetClearColor(clearColor);
	m_camera.SetFrustumGeometryCulling(frustumGeometryCulling);
	m_camera.SetFrustumLightCulling(frustumLightCulling);
	m_camera.SetProjectionMode(static_cast<AmberRendering::Settings::EProjectionMode>(projectionMode));
}
