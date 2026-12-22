#include "Amberpch.h"

#include "AmberPhysics/Entities/PhysicalObject.h"

#include "AmberDebug/Assertion.h"
#include "AmberPhysics/Tools/Conversion.h"

AmberTools::Eventing::Event<AmberPhysics::Entities::PhysicalObject&> AmberPhysics::Entities::PhysicalObject::CREATED_EVENT;
AmberTools::Eventing::Event<AmberPhysics::Entities::PhysicalObject&> AmberPhysics::Entities::PhysicalObject::DESTROYED_EVENT;
AmberTools::Eventing::Event<btRigidBody&> AmberPhysics::Entities::PhysicalObject::CONSIDER_EVENT;
AmberTools::Eventing::Event<btRigidBody&> AmberPhysics::Entities::PhysicalObject::UNCONSIDER_EVENT;
AmberTools::Eventing::Event<btRigidBody&> AmberPhysics::Entities::PhysicalObject::WAKE_CONTACTS_EVENT;

AmberPhysics::Entities::PhysicalObject::PhysicalObject() :
m_transform(new AmberMaths::Transform()),
m_internalTransform(true)
{
}

AmberPhysics::Entities::PhysicalObject::PhysicalObject(AmberMaths::Transform& p_transform) :
m_transform(&p_transform),
m_internalTransform(false)
{
}

AmberPhysics::Entities::PhysicalObject::~PhysicalObject()
{
	DestroyBody();
	DESTROYED_EVENT.Invoke(*this);

	if (m_internalTransform)
	{
		delete m_transform;
	}
}

void AmberPhysics::Entities::PhysicalObject::Init()
{
	CREATED_EVENT.Invoke(*this);
	CreateBody({});
}

void AmberPhysics::Entities::PhysicalObject::AddForce(const glm::vec3& p_force)
{
	m_body->activate();
	m_body->applyCentralForce(Tools::Conversion::ToBtVector3(p_force));
}

void AmberPhysics::Entities::PhysicalObject::AddImpulse(const glm::vec3& p_impulse)
{
	m_body->activate();
	m_body->applyCentralImpulse(Tools::Conversion::ToBtVector3(p_impulse));
}

void AmberPhysics::Entities::PhysicalObject::ClearForces()
{
	m_body->clearForces();
}

void AmberPhysics::Entities::PhysicalObject::AddFlag(btCollisionObject::CollisionFlags p_flag)
{
	m_body->setCollisionFlags(m_body->getCollisionFlags() | p_flag);
}

void AmberPhysics::Entities::PhysicalObject::RemoveFlag(btCollisionObject::CollisionFlags p_flag)
{
	m_body->setCollisionFlags(m_body->getCollisionFlags() & ~p_flag);
}

float AmberPhysics::Entities::PhysicalObject::GetMass() const
{
	return m_mass;
}

const AmberPhysics::Entities::PhysicalObject::ECollisionDetectionMode& AmberPhysics::Entities::PhysicalObject::GetCollisionDetectionMode() const
{
	return m_collisionMode;
}

float AmberPhysics::Entities::PhysicalObject::GetBounciness() const
{
	return m_body->getRestitution();
}

float AmberPhysics::Entities::PhysicalObject::GetFriction() const
{
	return m_body->getFriction();
}

float AmberPhysics::Entities::PhysicalObject::GetRollingFriction() const
{
	return m_body->getRollingFriction();
}

glm::vec3 AmberPhysics::Entities::PhysicalObject::GetLinearVelocity() const
{
	return Tools::Conversion::ToVector3(m_body->getLinearVelocity());
}

glm::vec3 AmberPhysics::Entities::PhysicalObject::GetAngularVelocity() const
{
	return Tools::Conversion::ToVector3(m_body->getAngularVelocity());
}

glm::vec3 AmberPhysics::Entities::PhysicalObject::GetLinearFactor() const
{
	return Tools::Conversion::ToVector3(m_body->getLinearFactor());
}

glm::vec3 AmberPhysics::Entities::PhysicalObject::GetAngularFactor() const
{
	return Tools::Conversion::ToVector3(m_body->getAngularFactor());
}

