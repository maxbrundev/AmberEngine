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

AmberTools::Eventing::Event<AmberCore::ECS::Actor&> AmberCore::ECS::Actor::CREATED_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&> AmberCore::ECS::Actor::DESTROY_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&, AmberCore::ECS::Actor&> AmberCore::ECS::Actor::ATTACH_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Actor&, AmberCore::ECS::Actor*> AmberCore::ECS::Actor::DETACH_EVENT;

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
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& p_behaviour) { BehaviourRemovedEvent.Invoke(std::ref(p_behaviour.second)); });
	std::for_each(m_children.begin(), m_children.end(), [](Actor* p_actor) { delete p_actor; });
}

bool AmberCore::ECS::Actor::RemoveComponent(Components::AComponent& p_component)
{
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

AmberCore::ECS::Components::Behaviour& AmberCore::ECS::Actor::AddBehaviour(const std::string& p_name)
{
	m_behaviours.try_emplace(p_name, *this, p_name);
	Components::Behaviour& newInstance = m_behaviours.at(p_name);
	BehaviourAddedEvent.Invoke(newInstance);

	if (!m_sleeping && IsActive())
	{
		newInstance.OnAwake();
		newInstance.OnEnable();
		newInstance.OnStart();
	}

	return newInstance;
}

bool AmberCore::ECS::Actor::RemoveBehaviour(Components::Behaviour& p_behaviour)
{
	bool found = false;

	for (auto& [name, behaviour] : m_behaviours)
	{
		if (&behaviour == &p_behaviour)
		{
			found = true;
			break;
		}
	}

	if (found)
	{
		return RemoveBehaviour(p_behaviour.Name);
	}
	else
	{
		return false;
	}
}

bool AmberCore::ECS::Actor::RemoveBehaviour(const std::string& p_name)
{
	Components::Behaviour* found = GetBehaviour(p_name);

	if (found)
	{
		BehaviourRemovedEvent.Invoke(*found);
		return m_behaviours.erase(p_name);
	}
	else
	{
		return false;
	}
}

AmberCore::ECS::Components::Behaviour* AmberCore::ECS::Actor::GetBehaviour(const std::string& p_name)
{
	if (auto result = m_behaviours.find(p_name); result != m_behaviours.end())
	{
		return &result->second;
	}

	return nullptr;
}

std::unordered_map<std::string, AmberCore::ECS::Components::Behaviour>& AmberCore::ECS::Actor::GetBehaviours()
{
	return m_behaviours;
}

void AmberCore::ECS::Actor::SetName(std::string p_name)
{
	m_name = std::move(p_name);
}

void AmberCore::ECS::Actor::SetTag(const std::string& p_tag)
{
	m_tag = p_tag;
}

void AmberCore::ECS::Actor::SetID(int64_t p_id)
{
	m_actorID = p_id;
}

void AmberCore::ECS::Actor::SetParent(Actor& p_parent)
{
	RemoveParent();

	m_parent = &p_parent;
	m_parentID = p_parent.m_actorID;
	Transform.SetParent(p_parent.Transform);
	p_parent.m_children.push_back(this);

	ATTACH_EVENT.Invoke(*this, p_parent);
}

void AmberCore::ECS::Actor::RemoveParent()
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

	Transform.RemoveParent();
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
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto& element) { element.second.OnAwake(); });
}

void AmberCore::ECS::Actor::OnStart()
{
	m_started = true;
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnStart(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto& element) { element.second.OnStart(); });
}

void AmberCore::ECS::Actor::OnEnable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnEnable(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto& element) { element.second.OnEnable(); });
}

void AmberCore::ECS::Actor::OnDisable()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnDisable(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto& element) { element.second.OnDisable(); });
}

void AmberCore::ECS::Actor::OnDestroy()
{
	std::for_each(m_components.begin(), m_components.end(), [](auto element) { element->OnDestroy(); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [](auto& element) { element.second.OnDestroy(); });
}

void AmberCore::ECS::Actor::OnUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnFixedUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnFixedUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnFixedUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnLateUpdate(float p_deltaTime)
{
	if (IsActive())
	{
		std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnLateUpdate(p_deltaTime); });
		std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnLateUpdate(p_deltaTime); });
	}
}

void AmberCore::ECS::Actor::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionEnter(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnCollisionEnter(p_otherObject); });
}

void AmberCore::ECS::Actor::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionStay(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnCollisionStay(p_otherObject); });
}

