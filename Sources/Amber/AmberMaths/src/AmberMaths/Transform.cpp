#include "Amberpch.h"

#include "AmberMaths/Transform.h"

AmberMaths::Transform::Transform(const glm::vec3& p_localPosition, const glm::vec3& p_localRotation, const glm::vec3& p_localScale) :
m_localPosition(0.0f),
m_localRotationEuler(0.0f),
m_localScale(1.0f),
m_worldPosition(0.0f),
m_worldRotationEuler(0.0f),
m_worldScale(1.0f),
m_localMatrix(1.0f),
m_worldMatrix(1.0f),
m_worldRotation(1.0f, 0.0f, 0.0f, 0.0f),
m_localRotation(1.0f, 0.0f, 0.0f, 0.0f),
m_parent(nullptr),
m_notificationHandlerID(-1)
{
	GenerateMatricesLocal(p_localPosition, p_localRotation, p_localScale);
}

AmberMaths::Transform::Transform(const Transform& p_other) :
Transform(p_other.m_worldPosition, p_other.m_worldRotationEuler, p_other.m_worldScale)
{
}

AmberMaths::Transform& AmberMaths::Transform::operator=(const Transform& p_other)
{
	GenerateMatricesWorld(p_other.m_worldPosition, p_other.m_worldRotationEuler, p_other.m_worldScale);

	return *this;
}

AmberMaths::Transform::~Transform()
{
	Notifier.NotifyChildren(TransformNotifier::ENotification::TRANSFORM_DESTROYED);

	if (m_parent != nullptr)
	{
		m_parent->Notifier.RemoveNotificationHandler(m_notificationHandlerID);
	}
}

void AmberMaths::Transform::GenerateMatricesWorld(const glm::vec3& p_position, const glm::vec3& p_rotation, const glm::vec3& p_scale)
{
	glm::mat4 positionMatrix(1.0f);
	glm::mat4 rotationMatrix(1.0f);
	glm::mat4 scaleMatrix(1.0f);

	glm::mat4 rotationX(1.0f);
	rotationX = glm::rotate(rotationX, glm::radians(p_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));

	glm::mat4 rotationY(1.0f);
	rotationY = glm::rotate(rotationY, glm::radians(p_rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));

	glm::mat4 rotationZ(1.0f);
	rotationZ = glm::rotate(rotationZ, glm::radians(p_rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));

	rotationMatrix = rotationZ * rotationY * rotationX;

	m_worldMatrix = glm::translate(positionMatrix, p_position) * rotationMatrix * glm::scale(scaleMatrix, p_scale);
	m_worldPosition = p_position;
	m_worldRotationEuler = p_rotation;
	m_worldScale = p_scale;
	m_worldRotation = glm::quat_cast(rotationMatrix);

	UpdateLocalMatrix();
}

void AmberMaths::Transform::GenerateMatricesLocal(const glm::vec3& p_position, const glm::vec3& p_rotation, const glm::vec3& p_scale)
{
	glm::mat4 positionMatrix(1.0f);
	glm::mat4 rotationMatrix(1.0f);
	glm::mat4 scaleMatrix(1.0f);

	glm::mat4 rotationX(1.0f);
	rotationX = glm::rotate(rotationX, glm::radians(p_rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));

	glm::mat4 rotationY(1.0f);
	rotationY = glm::rotate(rotationY, glm::radians(p_rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));

	glm::mat4 rotationZ(1.0f);
	rotationZ = glm::rotate(rotationZ, glm::radians(p_rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));

	rotationMatrix = rotationZ * rotationY * rotationX;

	m_localMatrix = glm::translate(positionMatrix, p_position) * rotationMatrix * glm::scale(scaleMatrix, p_scale);
	m_localPosition = p_position;
	m_localRotationEuler = p_rotation;
	m_localScale = p_scale;
	m_localRotation = glm::quat_cast(rotationMatrix);

	UpdateWorldMatrix();
}

void AmberMaths::Transform::GenerateMatricesLocal(const glm::vec3& p_position, const glm::quat& p_rotation, const glm::vec3& p_scale)
{
	const glm::mat4 positionMatrix = glm::translate(glm::mat4(1.0f), p_position);
	const glm::mat4 rotationMatrix = glm::mat4_cast(glm::normalize(p_rotation));
	const glm::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), p_scale);

	m_localMatrix = positionMatrix * rotationMatrix * scaleMatrix;
	m_localPosition = p_position;
	m_localRotationEuler = GetClosestRotationEuler(p_rotation, m_localRotationEuler);
	m_localScale = p_scale;
	m_localRotation = p_rotation;

	UpdateWorldMatrix();
}

