#include "Amberpch.h"

#include "AmberCore/ECS/Components/CTransform.h"

#include "AmberCore/Helpers/GUIDrawer.h"
#include "AmberCore/Helpers/Serializer.h"

AmberCore::ECS::Components::CTransform::CTransform(Actor& p_owner, glm::vec3 p_localPosition, glm::vec3 p_localRotation, glm::vec3 p_localScale) :
AComponent(p_owner)
{
	m_transform.GenerateMatricesLocal(p_localPosition, p_localRotation, p_localScale);
}

void AmberCore::ECS::Components::CTransform::SetParent(CTransform& p_parent, bool p_keepWorldTransform)
{
	m_transform.SetParent(p_parent.GetTransform(), p_keepWorldTransform);
}

bool AmberCore::ECS::Components::CTransform::RemoveParent(bool p_keepWorldTransform)
{
	return m_transform.RemoveParent(p_keepWorldTransform);
}

bool AmberCore::ECS::Components::CTransform::HasParent() const
{
	return m_transform.HasParent();
}

void AmberCore::ECS::Components::CTransform::SetLocalPosition(glm::vec3 p_newPosition)
{
	m_transform.SetLocalPosition(p_newPosition);
}

void AmberCore::ECS::Components::CTransform::SetLocalRotationEuler(glm::vec3 p_newRotation)
{
	m_transform.SetLocalRotationEuler(p_newRotation);
}

void AmberCore::ECS::Components::CTransform::SetLocalRotation(glm::quat p_newRotation)
{
	m_transform.SetLocalRotation(p_newRotation);
}

void AmberCore::ECS::Components::CTransform::SetLocalScale(glm::vec3 p_newScale)
{
	m_transform.SetLocalScale(p_newScale);
}

void AmberCore::ECS::Components::CTransform::SetWorldPosition(glm::vec3 p_newPosition)
{
	m_transform.SetWorldPosition(p_newPosition);
}

void AmberCore::ECS::Components::CTransform::SetWorldRotationEuler(glm::vec3 p_newRotation)
{
	m_transform.SetWorldRotationEuler(p_newRotation);
}

void AmberCore::ECS::Components::CTransform::SetWorldRotation(glm::quat p_newRotation)
{
	m_transform.SetWorldRotation(p_newRotation);
}

void AmberCore::ECS::Components::CTransform::SetWorldScale(glm::vec3 p_newScale)
{
	m_transform.SetWorldScale(p_newScale);
}

void AmberCore::ECS::Components::CTransform::TranslateLocal(const glm::vec3& p_translation)
{
	m_transform.TranslateLocal(p_translation);
}

void AmberCore::ECS::Components::CTransform::RotateLocal(const glm::vec3& p_rotation)
{
	m_transform.RotateLocal(p_rotation);
}