bool AmberPhysics::Entities::PhysicalObject::IsTrigger() const
{
	return m_trigger;
}

bool AmberPhysics::Entities::PhysicalObject::IsKinematic() const
{
	return m_kinematic;
}

AmberPhysics::Entities::PhysicalObject::EActivationState AmberPhysics::Entities::PhysicalObject::GetActivationState() const
{
	return static_cast<EActivationState>(m_body->getActivationState());
}

AmberMaths::Transform& AmberPhysics::Entities::PhysicalObject::GetTransform()
{
	return *m_transform;
}

void AmberPhysics::Entities::PhysicalObject::SetMass(float p_mass)
{
	m_mass = p_mass;
	ApplyInertia();
}

void AmberPhysics::Entities::PhysicalObject::SetCollisionDetectionMode(ECollisionDetectionMode p_mode)
{
	m_collisionMode = p_mode;

	switch (m_collisionMode)
	{
	case ECollisionDetectionMode::DISCRETE:
		m_body->setCcdMotionThreshold(std::numeric_limits<float>::max());
		m_body->setCcdSweptSphereRadius(0.0f);
		break;
	case ECollisionDetectionMode::CONTINUOUS:
	{
		// The swept sphere has to fit inside the shape, its radius is the smallest half extent of the shape.
		btVector3 minimum;
		btVector3 maximum;
		m_shape->getAabb(btTransform::getIdentity(), minimum, maximum);
		const btVector3 halfExtents = (maximum - minimum) * 0.5f;

		m_body->setCcdMotionThreshold(static_cast<btScalar>(1e-7));
		m_body->setCcdSweptSphereRadius(std::min({ halfExtents.x(), halfExtents.y(), halfExtents.z() }));
		break;
	}
	}
}

void AmberPhysics::Entities::PhysicalObject::SetBounciness(float p_bounciness)
{
	m_body->activate();
	m_body->setRestitution(p_bounciness);
}

void AmberPhysics::Entities::PhysicalObject::SetFriction(float p_friction)
{
	m_body->setFriction(p_friction);

	// What rests on this body has to wake up too, it may start to slide.
	WAKE_CONTACTS_EVENT.Invoke(*m_body);
}

void AmberPhysics::Entities::PhysicalObject::SetRollingFriction(float p_rollingFriction)
{
	m_body->setRollingFriction(p_rollingFriction);

	// What rests on this body has to wake up too, it may start to roll.
	WAKE_CONTACTS_EVENT.Invoke(*m_body);
}

void AmberPhysics::Entities::PhysicalObject::SetLinearVelocity(const glm::vec3& p_linearVelocity)
{
	m_body->activate();
	m_body->setLinearVelocity(Tools::Conversion::ToBtVector3(p_linearVelocity));
}

void AmberPhysics::Entities::PhysicalObject::SetAngularVelocity(const glm::vec3& p_angularVelocity)
{
	m_body->activate();
	m_body->setAngularVelocity(Tools::Conversion::ToBtVector3(p_angularVelocity));
}

void AmberPhysics::Entities::PhysicalObject::SetLinearFactor(const glm::vec3& p_linearFactor)
{
	m_body->activate();
	m_body->setLinearFactor(Tools::Conversion::ToBtVector3(p_linearFactor));
}

void AmberPhysics::Entities::PhysicalObject::SetAngularFactor(const glm::vec3& p_angularFactor)
{
	m_body->activate();
	m_body->setAngularFactor(Tools::Conversion::ToBtVector3(p_angularFactor));
}

void AmberPhysics::Entities::PhysicalObject::SetTrigger(bool p_trigger)
{
	if (p_trigger)
	{
		AddFlag(btCollisionObject::CF_NO_CONTACT_RESPONSE);
	}
	else
	{
		RemoveFlag(btCollisionObject::CF_NO_CONTACT_RESPONSE);
	}

	m_trigger = p_trigger;

	// What rests on this body has to wake up, it may fall through it.
	WAKE_CONTACTS_EVENT.Invoke(*m_body);
}

void AmberPhysics::Entities::PhysicalObject::SetKinematic(bool p_kinematic)
{
	m_kinematic = p_kinematic;

	if (m_kinematic)
	{
		ClearForces();
		SetLinearVelocity(glm::vec3(0.0f));
		SetAngularVelocity(glm::vec3(0.0f));
	}

	RecreateBody();
}