void AmberMaths::Transform::UpdateWorldMatrix()
{
	m_worldMatrix = HasParent() ? m_parent->m_worldMatrix * m_localMatrix : m_localMatrix;
	PreDecomposeWorldMatrix();

	Notifier.NotifyChildren(TransformNotifier::ENotification::TRANSFORM_CHANGED);
}

void AmberMaths::Transform::UpdateLocalMatrix()
{
	m_localMatrix = HasParent() ? glm::inverse(m_parent->m_worldMatrix) * m_worldMatrix : m_worldMatrix;
	PreDecomposeLocalMatrix();

	Notifier.NotifyChildren(TransformNotifier::ENotification::TRANSFORM_CHANGED);
}

bool AmberMaths::Transform::HasParent() const
{
	return m_parent != nullptr;
}

void AmberMaths::Transform::TranslateLocal(const glm::vec3& p_translation)
{
	SetLocalPosition(m_localPosition + p_translation);
}

void AmberMaths::Transform::RotateLocal(const glm::vec3& p_rotation)
{
	SetLocalRotationEuler(m_localRotationEuler + p_rotation);
}

void AmberMaths::Transform::ScaleLocal(const glm::vec3& p_scale)
{
	SetLocalScale(m_localScale * p_scale);
}

void AmberMaths::Transform::SetParent(Transform& p_parent, bool p_keepWorldTransform)
{
	if (m_parent != nullptr)
	{
		m_parent->Notifier.RemoveNotificationHandler(m_notificationHandlerID);
	}

	m_parent = &p_parent;

	m_notificationHandlerID = m_parent->Notifier.AddNotificationHandler(std::bind(&Transform::NotificationHandler, this, std::placeholders::_1));

	// A parent with a null scale has no inverse, the local transform is kept.
	if (p_keepWorldTransform && glm::determinant(m_parent->m_worldMatrix) != 0.0f)
	{
		UpdateLocalMatrix();
	}
	else
	{
		UpdateWorldMatrix();
	}
}

bool AmberMaths::Transform::RemoveParent(bool p_keepWorldTransform)
{
	if (m_parent != nullptr)
	{
		m_parent->Notifier.RemoveNotificationHandler(m_notificationHandlerID);
		m_parent = nullptr;

		if (p_keepWorldTransform)
		{
			UpdateLocalMatrix();
		}
		else
		{
			UpdateWorldMatrix();
		}

		return true;
	}

	return false;
}

void AmberMaths::Transform::NotificationHandler(TransformNotifier::ENotification p_notification)
{
	switch (p_notification)
	{
	case TransformNotifier::ENotification::TRANSFORM_CHANGED:
		UpdateWorldMatrix();
		break;

	case TransformNotifier::ENotification::TRANSFORM_DESTROYED:
		GenerateMatricesLocal(m_worldPosition, m_worldRotationEuler, m_worldScale);
		m_parent = nullptr;
		UpdateWorldMatrix();
		break;
	}
}

void AmberMaths::Transform::SetLocalPosition(const glm::vec3& p_newPosition)
{
	GenerateMatricesLocal(p_newPosition, m_localRotationEuler, m_localScale);
}

void AmberMaths::Transform::SetLocalRotationEuler(const glm::vec3& p_newRotation)
{
	GenerateMatricesLocal(m_localPosition, p_newRotation, m_localScale);
}

void AmberMaths::Transform::SetLocalRotation(const glm::quat& p_newRotation)
{
	GenerateMatricesLocal(m_localPosition, GetClosestRotationEuler(p_newRotation, m_localRotationEuler), m_localScale);
}

void AmberMaths::Transform::SetLocalScale(const glm::vec3& p_newScale)
{
	GenerateMatricesLocal(m_localPosition, m_localRotationEuler, p_newScale);
}

void AmberMaths::Transform::SetWorldPosition(const glm::vec3& p_newPosition)
{
	GenerateMatricesWorld(p_newPosition, m_worldRotationEuler, m_worldScale);
}

void AmberMaths::Transform::SetWorldRotationEuler(const glm::vec3& p_newRotation)
{
	GenerateMatricesWorld(m_worldPosition, p_newRotation, m_worldScale);
}

