#include "Amberpch.h"

#include "AmberCore/ECS/Actor.h"

#include "AmberCore/ECS/Components/CAmbientBoxLight.h"
#include "AmberCore/ECS/Components/CAmbientSphereLight.h"
#include "AmberCore/ECS/Components/CAudioListener.h"
#include "AmberCore/ECS/Components/CAudioSource.h"
#include "AmberCore/ECS/Components/CCamera.h"
#include "AmberCore/ECS/Components/CCharacterController.h"
#include "AmberCore/ECS/Components/CDirectionalLight.h"
#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"
#include "AmberCore/ECS/Components/CPhysicalBox.h"
#include "AmberCore/ECS/Components/CPhysicalCapsule.h"
#include "AmberCore/ECS/Components/CPhysicalSphere.h"
#include "AmberCore/ECS/Components/CPointLight.h"
#include "AmberCore/ECS/Components/CSpotLight.h"
#include "AmberCore/Helpers/Serializer.h"
#include "AmberDebug/Assertion.h"
#include "AmberDebug/Logger.h"

AmberTools::Eventing::Event<AmberCore::ECS::Actor&> AmberCore::ECS::Actor::CREATED_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&> AmberCore::ECS::Actor::DESTROY_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&, AmberCore::ECS::Actor&> AmberCore::ECS::Actor::ATTACH_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&, AmberCore::ECS::Actor*> AmberCore::ECS::Actor::DETACH_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&, const std::string&> AmberCore::ECS::Actor::RENAMED_EVENT;

AmberCore::ECS::Actor::Actor(int64_t p_actorID, const std::string& p_name, const std::string& p_tag) :
m_name(p_name),
m_tag(p_tag),
m_actorID(p_actorID),
Transform(AddComponent<Components::CTransform>())
{
	CREATED_EVENT.Invoke(*this);
}

AmberCore::ECS::Actor::~Actor()
{
	if (!m_sleeping)
	{
		if (IsActive())
		{
			OnDisable();
		}

		if (m_awake && m_started)
		{
			OnDestroy();
		}
	}

	DESTROY_EVENT.Invoke(*this);

	std::vector<Actor*> toDetach = m_children;

	for (Actor* child : toDetach)
	{
		child->RemoveParent();
	}

	toDetach.clear();

	RemoveParent();

	std::for_each(m_components.begin(), m_components.end(), [&](std::shared_ptr<Components::AComponent> p_component) { ComponentRemovedEvent.Invoke(*p_component); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& p_behavior) { BehaviorRemovedEvent.Invoke(std::ref(p_behavior.second)); });
	std::for_each(m_children.begin(), m_children.end(), [](Actor* p_actor) { delete p_actor; });
}

bool AmberCore::ECS::Actor::RemoveComponent(Components::AComponent& p_component)
{
	AE_ASSERT(&p_component != &Transform, "You can't remove a CTransform from an actor");

	for (auto it = m_components.begin(); it != m_components.end(); ++it)
	{
		if (it->get() == &p_component)
		{
			ComponentRemovedEvent.Invoke(p_component);
			m_components.erase(it);
			return true;
		}
	}

	return false;
}

std::vector<std::shared_ptr<AmberCore::ECS::Components::AComponent>>& AmberCore::ECS::Actor::GetComponents()
{
	return m_components;
}

AmberCore::ECS::Components::Behavior& AmberCore::ECS::Actor::AddBehavior(const std::string& p_name)
{
	auto [behavior, isInserted] = m_behaviors.try_emplace(p_name, *this, p_name);

	Components::Behavior& instance = behavior->second;

	if (!isInserted)
	{
		return instance;
	}

	BehaviorAddedEvent.Invoke(instance);

	if (!m_sleeping && IsActive())
	{
		instance.OnAwake();
		instance.OnEnable();
		instance.OnStart();
	}

	return instance;
}

bool AmberCore::ECS::Actor::RemoveBehavior(Components::Behavior& p_behavior)
{
	bool found = false;

	for (auto& [name, behavior] : m_behaviors)
	{
		if (&behavior == &p_behavior)
		{
			found = true;
			break;
		}
	}

	if (found)
	{
		return RemoveBehavior(p_behavior.Name);
	}
	else
	{
		return false;
	}
}