void AmberPhysics::Entities::PhysicalObject::SetActivationState(EActivationState p_activationState)
{
	m_body->setActivationState(static_cast<int>(p_activationState));
}

void AmberPhysics::Entities::PhysicalObject::SetEnabled(bool p_enabled)
{
	m_enabled = p_enabled;

	if (!m_enabled)
	{
		Unconsider();
	}
	else
	{
		Consider();
	}
}

bool AmberPhysics::Entities::PhysicalObject::IsEnabled() const
{
	return m_enabled;
}

void AmberPhysics::Entities::PhysicalObject::UpdateBtTransform()
{
	const glm::vec3 position = m_transform->GetWorldPosition();
	const glm::quat rotation = m_transform->GetWorldRotation();

	const bool positionChanged = position != m_previousPosition;
	const bool rotationChanged = rotation != m_previousRotation;

	if (positionChanged || rotationChanged)
	{
		// Only what was changed is taken from the transform, the rest of it is an interpolated pose.
		if (positionChanged)
		{
			m_bodyPosition = position;
		}

		if (rotationChanged)
		{
			m_bodyRotation = rotation;
		}

		m_previousPosition = position;
		m_previousRotation = rotation;

		// A kinematic body reads its transform from the motion state.
		const btTransform transform(Tools::Conversion::ToBtQuaternion(m_bodyRotation), Tools::Conversion::ToBtVector3(m_bodyPosition));
		m_body->setWorldTransform(transform);
		m_motion->setWorldTransform(transform);

		// Forced, otherwise Bullet ignores the activation of a kinematic body.
		m_body->activate(true);
	}

	if (glm::distance(m_transform->GetWorldScale(), m_previousScale) >= 0.01f)
	{
		m_previousScale = m_transform->GetWorldScale();
		SetLocalScaling({ abs(m_previousScale.x), abs(m_previousScale.y), abs(m_previousScale.z) });
		RecreateBody();
	}
}

void AmberPhysics::Entities::PhysicalObject::StoreBodyTransform()
{
	if (!m_kinematic)
	{
		m_previousBodyPosition = m_bodyPosition;
		m_previousBodyRotation = m_bodyRotation;

		const btTransform& result = m_body->getWorldTransform();
		m_bodyPosition = Tools::Conversion::ToVector3(result.getOrigin());
		m_bodyRotation = Tools::Conversion::ToQuaternion(result.getRotation());
	}
	else
	{
		// A kinematic body is only awake for the steps where it moved, otherwise the bodies resting on it could never sleep.
		m_body->setLinearVelocity(btVector3(0.0f, 0.0f, 0.0f));
		m_body->setAngularVelocity(btVector3(0.0f, 0.0f, 0.0f));
		SetActivationState(EActivationState::SLEEPING);
	}
}

void AmberPhysics::Entities::PhysicalObject::UpdateTransform(float p_alpha)
{
	const bool hasBodyMoved = m_bodyPosition != m_previousBodyPosition || m_bodyRotation != m_previousBodyRotation;

	// One more update is done after the last movement, so that the transform ends exactly on the pose of the body.
	if (m_kinematic || (!hasBodyMoved && m_isTransformUpToDate))
	{
		return;
	}

	m_isTransformUpToDate = !hasBodyMoved;

	// A pose set on the transform since the last step (from a collision callback for example) is kept, the body takes it at the next step.
	const bool positionChanged = m_transform->GetWorldPosition() != m_previousPosition;
	const bool rotationChanged = m_transform->GetWorldRotation() != m_previousRotation;

	if (!positionChanged)
	{
		m_transform->SetWorldPosition(glm::mix(m_previousBodyPosition, m_bodyPosition, p_alpha));
		m_previousPosition = m_transform->GetWorldPosition();
	}

	if (!rotationChanged)
	{
		m_transform->SetWorldRotation(glm::slerp(m_previousBodyRotation, m_bodyRotation, p_alpha));
		m_previousRotation = m_transform->GetWorldRotation();
	}
}