void AmberCore::ECS::Actor::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnCollisionExit(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnCollisionExit(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerEnter(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnTriggerEnter(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerStay(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnTriggerStay(p_otherObject); });
}

void AmberCore::ECS::Actor::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	std::for_each(m_components.begin(), m_components.end(), [&](auto element) { element->OnTriggerExit(p_otherObject); });
	std::for_each(m_behaviours.begin(), m_behaviours.end(), [&](auto& element) { element.second.OnTriggerExit(p_otherObject); });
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

	for (std::shared_ptr<Components::AComponent>& component : m_components)
	{
		tinyxml2::XMLNode* componentNode = p_doc.NewElement("component");
		componentsNode->InsertEndChild(componentNode);

		Helpers::Serializer::SerializeString(p_doc, componentNode, "type", typeid(*component).name());

		// The data node is passed to the component, which serializes itself into it.
		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		componentNode->InsertEndChild(data);

		component->OnSerialize(p_doc, data);
	}

	tinyxml2::XMLNode* behavioursNode = p_doc.NewElement("behaviours");
	actorNode->InsertEndChild(behavioursNode);

	for (auto& behaviour : m_behaviours)
	{
		tinyxml2::XMLNode* behaviourNode = p_doc.NewElement("behaviour");
		behavioursNode->InsertEndChild(behaviourNode);

		Helpers::Serializer::SerializeString(p_doc, behaviourNode, "type", behaviour.first);

		tinyxml2::XMLElement* data = p_doc.NewElement("data");
		behaviourNode->InsertEndChild(data);

		behaviour.second.OnSerialize(p_doc, data);
	}
}

void AmberCore::ECS::Actor::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	Helpers::Serializer::DeserializeString(p_doc, p_node, "name", m_name);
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

				// TODO: Use the component name instead of typeid, which is unsafe.
				if (componentType == typeid(Components::CTransform).name())
				{
					component = &Transform;
				}
				else if (componentType == typeid(Components::CPhysicalBox).name())
				{
					component = &AddComponent<Components::CPhysicalBox>();
				}
				else if (componentType == typeid(Components::CModelRenderer).name())
				{
					component = &AddComponent<Components::CModelRenderer>();
				}
				else if (componentType == typeid(Components::CPhysicalSphere).name())
				{
					component = &AddComponent<Components::CPhysicalSphere>();
				}
				else if (componentType == typeid(Components::CPhysicalCapsule).name())
				{
					component = &AddComponent<Components::CPhysicalCapsule>();
				}
				else if (componentType == typeid(Components::CMaterialRenderer).name())
				{
					component = &AddComponent<Components::CMaterialRenderer>();
				}
				else if (componentType == typeid(Components::CPointLight).name())
				{
					component = &AddComponent<Components::CPointLight>();
				}
				else if (componentType == typeid(Components::CDirectionalLight).name())
				{
					component = &AddComponent<Components::CDirectionalLight>();
				}
				else if (componentType == typeid(Components::CAmbientBoxLight).name())
				{
					component = &AddComponent<Components::CAmbientBoxLight>();
				}
				else if (componentType == typeid(Components::CCamera).name())
				{
					component = &AddComponent<Components::CCamera>();
				}
				else if (componentType == typeid(Components::CAmbientSphereLight).name())
				{
					component = &AddComponent<Components::CAmbientSphereLight>();
				}
				else if (componentType == typeid(Components::CSpotLight).name())
				{
					component = &AddComponent<Components::CSpotLight>();
				}
				else if (componentType == typeid(Components::CAudioSource).name())
				{
					component = &AddComponent<Components::CAudioSource>();
				}
				else if (componentType == typeid(Components::CAudioListener).name())
				{
					component = &AddComponent<Components::CAudioListener>();
				}
				else if (componentType == typeid(Components::CCharacterController).name())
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
		tinyxml2::XMLNode* behavioursRoot = p_node->FirstChildElement("behaviours");

		if (behavioursRoot)
		{
			tinyxml2::XMLElement* currentBehaviour = behavioursRoot->FirstChildElement("behaviour");

			while (currentBehaviour)
			{
				std::string behaviourType = currentBehaviour->FirstChildElement("type")->GetText();

				Components::Behaviour& behaviour = AddBehaviour(behaviourType);
				behaviour.OnDeserialize(p_doc, currentBehaviour->FirstChildElement("data"));

				currentBehaviour = currentBehaviour->NextSiblingElement("behaviour");
			}
		}
	}
}
