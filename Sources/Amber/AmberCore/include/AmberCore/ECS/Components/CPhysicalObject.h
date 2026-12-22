#pragma once

#include "AmberCore/ECS/Components/AComponent.h"
#include "AmberDebug/Assertion.h"
#include "AmberPhysics/Entities/PhysicalObject.h"

namespace AmberCore::ECS { class Actor; }

namespace AmberCore::ECS::Components
{
	class CPhysicalObject : public AComponent
	{
	public:
		CPhysicalObject(ECS::Actor& p_owner);

		void AddForce(const glm::vec3& p_force);

		void AddImpulse(const glm::vec3& p_impulse);

		void ClearForces();

		float GetMass() const;

		AmberPhysics::Entities::PhysicalObject::ECollisionDetectionMode GetCollisionDetectionMode() const;

		float GetBounciness() const;

		float GetFriction() const;

		float GetRollingFriction() const;

		glm::vec3 GetLinearVelocity() const;

		glm::vec3 GetAngularVelocity() const;

		glm::vec3 GetLinearFactor() const;

		glm::vec3 GetAngularFactor() const;

		bool IsTrigger() const;

		bool IsKinematic() const;

		AmberPhysics::Entities::PhysicalObject::EActivationState GetActivationState() const;

		void SetMass(float p_mass);

		void SetCollisionDetectionMode(AmberPhysics::Entities::PhysicalObject::ECollisionDetectionMode p_mode);

		void SetBounciness(float p_bounciness);

		void SetFriction(float p_friction);

		void SetRollingFriction(float p_rollingFriction);

		void SetLinearVelocity(const glm::vec3& p_linearVelocity);

		void SetAngularVelocity(const glm::vec3& p_angularVelocity);

		void SetLinearFactor(const glm::vec3& p_linearFactor);

		void SetAngularFactor(const glm::vec3& p_angularFactor);

		void SetTrigger(bool p_trigger);

		void SetKinematic(bool p_kinematic);

		void SetActivationState(AmberPhysics::Entities::PhysicalObject::EActivationState p_activationState);

		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		virtual void OnInspector(AmberUI::WidgetContainer& p_root) override;
		virtual void OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components) override;

	protected:
		template <typename T> T& GetPhysicalObjectAs() const
		{
			AE_ASSERT(dynamic_cast<T*>(m_physicalObject.get()) != nullptr, "The physical object is not of the requested type");

			return *static_cast<T*>(m_physicalObject.get());
		}

		void Init();
		void BindListener();

	private:
		virtual void OnEnable() override;
		virtual void OnDisable() override;

	public:
		AmberTools::Eventing::Event<CPhysicalObject&> CollisionEnterEvent;
		AmberTools::Eventing::Event<CPhysicalObject&> CollisionStayEvent;
		AmberTools::Eventing::Event<CPhysicalObject&> CollisionExitEvent;

		AmberTools::Eventing::Event<CPhysicalObject&> TriggerEnterEvent;
		AmberTools::Eventing::Event<CPhysicalObject&> TriggerStayEvent;
		AmberTools::Eventing::Event<CPhysicalObject&> TriggerExitEvent;

	protected:
		std::unique_ptr<AmberPhysics::Entities::PhysicalObject> m_physicalObject;
	};
}