bool AmberCore::ECS::Actor::RemoveBehavior(const std::string& p_name)
{
	Components::Behavior* found = GetBehavior(p_name);

	if (found)
	{
		BehaviorRemovedEvent.Invoke(*found);
		return m_behaviors.erase(p_name);
	}
	else
	{
		return false;
	}
}

AmberCore::ECS::Components::Behavior* AmberCore::ECS::Actor::GetBehavior(const std::string& p_name)
{
	if (auto result = m_behaviors.find(p_name); result != m_behaviors.end())
	{
		return &result->second;
	}

	return nullptr;
}

std::unordered_map<std::string, AmberCore::ECS::Components::Behavior>& AmberCore::ECS::Actor::GetBehaviors()
{
	return m_behaviors;
}

void AmberCore::ECS::Actor::SetName(const std::string& p_name)
{
	m_name = p_name;
	RENAMED_EVENT.Invoke(*this, m_name);
}

void AmberCore::ECS::Actor::SetTag(const std::string& p_tag)
{
	m_tag = p_tag;
}

void AmberCore::ECS::Actor::SetID(int64_t p_id)
{
	m_actorID = p_id;
}

void AmberCore::ECS::Actor::SetParent(Actor& p_parent, bool p_keepWorldTransform)
{
	if (&p_parent == this || p_parent.IsDescendantOf(this))
	{
		AE_LOG_ERROR("SetParent: '" + p_parent.m_name + "' can't be the parent of '" + m_name + "', it is the actor itself or one of its descendants");

		return;
	}

	RemoveParent(p_keepWorldTransform);

	m_parent = &p_parent;
	m_parentID = p_parent.m_actorID;
	Transform.SetParent(p_parent.Transform, p_keepWorldTransform);
	p_parent.m_children.push_back(this);

	ATTACH_EVENT.Invoke(*this, p_parent);
}

void AmberCore::ECS::Actor::RemoveParent(bool p_keepWorldTransform)
{
	DETACH_EVENT.Invoke(*this, m_parent);

	if (m_parent)
	{
		m_parent->m_children.erase(std::remove_if(m_parent->m_children.begin(), m_parent->m_children.end(), [this](Actor* p_element)
		{
			return p_element == this;
		}), m_parent->m_children.end());
	}

	m_parent = nullptr;
	m_parentID = 0;

	Transform.RemoveParent(p_keepWorldTransform);
}

bool AmberCore::ECS::Actor::HasParent() const
{
	return m_parent != nullptr;
}

bool AmberCore::ECS::Actor::HasChildren() const
{
	return !m_children.empty();
}

bool AmberCore::ECS::Actor::IsDescendantOf(const Actor* p_actor) const
{
	const Actor* currentParentActor = m_parent;

	while (currentParentActor != nullptr)
	{
		if (currentParentActor == p_actor)
		{
			return true;
		}

		currentParentActor = currentParentActor->GetParent();
	}

	return false;
}

void AmberCore::ECS::Actor::MarkAsDestroy()
{
	m_destroyed = true;

	for (Actor* child : m_children)
	{
		child->MarkAsDestroy();
	}
}

bool AmberCore::ECS::Actor::IsAlive() const
{
	return !m_destroyed;
}

const std::string& AmberCore::ECS::Actor::GetName() const
{
	return m_name;
}

const std::string& AmberCore::ECS::Actor::GetTag() const
{
	return m_tag;
}

int64_t AmberCore::ECS::Actor::GetID() const
{
	return m_actorID;
}

AmberCore::ECS::Actor* AmberCore::ECS::Actor::GetParent() const
{
	return m_parent;
}

int64_t AmberCore::ECS::Actor::GetParentID() const
{
	return m_parentID;
}

void AmberCore::ECS::Actor::SetActive(bool p_active)
{
	if (p_active != m_active)
	{
		RecursiveWasActiveUpdate();
		m_active = p_active;
		RecursiveActiveUpdate();
	}
}

