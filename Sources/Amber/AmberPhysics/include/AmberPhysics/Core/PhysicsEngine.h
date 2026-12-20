#pragma once

#include <optional>

#include "AmberPhysics/Entities/PhysicalObject.h"
#include "AmberPhysics/Entities/RaycastHit.h"
#include "AmberPhysics/Settings/PhysicsSettings.h"

namespace AmberPhysics::Core
{
	class PhysicsEngine
	{
	public:
		PhysicsEngine(const Settings::PhysicsSettings& p_settings);
		~PhysicsEngine() = default;

		void Update(float p_deltaTime);
		void InterpolateTransforms(float p_alpha);

		std::optional<Entities::RaycastHit> Raycast(glm::vec3 p_origin, glm::vec3 p_direction, float p_distance);

		void SetGravity(const glm::vec3& p_gravity);

		glm::vec3 GetGravity() const;

	private:
		void PreUpdate();
		void PostUpdate();

		void ListenToPhysicalObjects();

		void Consider(Entities::PhysicalObject& p_toConsider);
		void Unconsider(Entities::PhysicalObject& p_toUnconsider);

		void Consider(btRigidBody& p_toConsider);
		void Unconsider(btRigidBody& p_toUnconsider);
		void WakeContacts(btRigidBody& p_body);

		void ResetCollisionEvents();
		void CheckCollisionStopEvents();
		void SendCollisionStayEvents();
		bool AreInContact(Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second);

		static bool CollisionCallback(btManifoldPoint& p_manifoldPoint, const btCollisionObjectWrapper* p_object1, int p_id1, int p_index1, const btCollisionObjectWrapper* p_object2, int p_id2, int p_index2);
		void SetCollisionCallback();

	private:
		// The members are destroyed in reverse order, Bullet needs the world to be destroyed first.
		std::unique_ptr<btCollisionConfiguration> m_collisionConfig;
		std::unique_ptr<btDispatcher> m_dispatcher;
		std::unique_ptr<btBroadphaseInterface> m_broadphase;
		std::unique_ptr<btConstraintSolver> m_solver;
		std::unique_ptr<btDynamicsWorld> m_world;

		static std::map<std::pair<Entities::PhysicalObject*, Entities::PhysicalObject*>, bool> COLLISION_EVENTS;
		std::vector<std::reference_wrapper<Entities::PhysicalObject>> m_physicalObjects;
	};
}
