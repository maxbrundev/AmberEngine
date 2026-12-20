#include "Amberpch.h"

#include "AmberPhysics/Core/PhysicsEngine.h"

#include "AmberDebug/Logger.h"
#include "AmberPhysics/Entities/PhysicalObject.h"
#include "AmberPhysics/Tools/Conversion.h"

std::map<std::pair<AmberPhysics::Entities::PhysicalObject*, AmberPhysics::Entities::PhysicalObject*>, bool> AmberPhysics::Core::PhysicsEngine::COLLISION_EVENTS;

AmberPhysics::Core::PhysicsEngine::PhysicsEngine(const Settings::PhysicsSettings& p_settings)
{
	m_collisionConfig = std::make_unique<btDefaultCollisionConfiguration>();
	m_dispatcher = std::make_unique<btCollisionDispatcher>(m_collisionConfig.get());
	m_broadphase = std::make_unique<btDbvtBroadphase>();
	m_solver = std::make_unique<btSequentialImpulseConstraintSolver>();
	m_world = std::make_unique<btDiscreteDynamicsWorld>(m_dispatcher.get(), m_broadphase.get(), m_solver.get(), m_collisionConfig.get());

	m_world->setGravity(Tools::Conversion::ToBtVector3(p_settings.Gravity));

	ListenToPhysicalObjects();
	SetCollisionCallback();
}

void AmberPhysics::Core::PhysicsEngine::PreUpdate()
{
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(), std::mem_fn(&Entities::PhysicalObject::UpdateBtTransform));

	ResetCollisionEvents();
}

void AmberPhysics::Core::PhysicsEngine::PostUpdate()
{
	std::for_each(m_physicalObjects.begin(), m_physicalObjects.end(), std::mem_fn(&Entities::PhysicalObject::StoreBodyTransform));

	CheckCollisionStopEvents();
	SendCollisionStayEvents();
}

void AmberPhysics::Core::PhysicsEngine::Update(float p_deltaTime)
{
	PreUpdate();

	// No sub steps: Bullet clears the forces at the end of stepSimulation, even when it did not run a step.
	m_world->stepSimulation(p_deltaTime, 0);

	PostUpdate();
}

void AmberPhysics::Core::PhysicsEngine::InterpolateTransforms(float p_alpha)
{
	for (std::reference_wrapper<Entities::PhysicalObject> physicalObject : m_physicalObjects)
	{
		physicalObject.get().UpdateTransform(p_alpha);
	}
}

std::optional<AmberPhysics::Entities::RaycastHit> AmberPhysics::Core::PhysicsEngine::Raycast(glm::vec3 p_origin, glm::vec3 p_direction, float p_distance)
{
	if (p_direction == glm::vec3(0.0f))
	{
		return {};
	}

	btVector3 origin = Tools::Conversion::ToBtVector3(p_origin);
	btVector3 target = Tools::Conversion::ToBtVector3(p_origin + glm::normalize(p_direction) * p_distance);

	btCollisionWorld::AllHitsRayResultCallback rayCallback(origin, target);
	m_world->rayTest(origin, target, rayCallback);

	if (rayCallback.hasHit())
	{
		Entities::RaycastHit resultHit;

		float closestFraction = 1.0f;

		for (int i = 0; i < rayCallback.m_collisionObjects.size(); i++)
		{
			resultHit.ResultObjects.push_back(reinterpret_cast<Entities::PhysicalObject*>(rayCallback.m_collisionObjects[i]->getUserPointer()));
			resultHit.ResultDistances.push_back(rayCallback.m_hitFractions[i] * p_distance);

			if (rayCallback.m_hitFractions[i] <= closestFraction)
			{
				closestFraction = rayCallback.m_hitFractions[i];
				resultHit.FirstResultObject = resultHit.ResultObjects.back();
			}
		}

		return resultHit;
	}
	else
	{
		return {};
	}
}

void AmberPhysics::Core::PhysicsEngine::SetGravity(const glm::vec3& p_gravity)
{
	// Bullet only gives the new gravity to the bodies that are awake.
	for (std::reference_wrapper<Entities::PhysicalObject> physicalObject : m_physicalObjects)
	{
		physicalObject.get().GetBody().activate();
	}

	m_world->setGravity(Tools::Conversion::ToBtVector3(p_gravity));
}