void AmberCore::ECS::Actor::RecursiveActiveUpdate()
{
	bool isActive = IsActive();

	if (!m_sleeping)
	{
		if (!m_wasActive && isActive)
		{
			if (!m_awake)
			{
				OnAwake();
			}

			OnEnable();

			if (!m_started)
			{
				OnStart();
			}
		}

		if (m_wasActive && !isActive)
		{
			OnDisable();
		}
	}

	for (Actor* child : m_children)
	{
		child->RecursiveActiveUpdate();
	}
}

void AmberCore::ECS::Actor::RecursiveWasActiveUpdate()
{
	m_wasActive = IsActive();

	for (Actor* child : m_children)
	{
		child->RecursiveWasActiveUpdate();
	}
}

bool AmberCore::ECS::Actor::IsSelfActive() const
{
	return m_active;
}

bool AmberCore::ECS::Actor::IsActive() const
{
	return m_active && (m_parent ? m_parent->IsActive() : true);
}

void AmberCore::ECS::Actor::SetSleeping(bool p_sleeping)
{
	m_sleeping = p_sleeping;
}

void AmberCore::ECS::Actor::OnAwake()
{
	m_awake = true;
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnAwake(); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [](auto& element) { element.second.OnAwake(); });
}

void AmberCore::ECS::Actor::OnStart()
{
	m_started = true;
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnStart(); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [](auto& element) { element.second.OnStart(); });
}

void AmberCore::ECS::Actor::OnEnable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnEnable(); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [](auto& element) { element.second.OnEnable(); });
}

void AmberCore::ECS::Actor::OnDisable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnDisable(); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [](auto& element) { element.second.OnDisable(); });
}

void AmberCore::ECS::Actor::OnDestroy()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnDestroy(); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [](auto& element) { element.second.OnDestroy(); });
}

void AmberCore::ECS::Actor::OnUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnUpdate(p_deltaTime); });
		std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnFixedUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnFixedUpdate(p_deltaTime); });
		std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnFixedUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnLateUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnLateUpdate(p_deltaTime); });
		std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnLateUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionEnter(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnCollisionEnter(p_otherObject); });
}

void AmberCore::ECS::Actor::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionStay(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnCollisionStay(p_otherObject); });
}