void AmberMaths::Transform::SetWorldRotation(const glm::quat& p_newRotation)
{
	GenerateMatricesWorld(m_worldPosition, GetClosestRotationEuler(p_newRotation, m_worldRotationEuler), m_worldScale);
}

void AmberMaths::Transform::SetWorldScale(const glm::vec3& p_newScale)
{
	GenerateMatricesWorld(m_worldPosition, m_worldRotationEuler, p_newScale);
}

const glm::vec3& AmberMaths::Transform::GetLocalPosition() const
{
	return m_localPosition;
}

const glm::vec3& AmberMaths::Transform::GetLocalRotationEuler() const
{
	return m_localRotationEuler;
}

const glm::quat& AmberMaths::Transform::GetLocalRotation() const
{
	return m_localRotation;
}

const glm::vec3& AmberMaths::Transform::GetLocalScale() const
{
	return m_localScale;
}

const glm::vec3& AmberMaths::Transform::GetWorldPosition() const
{
	return m_worldPosition;
}

const glm::vec3& AmberMaths::Transform::GetWorldRotationEuler() const
{
	return m_worldRotationEuler;
}

const glm::quat& AmberMaths::Transform::GetWorldRotation() const
{
	return m_worldRotation;
}

const glm::vec3& AmberMaths::Transform::GetWorldScale() const
{
	return m_worldScale;
}

glm::vec3 AmberMaths::Transform::GetWorldForward() const
{
	const glm::vec3 forward = m_worldRotation * glm::vec3(0.0f, 0.0f, 1.0f);

	return forward;
}

glm::vec3 AmberMaths::Transform::GetWorldUp() const
{
	return m_worldRotation * glm::vec3(0.0f, 1.0f, 0.0f);
}

glm::vec3 AmberMaths::Transform::GetWorldRight() const
{
	return m_worldRotation * glm::vec3(1.0f, 0.0f, 0.0f);
}

glm::vec3 AmberMaths::Transform::GetLocalForward() const
{
	const glm::vec3 forward = m_localRotation * glm::vec3(0.0f, 0.0f, 1.0f);

	return forward;
}

glm::vec3 AmberMaths::Transform::GetLocalUp() const
{
	return m_localRotation * glm::vec3(0.0f, 1.0f, 0.0f);
}

glm::vec3 AmberMaths::Transform::GetLocalRight() const
{
	return m_localRotation * glm::vec3(1.0f, 0.0f, 0.0f);
}

const glm::mat4& AmberMaths::Transform::GetLocalMatrix() const
{
	return m_localMatrix;
}

const glm::mat4& AmberMaths::Transform::GetWorldMatrix() const
{
	return m_worldMatrix;
}

void AmberMaths::Transform::PreDecomposeWorldMatrix()
{
	m_worldPosition.x = m_worldMatrix[3][0];
	m_worldPosition.y = m_worldMatrix[3][1];
	m_worldPosition.z = m_worldMatrix[3][2];

	glm::vec3 scaleX(m_worldMatrix[0][0], m_worldMatrix[0][1], m_worldMatrix[0][2]);
	glm::vec3 scaleY(m_worldMatrix[1][0], m_worldMatrix[1][1], m_worldMatrix[1][2]);
	glm::vec3 scaleZ(m_worldMatrix[2][0], m_worldMatrix[2][1], m_worldMatrix[2][2]);

	m_worldScale.x = glm::length(scaleX);
	m_worldScale.y = glm::length(scaleY);
	m_worldScale.z = glm::length(scaleZ);

	glm::vec3 rotationX(0.0f);
	glm::vec3 rotationY(0.0f);
	glm::vec3 rotationZ(0.0f);

	if (m_worldScale.x)
	{
		rotationX = (glm::vec3(m_worldMatrix[0][0], m_worldMatrix[0][1], m_worldMatrix[0][2]) / m_worldScale.x);
	}
	if (m_worldScale.y)
	{
		rotationY = (glm::vec3(m_worldMatrix[1][0], m_worldMatrix[1][1], m_worldMatrix[1][2]) / m_worldScale.y);
	}
	if (m_worldScale.z)
	{
		rotationZ = (glm::vec3(m_worldMatrix[2][0], m_worldMatrix[2][1], m_worldMatrix[2][2]) / m_worldScale.z);
	}

	const glm::mat3 worldRotationMatrix(rotationX.x, rotationX.y, rotationX.z,
										rotationY.x, rotationY.y, rotationY.z,
										rotationZ.x, rotationZ.y, rotationZ.z);

	m_worldRotation = glm::quat_cast(worldRotationMatrix);

	m_worldRotationEuler = GetClosestRotationEuler(m_worldRotation, m_worldRotationEuler);
}