glm::vec3 AmberPhysics::Core::PhysicsEngine::GetGravity() const
{
	return Tools::Conversion::ToVector3(m_world->getGravity());
}

void AmberPhysics::Core::PhysicsEngine::ListenToPhysicalObjects()
{
	Entities::PhysicalObject::CREATED_EVENT   += std::bind(static_cast<void(PhysicsEngine::*)(Entities::PhysicalObject&)>(&PhysicsEngine::Consider), this, std::placeholders::_1);
	Entities::PhysicalObject::DESTROYED_EVENT += std::bind(static_cast<void(PhysicsEngine::*)(Entities::PhysicalObject&)>(&PhysicsEngine::Unconsider), this, std::placeholders::_1);

	Entities::PhysicalObject::CONSIDER_EVENT   += std::bind(static_cast<void(PhysicsEngine::*)(btRigidBody&)>(&PhysicsEngine::Consider), this, std::placeholders::_1);
	Entities::PhysicalObject::UNCONSIDER_EVENT += std::bind(static_cast<void(PhysicsEngine::*)(btRigidBody&)>(&PhysicsEngine::Unconsider), this, std::placeholders::_1);

	Entities::PhysicalObject::WAKE_CONTACTS_EVENT += std::bind(&PhysicsEngine::WakeContacts, this, std::placeholders::_1);
}

void AmberPhysics::Core::PhysicsEngine::Consider(Entities::PhysicalObject& p_toConsider)
{
	m_physicalObjects.push_back(std::ref(p_toConsider));
}

void AmberPhysics::Core::PhysicsEngine::Unconsider(Entities::PhysicalObject& p_toUnconsider)
{
	{
		auto found = std::find_if(m_physicalObjects.begin(), m_physicalObjects.end(), [&p_toUnconsider](std::reference_wrapper<Entities::PhysicalObject> p_element)
		{
			return std::addressof(p_toUnconsider) == std::addressof(p_element.get());
		});

		if (found != m_physicalObjects.end())
		{
			m_physicalObjects.erase(found);
		}
	}

	{
		decltype(COLLISION_EVENTS)::iterator iter = COLLISION_EVENTS.begin();
		decltype(COLLISION_EVENTS)::iterator endIter = COLLISION_EVENTS.end();

		for (; iter != endIter; )
		{
			if (iter->first.first == std::addressof(p_toUnconsider) || iter->first.second == std::addressof(p_toUnconsider))
			{
				COLLISION_EVENTS.erase(iter++);
			}
			else
			{
				++iter;
			}
		}
	}
}

void AmberPhysics::Core::PhysicsEngine::Consider(btRigidBody& p_toConsider)
{
	m_world->addRigidBody(&p_toConsider);

	// Bullet adds the bodies without mass asleep, the sleeping bodies they overlap would not collide with them.
	p_toConsider.activate(true);
}

void AmberPhysics::Core::PhysicsEngine::Unconsider(btRigidBody& p_toUnconsider)
{
	WakeContacts(p_toUnconsider);

	m_world->removeRigidBody(&p_toUnconsider);
}

void AmberPhysics::Core::PhysicsEngine::WakeContacts(btRigidBody& p_body)
{
	// Bullet does not wake up the bodies in contact with a body that is removed or that changes.
	p_body.activate();

	for (auto& element : COLLISION_EVENTS)
	{
		if (&element.first.first->GetBody() == &p_body || &element.first.second->GetBody() == &p_body)
		{
			element.first.first->GetBody().activate();
			element.first.second->GetBody().activate();
		}
	}
}

void AmberPhysics::Core::PhysicsEngine::ResetCollisionEvents()
{
	for (auto& element : COLLISION_EVENTS)
	{
		// Bullet skips the pairs where both bodies sleep, so their contact is still there after the step.
		element.second = !element.first.first->GetBody().isActive() && !element.first.second->GetBody().isActive();
	}
}

void AmberPhysics::Core::PhysicsEngine::SendCollisionStayEvents()
{
	// The pairs that stopped colliding were removed by CheckCollisionStopEvents.
	for (auto& element : COLLISION_EVENTS)
	{
		Entities::PhysicalObject* object1 = element.first.first;
		Entities::PhysicalObject* object2 = element.first.second;

		// Object 1 (Stay event)
		if (object1->IsTrigger())
		{
			object1->TriggerStayEvent.Invoke(*object2);
		}
		else
		{
			if (!object2->IsTrigger())
			{
				object1->CollisionStayEvent.Invoke(*object2);
			}
		}
		// Object 2 (Stay event)
		if (object2->IsTrigger())
		{
			object2->TriggerStayEvent.Invoke(*object1);
		}
		else
		{
			if (!object1->IsTrigger())
			{
				object2->CollisionStayEvent.Invoke(*object1);
			}
		}
	}
}