void AmberCore::ECS::Components::CTransform::ScaleLocal(const glm::vec3& p_scale)
{
	m_transform.ScaleLocal(p_scale);
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetLocalPosition() const
{
	return m_transform.GetLocalPosition();
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetLocalRotationEuler() const
{
	return m_transform.GetLocalRotationEuler();
}

const glm::quat& AmberCore::ECS::Components::CTransform::GetLocalRotation() const
{
	return m_transform.GetLocalRotation();
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetLocalScale() const
{
	return m_transform.GetLocalScale();
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetWorldPosition() const
{
	return m_transform.GetWorldPosition();
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetWorldRotationEuler() const
{
	return m_transform.GetWorldRotationEuler();
}

const glm::quat& AmberCore::ECS::Components::CTransform::GetWorldRotation() const
{
	return m_transform.GetWorldRotation();
}

const glm::vec3& AmberCore::ECS::Components::CTransform::GetWorldScale() const
{
	return m_transform.GetWorldScale();
}

const glm::mat4& AmberCore::ECS::Components::CTransform::GetLocalMatrix() const
{
	return m_transform.GetLocalMatrix();
}

const glm::mat4& AmberCore::ECS::Components::CTransform::GetWorldMatrix() const
{
	return m_transform.GetWorldMatrix();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetWorldForward() const
{
	return m_transform.GetWorldForward();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetWorldUp() const
{
	return m_transform.GetWorldUp();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetWorldRight() const
{
	return m_transform.GetWorldRight();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetLocalForward() const
{
	return m_transform.GetLocalForward();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetLocalUp() const
{
	return m_transform.GetLocalUp();
}

glm::vec3 AmberCore::ECS::Components::CTransform::GetLocalRight() const
{
	return m_transform.GetLocalRight();
}

AmberMaths::Transform& AmberCore::ECS::Components::CTransform::GetTransform()
{
	return m_transform;
}

std::string AmberCore::ECS::Components::CTransform::GetName()
{
	return "Transform";
}

void AmberCore::ECS::Components::CTransform::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "position", GetLocalPosition());
	Helpers::Serializer::SerializeQuat(p_doc, p_node, "rotation", GetLocalRotation());
	Helpers::Serializer::SerializeVec3(p_doc, p_node, "scale", GetLocalScale());
}

void AmberCore::ECS::Components::CTransform::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	glm::vec3 position = GetLocalPosition();
	glm::quat rotation = GetLocalRotation();
	glm::vec3 scale = GetLocalScale();

	Helpers::Serializer::DeserializeVec3(p_doc, p_node, "position", position);
	Helpers::Serializer::DeserializeQuat(p_doc, p_node, "rotation", rotation);
	Helpers::Serializer::DeserializeVec3(p_doc, p_node, "scale", scale);

	m_transform.GenerateMatricesLocal(position, rotation, scale);
}

void AmberCore::ECS::Components::CTransform::OnInspector(AmberUI::WidgetContainer& p_root)
{
	AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Position", std::bind(&CTransform::GetLocalPosition, this), std::bind(&CTransform::SetLocalPosition, this, std::placeholders::_1), 0.05f);
	AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Rotation", std::bind(&CTransform::GetLocalRotationEuler, this), std::bind(&CTransform::SetLocalRotationEuler, this, std::placeholders::_1), 0.05f);
	AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Scale", std::bind(&CTransform::GetLocalScale, this), std::bind(&CTransform::SetLocalScale, this, std::placeholders::_1), 0.05f, 0.0001f);
}

void AmberCore::ECS::Components::CTransform::OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components)
{
	auto positionGatherer = [this] { return GetLocalPosition(); };

	using Vec3Setter = void (CTransform::*)(glm::vec3);
	using Vec3Getter = const glm::vec3& (CTransform::*)() const;

	auto vec3Provider = [p_components](glm::vec3 p_value, Vec3Setter p_vec3Setter, Vec3Getter p_vec3Getter)
	{
		CTransform* frontTransformComponent = static_cast<CTransform*>(p_components.front());

		glm::vec3 frontValue = (frontTransformComponent->*p_vec3Getter)();

		for (AComponent* component : p_components)
		{
			CTransform* transformComponent = static_cast<CTransform*>(component);

			glm::vec3 currentValue = (transformComponent->*p_vec3Getter)();

			if (frontValue.x != p_value.x)
			{
				currentValue.x = p_value.x;
			}

			if (frontValue.y != p_value.y)
			{
				currentValue.y = p_value.y;
			}

			if (frontValue.z != p_value.z)
			{
				currentValue.z = p_value.z;
			}

			(transformComponent->*p_vec3Setter)(currentValue);
		}
	};

	auto checkMixedValues = [p_components](std::array<bool, 3>& p_hasMixedValues, Vec3Getter p_vec3Getter)
	{
		glm::vec3 frontValue = (static_cast<CTransform*>(p_components.front())->*p_vec3Getter)();

		for (AComponent* component : p_components)
		{
			CTransform* transformComponent = static_cast<CTransform*>(component);

			glm::vec3 currentValue = (transformComponent->*p_vec3Getter)();

			if (frontValue.x != currentValue.x)
			{
				p_hasMixedValues[0] = true;
			}

			if (frontValue.y != currentValue.y)
			{
				p_hasMixedValues[1] = true;
			}

			if (frontValue.z != currentValue.z)
			{
				p_hasMixedValues[2] = true;
			}

			if (std::all_of(p_hasMixedValues.begin(), p_hasMixedValues.end(), [](bool p_value) { return p_value; }))
			{
				break;
			}
		}
	};

	auto positionProvider = [vec3Provider](glm::vec3 p_value)
	{
		vec3Provider(p_value, &CTransform::SetLocalPosition, &CTransform::GetLocalPosition);
	};

	auto rotationProvider = [vec3Provider](glm::vec3 p_value)
	{
		vec3Provider(p_value, &CTransform::SetLocalRotationEuler, &CTransform::GetLocalRotationEuler);
	};

	auto scaleProvider = [vec3Provider](glm::vec3 p_value)
	{
		vec3Provider(p_value, &CTransform::SetLocalScale, &CTransform::GetLocalScale);
	};

	auto& dragMultipleScalarsPositionWidget = AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Position", positionGatherer, positionProvider, 0.05f);
	auto& dragMultipleScalarsRotationWidget = AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Rotation", std::bind(&CTransform::GetLocalRotationEuler, this), rotationProvider, 0.05f);
	auto& dragMultipleScalarsScaleWidget = AmberCore::Helpers::GUIDrawer::DrawVec3(p_root, "Scale", std::bind(&CTransform::GetLocalScale, this), scaleProvider, 0.05f, 0.0001f);

	dragMultipleScalarsPositionWidget.CheckMixedValuesEvent += [checkMixedValues](std::array<bool, 3>& p_hasMixedValues)
	{
		checkMixedValues(p_hasMixedValues, &CTransform::GetLocalPosition);
	};

	dragMultipleScalarsRotationWidget.CheckMixedValuesEvent += [checkMixedValues](std::array<bool, 3>& p_hasMixedValues)
	{
		checkMixedValues(p_hasMixedValues, &CTransform::GetLocalRotationEuler);
	};

	dragMultipleScalarsScaleWidget.CheckMixedValuesEvent += [checkMixedValues](std::array<bool, 3>& p_hasMixedValues)
	{
		checkMixedValues(p_hasMixedValues, &CTransform::GetLocalScale);
	};
}