void AmberMaths::Transform::PreDecomposeLocalMatrix()
{
	m_localPosition.x = m_localMatrix[3][0];
	m_localPosition.y = m_localMatrix[3][1];
	m_localPosition.z = m_localMatrix[3][2];

	glm::vec3 scaleX(m_localMatrix[0][0], m_localMatrix[0][1], m_localMatrix[0][2]);
	glm::vec3 scaleY(m_localMatrix[1][0], m_localMatrix[1][1], m_localMatrix[1][2]);
	glm::vec3 scaleZ(m_localMatrix[2][0], m_localMatrix[2][1], m_localMatrix[2][2]);

	m_localScale.x = glm::length(scaleX);
	m_localScale.y = glm::length(scaleY);
	m_localScale.z = glm::length(scaleZ);

	glm::vec3 rotationX(0.0f);
	glm::vec3 rotationY(0.0f);
	glm::vec3 rotationZ(0.0f);

	if (m_localScale.x)
	{
		rotationX = (glm::vec3(m_localMatrix[0][0], m_localMatrix[0][1], m_localMatrix[0][2]) / m_localScale.x);
	}
	if (m_localScale.y)
	{
		rotationY = (glm::vec3(m_localMatrix[1][0], m_localMatrix[1][1], m_localMatrix[1][2]) / m_localScale.y);
	}
	if (m_localScale.z)
	{
		rotationZ = (glm::vec3(m_localMatrix[2][0], m_localMatrix[2][1], m_localMatrix[2][2]) / m_localScale.z);
	}

	const glm::mat3 localRotationMatrix(rotationX.x, rotationX.y, rotationX.z,
										rotationY.x, rotationY.y, rotationY.z,
										rotationZ.x, rotationZ.y, rotationZ.z);

	m_localRotation = glm::quat_cast(localRotationMatrix);

	m_localRotationEuler = GetClosestRotationEuler(m_localRotation, m_localRotationEuler);
}

glm::vec3 AmberMaths::Transform::GetClosestRotationEuler(const glm::quat& p_rotation, const glm::vec3& p_previousRotationEuler)
{
	// A rotation can be written with several Euler angles, and glm::eulerAngles always returns the same ones (X and Z between -180 and 180, Y between -90 and 90).
	// A rotation of (0, 100, 0) would come back as (180, 80, 180): the inspector angles would jump and editing Y would then rotate the other way,
	// so we return the angles that are the closest to the previous ones.
	// Same idea as FRotator::GetEquivalentRotator and FRotator::SetClosestToMe in Unreal Engine (Math/Rotator.h):
	// https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/TRotator/GetEquivalentRotator
	// https://dev.epicgames.com/documentation/unreal-engine/API/Runtime/Core/TRotator/SetClosestToMe
	// Blender does the same in mat3_normalized_to_compatible_eul and compatible_eul ("uses 2 methods to retrieve eulers, and picks the closest"):
	// https://github.com/blender/blender/blob/v3.6.0/source/blender/blenlib/intern/math_rotation.c
	// Its rotate tool calls the variant with a rotation order (mat3_to_compatible_eulO) in ElementRotation_ex, with the current rotation as the previous angles:
	// https://github.com/blender/blender/blob/v3.6.0/source/blender/editors/transform/transform_mode.c
	glm::vec3 rotationEuler = glm::degrees(glm::eulerAngles(p_rotation));

	// The same rotation always has a second set of Euler angles: (x + 180, 180 - y, z + 180). For example (180, 80, 180) and (0, 100, 0) are the same rotation.
	glm::vec3 equivalentRotationEuler = glm::vec3(rotationEuler.x + 180.0f, 180.0f - rotationEuler.y, rotationEuler.z + 180.0f);

	// Add or remove full turns (360) to bring each angle next to the previous one.
	// For example an angle of 170 rotated by 20 comes back as -170: adding a full turn gives 190.
	rotationEuler -= 360.0f * glm::round((rotationEuler - p_previousRotationEuler) / 360.0f);
	equivalentRotationEuler -= 360.0f * glm::round((equivalentRotationEuler - p_previousRotationEuler) / 360.0f);

	if (glm::distance(rotationEuler, p_previousRotationEuler) <= glm::distance(equivalentRotationEuler, p_previousRotationEuler))
	{
		return rotationEuler;
	}

	return equivalentRotationEuler;
}