bool AmberPhysics::Core::PhysicsEngine::AreInContact(Entities::PhysicalObject& p_first, Entities::PhysicalObject& p_second)
{
	// Bullet keeps the contact points of two bodies that touch without overlapping, but the collision callback is not called for them.
	for (int i = 0; i < m_dispatcher->getNumManifolds(); ++i)
	{
		const btPersistentManifold* manifold = m_dispatcher->getManifoldByIndexInternal(i);

		if (manifold->getNumContacts() > 0)
		{
			if (manifold->getBody0() == &p_first.GetBody() && manifold->getBody1() == &p_second.GetBody())
			{
				return true;
			}

			if (manifold->getBody0() == &p_second.GetBody() && manifold->getBody1() == &p_first.GetBody())
			{
				return true;
			}
		}
	}

	return false;
}

void AmberPhysics::Core::PhysicsEngine::CheckCollisionStopEvents()
{
	for (auto it = COLLISION_EVENTS.begin(); it != COLLISION_EVENTS.end();)
	{
		std::pair<Entities::PhysicalObject*, Entities::PhysicalObject*> objects = it->first;

		if (!it->second && !AreInContact(*objects.first, *objects.second))
		{
			// A body that was resting on the other one has to wake up to fall.
			objects.first->GetBody().activate();
			objects.second->GetBody().activate();

			if (!objects.first->IsTrigger() && !objects.second->IsTrigger())
			{
				objects.first->CollisionStopEvent.Invoke(*objects.second);
				objects.second->CollisionStopEvent.Invoke(*objects.first);
			}
			else
			{
				if (objects.first->IsTrigger())
				{
					objects.first->TriggerStopEvent.Invoke(*objects.second);
				}
				else
				{
					objects.second->TriggerStopEvent.Invoke(*objects.first);
				}
			}

			it = COLLISION_EVENTS.erase(it);
		}
		else
		{
			++it;
		}
	}
}

bool AmberPhysics::Core::PhysicsEngine::CollisionCallback(btManifoldPoint& p_manifoldPoint, const btCollisionObjectWrapper* p_object1, int p_id1, int p_index1, const btCollisionObjectWrapper* p_object2, int p_id2, int p_index2)
{
	auto object1 = reinterpret_cast<Entities::PhysicalObject*>(p_object1->getCollisionObject()->getUserPointer());
	auto object2 = reinterpret_cast<Entities::PhysicalObject*>(p_object2->getCollisionObject()->getUserPointer());

	if (object1 && object2)
	{
		// Bullet does not always give the two objects of a pair in the same order.
		if (object2 < object1)
		{
			std::swap(object1, object2);
		}

		// Pairs where both objects are triggers are ignored.
		if (!object1->IsTrigger() || !object2->IsTrigger())
		{
			if (COLLISION_EVENTS.find({ object1, object2 }) == COLLISION_EVENTS.end())
			{
				// A trigger object receives trigger events. A non-trigger object receives collision events,
				// unless the other object is a trigger, in which case it receives nothing.

				// Object 1 (Start event)
				if (object1->IsTrigger())
				{
					object1->TriggerStartEvent.Invoke(*object2);
				}
				else
				{
					if (!object2->IsTrigger())
					{
						object1->CollisionStartEvent.Invoke(*object2);
					}
				}
				// Object 2 (Start event)
				if (object2->IsTrigger())
				{
					object2->TriggerStartEvent.Invoke(*object1);
				}
				else
				{
					if (!object1->IsTrigger())
					{
						object2->CollisionStartEvent.Invoke(*object1);
					}
				}
			}

			// The Stay events are sent after the step, with the pairs of sleeping bodies.
			COLLISION_EVENTS[{ object1, object2 }] = true;
		}
	}

	return false;
}

void AmberPhysics::Core::PhysicsEngine::SetCollisionCallback()
{
	gContactAddedCallback = &PhysicsEngine::CollisionCallback;
}