void AmberCore::ECS::Actor::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionExit(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnCollisionExit(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerEnter(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnTriggerEnter(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerStay(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnTriggerStay(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerExit(p_otherObject); });
	std::for_each(m_behaviors.begin(), m_behaviors.end(), [&](auto& element) { element.second.OnTriggerExit(p_otherObject); });
}

std::vector<AmberCore::ECS::Actor*>& AmberCore::ECS::Actor::GetChildren()
{
	return m_children;
}

void AmberCore::ECS::Actor::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	tinyxml2::XMLNode* actorNode = p_doc.NewElement("actor");
	p_node->InsertEndChild(actorNode);

	Helpers::Serializer::SerializeString(p_doc, actorNode, "name", m_name);
	Helpers::Serializer::SerializeString(p_doc, actorNode, "tag", m_tag);
	Helpers::Serializer::SerializeBoolean(p_doc, actorNode, "active", m_active);
	Helpers::Serializer::SerializeInt64(p_doc, actorNode, "id", m_actorID);
	Helpers::Serializer::SerializeInt64(p_doc, actorNode, "parent", m_parentID);

	tinyxml2::XMLNode* componentsNode = p_doc.NewElement("components");
	actorNode->InsertEndChild(componentsNode);

	for (auto it = m_components.rbegin(); it != m_components.rend(); ++it)
	{
		tinyxml2::XMLNode* componentNode = p_doc.NewElement("component");
		componentsNode->InsertEndChild(componentNode);

		Helpers::Serializer::SerializeString(p_doc, componentNode, "type", (*it)->GetName());

		// The data node is passed to the component, which serializes itself into it.
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		componentNode->InsertEndChild(data);

		(*it)->OnSerialize(p_doc, data);
	}

	tinyxml2::XMLNode* behaviorsNode = p_doc.NewElement("behaviors");
	actorNode->InsertEndChild(behaviorsNode);

	for (auto& behavior : m_behaviors)
	{
		tinyxml2::XMLNode* behaviorNode = p_doc.NewElement("behavior");
		behaviorsNode->InsertEndChild(behaviorNode);

		Helpers::Serializer::SerializeString(p_doc, behaviorNode, "type", behavior.first);

		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		behaviorNode->InsertEndChild(data);

		behavior.second.OnSerialize(p_doc, data);
	}
}

void AmberCore::ECS::Actor::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::DeserializeString(p_doc, p_node, "name", m_name);
	RENAMED_EVENT.Invoke(*this, m_name);

	Helpers::Serializer::DeserializeString(p_doc, p_node, "tag", m_tag);
	Helpers::Serializer::DeserializeBoolean(p_doc, p_node, "active", m_active);
	Helpers::Serializer::DeserializeInt64(p_doc, p_node, "id", m_actorID);
	Helpers::Serializer::DeserializeInt64(p_doc, p_node, "parent", m_parentID);

	{
		tinyxml2::XMLNode* componentsRoot = p_node->FirstChildElement("components");
		if (componentsRoot)
		{
			tinyxml2::XMLElement* currentComponent = componentsRoot->FirstChildElement("component");

			while (currentComponent)
			{
				std::string componentType = currentComponent->FirstChildElement("type")->GetText();
				Components::AComponent* component = nullptr;

				if (componentType == "Transform")
				{
					component = &Transform;
				}
				else if (componentType == "Physical Box")
				{
					component = &AddComponent<Components::CPhysicalBox>();
				}
				else if (componentType == "Model Renderer")
				{
					component = &AddComponent<Components::CModelRenderer>();
				}
				else if (componentType == "Physical Sphere")
				{
					component = &AddComponent<Components::CPhysicalSphere>();
				}
				else if (componentType == "Physical Capsule")
				{
					component = &AddComponent<Components::CPhysicalCapsule>();
				}
				else if (componentType == "Material Renderer")
				{
					component = &AddComponent<Components::CMaterialRenderer>();
				}
				else if (componentType == "Point Light")
				{
					component = &AddComponent<Components::CPointLight>();
				}
				else if (componentType == "Directional Light")
				{
					component = &AddComponent<Components::CDirectionalLight>();
				}
				else if (componentType == "Ambient Box Light")
				{
					component = &AddComponent<Components::CAmbientBoxLight>();
				}
				else if (componentType == "Camera")
				{
					component = &AddComponent<Components::CCamera>();
				}
				else if (componentType == "Ambient Sphere Light")
				{
					component = &AddComponent<Components::CAmbientSphereLight>();
				}
				else if (componentType == "Spot Light")
				{
					component = &AddComponent<Components::CSpotLight>();
				}
				else if (componentType == "Audio Source")
				{
					component = &AddComponent<Components::CAudioSource>();
				}
				else if (componentType == "Audio Listener")
				{
					component = &AddComponent<Components::CAudioListener>();
				}
				else if (componentType == "Character Controller")
				{
					component = &AddComponent<Components::CCharacterController>();
				}

				if (component)
				{
					component->OnDeserialize(p_doc, currentComponent->FirstChildElement("data"));
				}

				currentComponent = currentComponent->NextSiblingElement("component");
			}
		}
	}

	{
		tinyxml2::XMLNode* behaviorsRoot = p_node->FirstChildElement("behaviors");

		if (behaviorsRoot)
		{
			tinyxml2::XMLElement* currentBehavior = behaviorsRoot->FirstChildElement("behavior");

			while (currentBehavior)
			{
				std::string behaviorType = currentBehavior->FirstChildElement("type")->GetText();

				Components::Behavior& behavior = AddBehavior(behaviorType);
				behavior.OnDeserialize(p_doc, currentBehavior->FirstChildElement("data"));

				currentBehavior = currentBehavior->NextSiblingElement("behavior");
			}
		}
	}
}