void AmberPhysics::Entities::PhysicalObject::RecreateBody()
{
	CreateBody(DestroyBody());
}

void AmberPhysics::Entities::PhysicalObject::ApplyInertia()
{
	m_body->setMassProps(m_kinematic ? 0.0f : std::max(0.0000001f, m_mass), m_kinematic ? btVector3(0.0f, 0.0f, 0.0f) : CalculateInertia());
}

void AmberPhysics::Entities::PhysicalObject::Consider()
{
	if (!m_considered)
	{
		m_considered = true;
		CONSIDER_EVENT.Invoke(*m_body);
	}
}

void AmberPhysics::Entities::PhysicalObject::Unconsider()
{
	if (m_considered)
	{
		m_considered = false;
		UNCONSIDER_EVENT.Invoke(*m_body);
	}
}

void AmberPhysics::Entities::PhysicalObject::CreateBody(const Settings::BodySettings& p_bodySettings)
{
	AE_ASSERT(m_shape != nullptr, "The collision shape must be created before the body");

	m_motion = std::make_unique<btDefaultMotionState>(Tools::Conversion::ToBtTransform(*m_transform));

	// The body starts on the pose of the transform, there is nothing to interpolate before its first step.
	m_previousPosition = m_transform->GetWorldPosition();
	m_previousRotation = m_transform->GetWorldRotation();
	m_bodyPosition = m_previousPosition;
	m_bodyRotation = m_previousRotation;
	m_previousBodyPosition = m_previousPosition;
	m_previousBodyRotation = m_previousRotation;

	m_body = std::make_unique<btRigidBody>(btRigidBody::btRigidBodyConstructionInfo{ 0.0f, m_motion.get(), m_shape.get(), btVector3(0.0f, 0.0f, 0.0f) });

	ApplyInertia();

	m_body->setRestitution(p_bodySettings.Restitution);
	m_body->setFriction(p_bodySettings.Friction);
	m_body->setRollingFriction(p_bodySettings.RollingFriction);
	m_body->setLinearVelocity(p_bodySettings.LinearVelocity);
	m_body->setAngularVelocity(p_bodySettings.AngularVelocity);
	m_body->setLinearFactor(p_bodySettings.LinearFactor);
	m_body->setAngularFactor(p_bodySettings.AngularFactor);
	m_body->setUserPointer(this);

	// A capsule is only slowed down when it rolls around its own axis.
	m_body->setAnisotropicFriction(m_shape->getAnisotropicRollingFrictionDirection(), btCollisionObject::CF_ANISOTROPIC_ROLLING_FRICTION);

	// Bullet's default values (0.8 and 1.0) put to sleep bodies that are still visibly moving.
	m_body->setSleepingThresholds(0.1f, 0.1f);

	SetCollisionDetectionMode(m_collisionMode);

	AddFlag(btCollisionObject::CF_CUSTOM_MATERIAL_CALLBACK);

	if (m_kinematic)
	{
		AddFlag(btCollisionObject::CF_KINEMATIC_OBJECT);
	}

	if (p_bodySettings.IsTrigger)
	{
		AddFlag(btCollisionObject::CF_NO_CONTACT_RESPONSE);
	}

	if (m_enabled)
	{
		Consider();
	}
}

AmberPhysics::Settings::BodySettings AmberPhysics::Entities::PhysicalObject::DestroyBody()
{
	Settings::BodySettings result
	{
		m_body->getLinearVelocity(),
		m_body->getAngularVelocity(),
		m_body->getLinearFactor(),
		m_body->getAngularFactor(),
		GetBounciness(),
		GetFriction(),
		GetRollingFriction(),
		IsTrigger(),
		IsKinematic()
	};

	Unconsider();

	m_body.reset();
	m_motion.reset();

	return result;
}

btVector3 AmberPhysics::Entities::PhysicalObject::CalculateInertia() const
{
	btVector3 result = { 0.0f, 0.0f, 0.0f };

	if (m_mass != 0.0f)
	{
		m_shape->calculateLocalInertia(m_mass, result);
	}

	return result;
}

btRigidBody& AmberPhysics::Entities::PhysicalObject::GetBody()
{
	return *m_body;
}
