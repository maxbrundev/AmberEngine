#include "Amberpch.h"

#include "AmberEditor/Core/GizmoBehavior.h"

#include "AmberEditor/Core/EditorAction.h"
#include "AmberEditor/Settings/EditorSettings.h"

float SnapValue(float p_value, float p_step)
{
	return std::round(p_value / p_step) * p_step;
}

glm::vec3 SnapValue(const glm::vec3& p_value, float p_step)
{
	glm::vec3 result;
	result.x = std::round(p_value.x / p_step) * p_step;
	result.y = std::round(p_value.y / p_step) * p_step;
	result.z = std::round(p_value.z / p_step) * p_step;
	return result;
}

bool AmberEditor::Core::GizmoBehavior::IsSnappedBehaviorEnabled() const
{
	const std::unique_ptr<AmberWindowing::Inputs::InputManager>& inputManager = EDITOR_CONTEXT(InputManager);
	return inputManager->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN || inputManager->GetKey(AmberWindowing::Inputs::EKey::KEY_RIGHT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN;
}

void AmberEditor::Core::GizmoBehavior::StartPicking(AmberCore::ECS::Actor& p_target, const glm::vec3& p_cameraPosition, EGizmoOperation p_operation, EDirection p_direction)
{
	m_target = &p_target;
	m_firstMouse = true;
	m_firstPick = true;
	m_originalTransform = p_target.Transform.GetTransform();
	m_distanceToActor = glm::distance(p_cameraPosition, m_target->Transform.GetWorldPosition());
	m_currentOperation = p_operation;
	m_direction = p_direction;
}

void AmberEditor::Core::GizmoBehavior::StartPicking(AmberMaths::Transform& p_target, const glm::vec3& p_cameraPosition, EGizmoOperation p_operation, EDirection p_direction)
{
	m_targetTransform = &p_target;
	m_firstMouse = true;
	m_firstPick = true;
	m_originalTransform = *m_targetTransform;
	m_distanceToActor = glm::distance(p_cameraPosition, m_targetTransform->GetWorldPosition());
	m_currentOperation = p_operation;
	m_direction = p_direction;
}

void AmberEditor::Core::GizmoBehavior::StopPicking()
{
	m_target = nullptr;
	m_targetTransform = nullptr;
}

glm::vec3 AmberEditor::Core::GizmoBehavior::GetFakeDirection() const
{
	glm::vec3 result = glm::vec3();

	switch (m_direction)
	{
	case EDirection::X:
		result = glm::vec3(1.0f, 0.0f, 0.0f);
		break;
	case EDirection::Y:
		result = glm::vec3(0.0f, 1.0f, 0.0f);
		break;
	case EDirection::Z:
		result = glm::vec3(0.0f, 0.0f, 1.0f);
		break;
	}

	return result;
}

glm::vec3 AmberEditor::Core::GizmoBehavior::GetRealDirection(bool p_relative) const
{
	glm::vec3 result = glm::vec3();

	switch (m_direction)
	{
	case EDirection::X:
		result = p_relative ? m_originalTransform.GetWorldRight() : m_originalTransform.GetLocalRight();
		break;
	case EDirection::Y:
		result = p_relative ? m_originalTransform.GetWorldUp() : m_originalTransform.GetLocalUp();
		break;
	case EDirection::Z:
		result = p_relative ? m_originalTransform.GetWorldForward() : m_originalTransform.GetLocalForward();
		break;
	}

	return result;
}

glm::vec2 AmberEditor::Core::GizmoBehavior::GetScreenDirection(const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec2& p_viewSize) const
{
	glm::vec3 start = m_originalTransform.GetWorldPosition();
	glm::vec3 end = m_originalTransform.GetWorldPosition() + GetRealDirection(true) * 0.01f;

	glm::vec2 start2D = glm::vec2();
	{
		glm::vec4 clipSpacePos = p_projectionMatrix * (p_viewMatrix * glm::vec4{ start.x, start.y, start.z, 1.0f });
		glm::vec3 ndcSpacePos = glm::vec3{ clipSpacePos.x, clipSpacePos.y, clipSpacePos.z } / clipSpacePos.w;
		glm::vec2 windowSpacePos = ((glm::vec2{ ndcSpacePos.x, ndcSpacePos.y } + 1.0f) / 2.0f);
		windowSpacePos.x *= p_viewSize.x;
		windowSpacePos.y *= p_viewSize.y;
		start2D = windowSpacePos;
	}

	glm::vec2 end2D = glm::vec2();
	{
		glm::vec4 clipSpacePos = p_projectionMatrix * (p_viewMatrix * glm::vec4{ end.x, end.y, end.z, 1.0f });
		glm::vec3 ndcSpacePos = glm::vec3{ clipSpacePos.x, clipSpacePos.y, clipSpacePos.z } / clipSpacePos.w;
		glm::vec2 windowSpacePos = ((glm::vec2{ ndcSpacePos.x, ndcSpacePos.y } + 1.0f) / 2.0f);
		windowSpacePos.x *= p_viewSize.x;
		windowSpacePos.y *= p_viewSize.y;
		end2D = windowSpacePos;
	}

	glm::vec2 result = end2D - start2D;

	// Screen coordinates are reversed, so the Y axis is inverted.
	result.y *= -1;

	return glm::normalize(result);
}

void AmberEditor::Core::GizmoBehavior::ApplyTranslation(const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec3& p_cameraPosition, const glm::vec2& p_viewSize)
{
	glm::vec3 mouseRay = glm::normalize(GetMouseRay(m_currentMouse, p_viewMatrix, p_projectionMatrix, p_viewSize));

	const glm::vec3 planeTangent = glm::cross(GetRealDirection(true), (m_target ? m_target->Transform.GetWorldPosition() : m_targetTransform->GetWorldPosition()) - p_cameraPosition);
	const glm::vec3 planeNormal = glm::cross(GetRealDirection(true), planeTangent);

	glm::vec3 direction = GetRealDirection(true);

	glm::vec3 planePoint = m_originalTransform.GetWorldPosition();

	const float rayDotNormal = glm::dot(mouseRay, planeNormal);

	if (std::abs(rayDotNormal) <= 0.001f)
	{
		return;
	}

	const float distance = glm::dot(planePoint - p_cameraPosition, planeNormal) / rayDotNormal;

	if (distance < 0.0f)
	{
		return;
	}

	glm::vec3 point = p_cameraPosition + mouseRay * distance;

	if (m_firstPick)
	{
		m_initialOffset = m_originalTransform.GetWorldPosition() - point;
		m_firstPick = false;
	}

	glm::vec3 translationVector = point - planePoint + m_initialOffset;

	float translationCoefficient = glm::dot(translationVector, direction);

	if (IsSnappedBehaviorEnabled())
	{
		translationCoefficient = SnapValue(translationCoefficient, Settings::EditorSettings::TRANSLATION_SNAP_UNIT);
	}

	glm::vec3 projectedPoint = planePoint + direction * translationCoefficient;

	if (m_target)
	{
		m_target->Transform.SetWorldPosition(projectedPoint);
	}
	else
	{
		m_targetTransform->SetWorldPosition(projectedPoint);
	}
}

void AmberEditor::Core::GizmoBehavior::ApplyRotation(const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec2& p_viewSize) const
{
	float unitsPerPixel = 0.2f;
	glm::quat originRotation = m_originalTransform.GetWorldRotation();

	glm::vec2 screenDirection = GetScreenDirection(p_viewMatrix, p_projectionMatrix, p_viewSize);
	screenDirection = glm::vec2(-screenDirection.y, screenDirection.x);

	glm::vec2 totalDisplacement = m_currentMouse - m_originMouse;
	float rotationCoefficient = glm::dot(totalDisplacement, screenDirection) * unitsPerPixel;

	if (IsSnappedBehaviorEnabled())
	{
		rotationCoefficient = SnapValue(rotationCoefficient, Settings::EditorSettings::ROTATION_SNAP_UNIT);
	}

	glm::quat rotationToApply = glm::quat(glm::radians(GetFakeDirection() * rotationCoefficient));

	if (m_target)
	{
		m_target->Transform.SetWorldRotation(originRotation * rotationToApply);
	}
	else
	{
		m_targetTransform->SetWorldRotation(originRotation * rotationToApply);
	}
}

void AmberEditor::Core::GizmoBehavior::ApplyScale(const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec2& p_viewSize) const
{
	float unitsPerPixel = 0.01f;
	glm::vec3 originScale = m_originalTransform.GetWorldScale();

	glm::vec2 screenDirection = GetScreenDirection(p_viewMatrix, p_projectionMatrix, p_viewSize);

	glm::vec2 totalDisplacement = m_currentMouse - m_originMouse;
	float scaleCoefficient = glm::dot(totalDisplacement, screenDirection) * unitsPerPixel;

	if (IsSnappedBehaviorEnabled())
	{
		scaleCoefficient = SnapValue(scaleCoefficient, Settings::EditorSettings::SCALING_SNAP_UNIT);
	}

	glm::vec3 newScale = originScale + GetFakeDirection() * scaleCoefficient;

	// Prevent the scale from being negative.
	newScale.x = std::max(newScale.x, 0.0001f);
	newScale.y = std::max(newScale.y, 0.0001f);
	newScale.z = std::max(newScale.z, 0.0001f);

	if (m_target)
	{
		m_target->Transform.SetWorldScale(newScale);
	}
	else
	{
		m_targetTransform->SetWorldScale(newScale);
	}
}

void AmberEditor::Core::GizmoBehavior::ApplyOperation(const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec3& p_cameraPosition, const glm::vec2& p_viewSize)
{
	switch (m_currentOperation)
	{
	case EGizmoOperation::TRANSLATE:
		ApplyTranslation(p_viewMatrix, p_projectionMatrix, p_cameraPosition, p_viewSize);
		break;

	case EGizmoOperation::ROTATE:
		ApplyRotation(p_viewMatrix, p_projectionMatrix, p_viewSize);
		break;

	case EGizmoOperation::SCALE:
		ApplyScale(p_viewMatrix, p_projectionMatrix, p_viewSize);
		break;
	}
}

void AmberEditor::Core::GizmoBehavior::SetCurrentMouse(const glm::vec2& p_mousePosition)
{
	if (m_firstMouse)
	{
		m_currentMouse = m_originMouse = p_mousePosition;
		m_firstMouse = false;
	}
	else
	{
		m_currentMouse = p_mousePosition;
	}
}

bool AmberEditor::Core::GizmoBehavior::IsPicking() const
{
	return m_target || m_targetTransform;
}

AmberEditor::Core::GizmoBehavior::EDirection AmberEditor::Core::GizmoBehavior::GetDirection() const
{
	return m_direction;
}

glm::vec3 AmberEditor::Core::GizmoBehavior::GetMouseRay(const glm::vec2& p_mousePos, const glm::mat4& p_viewMatrix, const glm::mat4& p_projectionMatrix, const glm::vec2& p_viewSize)
{
	float x = 2.0f * (p_mousePos.x / p_viewSize.x) - 1.0f;
	float y = 1.0f - 2.0f * (p_mousePos.y / p_viewSize.y);

	glm::mat4 inverseView = glm::inverse(p_viewMatrix);
	glm::mat4 inverseProjection = glm::inverse(p_projectionMatrix);

	glm::mat4 inverseViewProjection = inverseView * inverseProjection;

	glm::vec4 nearestPoint = inverseViewProjection * glm::vec4(x, y, -1.0f, 1.0f);
	glm::vec4 farthestPoint = inverseViewProjection * glm::vec4(x, y, 1.0f, 1.0f);

	return glm::vec3(farthestPoint.x, farthestPoint.y, farthestPoint.z) * nearestPoint.w - glm::vec3(nearestPoint.x, nearestPoint.y, nearestPoint.z) * farthestPoint.w;
}
