#include "Amberpch.h"

#include "AmberCore/SceneSystem/Scene.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CLight.h"
#include "AmberCore/ECS/Components/CModelRenderer.h"

AmberTools::Eventing::Event<bool> AmberCore::SceneSystem::Scene::DIRTY_EVENT;

AmberCore::SceneSystem::Scene::~Scene()
{
	std::for_each(m_actors.begin(), m_actors.end(), [](ECS::Actor* p_element)
	{
		delete p_element;
	});

	m_actors.clear();
}

void AmberCore::SceneSystem::Scene::Play()
{
	m_isPlaying = true;

	// Wake up actors so they can react to OnEnable, OnDisable and OnDestroy.
	std::for_each(m_actors.begin(), m_actors.end(), [](ECS::Actor* p_element) { p_element->SetSleeping(false); });

	std::vector<ECS::Actor*> actors = m_actors;
	std::for_each(actors.begin(), actors.end(), [](ECS::Actor* p_element)
	{
		if (p_element->IsActive())
		{
			p_element->OnAwake();
		}
	});
	std::for_each(actors.begin(), actors.end(), [](ECS::Actor* p_element)
	{
		if (p_element->IsActive())
		{
			p_element->OnEnable();
		}
	});
	std::for_each(actors.begin(), actors.end(), [](ECS::Actor* p_element)
	{
		if (p_element->IsActive())
		{
			p_element->OnStart();
		}
	});
}

bool AmberCore::SceneSystem::Scene::IsPlaying() const
{
	return m_isPlaying;
}

void AmberCore::SceneSystem::Scene::Update(float p_deltaTime)
{
	std::vector<ECS::Actor*> actors = m_actors;
	std::for_each(actors.begin(), actors.end(), std::bind(std::mem_fn(&ECS::Actor::OnUpdate), std::placeholders::_1, p_deltaTime));
}

void AmberCore::SceneSystem::Scene::FixedUpdate(float p_deltaTime)
{
	std::vector<ECS::Actor*> actors = m_actors;
	std::for_each(actors.begin(), actors.end(), std::bind(std::mem_fn(&ECS::Actor::OnFixedUpdate), std::placeholders::_1, p_deltaTime));
}

void AmberCore::SceneSystem::Scene::LateUpdate(float p_deltaTime)
{
	std::vector<ECS::Actor*> actors = m_actors;
	std::for_each(actors.begin(), actors.end(), std::bind(std::mem_fn(&ECS::Actor::OnLateUpdate), std::placeholders::_1, p_deltaTime));
}

void AmberCore::SceneSystem::Scene::AddActor(ECS::Actor* p_actor)
{
	m_actors.push_back(p_actor);

	ECS::Actor& instance = *m_actors.back();

	if (ECS::Components::CModelRenderer* const result = instance.GetComponent<ECS::Components::CModelRenderer>(); result != nullptr)
	{
		m_fastAccessComponents.ModelRenderers.push_back(result);
	}

	if (ECS::Components::CCamera* const result = instance.GetComponent<ECS::Components::CCamera>(); result != nullptr)
	{
		m_fastAccessComponents.Cameras.push_back(result);
	}

	if (ECS::Components::CLight* const result = instance.GetComponent<ECS::Components::CLight>(); result != nullptr)
	{
		m_fastAccessComponents.Lights.push_back(result);
	}

	instance.ComponentAddedEvent += std::bind(&Scene::OnComponentAdded, this, std::placeholders::_1);
	instance.ComponentRemovedEvent += std::bind(&Scene::OnComponentRemoved, this, std::placeholders::_1);
}

AmberCore::ECS::Actor& AmberCore::SceneSystem::Scene::CreateActor()
{
	return CreateActor("New Actor");
}

AmberCore::ECS::Actor& AmberCore::SceneSystem::Scene::CreateActor(const std::string& p_name, const std::string& p_tag)
{
	m_actors.push_back(new ECS::Actor(m_availableID++, p_name, p_tag));

	ECS::Actor& instance = *m_actors.back();

	instance.ComponentAddedEvent += std::bind(&Scene::OnComponentAdded, this, std::placeholders::_1);
	instance.ComponentRemovedEvent += std::bind(&Scene::OnComponentRemoved, this, std::placeholders::_1);

	DIRTY_EVENT.Invoke(true);

	if (m_isPlaying)
	{
		instance.SetSleeping(false);

		if (instance.IsActive())
		{
			instance.OnAwake();
			instance.OnEnable();
			instance.OnStart();
		}
	}

	return instance;
}

std::vector<AmberCore::ECS::Actor*>& AmberCore::SceneSystem::Scene::GetActors()
{
	return m_actors;
}

const AmberCore::SceneSystem::Scene::FastAccessComponents& AmberCore::SceneSystem::Scene::GetFastAccessComponents() const
{
	return m_fastAccessComponents;
}

void AmberCore::SceneSystem::Scene::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	tinyxml2::XMLNode* sceneNode = p_doc.NewElement("scene");
	p_node->InsertEndChild(sceneNode);

	tinyxml2::XMLNode* actorsNode = p_doc.NewElement("actors");
	sceneNode->InsertEndChild(actorsNode);

	for (ECS::Actor* actor : m_actors)
	{
		actor->OnSerialize(p_doc, actorsNode);
	}
}

void AmberCore::SceneSystem::Scene::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
	tinyxml2::XMLNode* actorsRoot = p_node->FirstChildElement("actors");

	if (actorsRoot)
	{
		tinyxml2::XMLElement* currentActor = actorsRoot->FirstChildElement("actor");

		int64_t maxID = 1;

		while (currentActor)
		{
			ECS::Actor& actor = CreateActor();
			actor.OnDeserialize(p_doc, currentActor);
			maxID = std::max(actor.GetID() + 1, maxID);
			currentActor = currentActor->NextSiblingElement("actor");
		}

		m_availableID = maxID;

		// Recreate the scene hierarchy by attaching children to their parents.
		for (ECS::Actor* actor : m_actors)
		{
			if (actor->GetParentID() > 0)
			{
				if (ECS::Actor* found = FindActorByID(actor->GetParentID()); found)
				{
					// The scene file stores the local transform, the world transform is computed from it.
					actor->SetParent(*found, false);
				}
			}
		}
	}
}

bool AmberCore::SceneSystem::Scene::DestroyActor(ECS::Actor& p_target)
{
	auto found = std::find_if(m_actors.begin(), m_actors.end(), [&p_target](ECS::Actor* p_element)
	{
		return p_element == &p_target;
	});

	if (found != m_actors.end())
	{
		delete *found;
		*found = nullptr;

		m_actors.erase(found);

		return true;
	}

	return false;
}

AmberCore::ECS::Actor* AmberCore::SceneSystem::Scene::FindActorByID(int64_t p_id)
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_id](ECS::Actor* p_element)
	{
		return p_element->GetID() == p_id;
	});

	if (result != m_actors.end())
	{
		return *result;
	}
	else
	{
		return nullptr;
	}
}

AmberCore::ECS::Actor* AmberCore::SceneSystem::Scene::FindActorByName(const std::string& p_name)
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_name](ECS::Actor* p_element)
	{
		return p_element->GetName() == p_name;
	});

	if (result != m_actors.end())
	{
		return *result;
	}
	else
	{
		return nullptr;
	}
}

AmberCore::ECS::Actor* AmberCore::SceneSystem::Scene::FindActorByTag(const std::string& p_tag)
{
	auto result = std::find_if(m_actors.begin(), m_actors.end(), [p_tag](ECS::Actor* p_element)
	{
		return p_element->GetTag() == p_tag;
	});

	if (result != m_actors.end())
	{
		return *result;
	}
	else
	{
		return nullptr;
	}
}

std::vector<std::reference_wrapper<AmberCore::ECS::Actor>> AmberCore::SceneSystem::Scene::FindActorsByName(const std::string& p_name)
{
	std::vector<std::reference_wrapper<ECS::Actor>> actors;

	for (ECS::Actor* actor : m_actors)
	{
		if (actor->GetName() == p_name)
		{
			actors.push_back(std::ref(*actor));
		}
	}

	return actors;
}

std::vector<std::reference_wrapper<AmberCore::ECS::Actor>> AmberCore::SceneSystem::Scene::FindActorsByTag(const std::string& p_tag)
{
	std::vector<std::reference_wrapper<ECS::Actor>> actors;

	for (ECS::Actor* actor : m_actors)
	{
		if (actor->GetTag() == p_tag)
		{
			actors.push_back(std::ref(*actor));
		}
	}

	return actors;
}

void AmberCore::SceneSystem::Scene::CollectGarbage()
{
	m_actors.erase(std::remove_if(m_actors.begin(), m_actors.end(), [this](ECS::Actor* p_element)
	{
		bool isGarbage = !p_element->IsAlive();
		if (isGarbage)
		{
			delete p_element;
		}
		return isGarbage;
	}), m_actors.end());
}

void AmberCore::SceneSystem::Scene::SetDirty(bool p_isDirty)
{
	m_isDirty = p_isDirty;
}

void AmberCore::SceneSystem::Scene::OnComponentAdded(ECS::Components::AComponent& p_component)
{
	if (auto result = dynamic_cast<ECS::Components::CModelRenderer*>(&p_component))
	{
		m_fastAccessComponents.ModelRenderers.push_back(result);
	}

	if (auto result = dynamic_cast<ECS::Components::CCamera*>(&p_component))
	{
		m_fastAccessComponents.Cameras.push_back(result);
	}

	if (auto result = dynamic_cast<ECS::Components::CLight*>(&p_component))
	{
		m_fastAccessComponents.Lights.push_back(result);
	}
}

void AmberCore::SceneSystem::Scene::OnComponentRemoved(ECS::Components::AComponent& p_component)
{
	if (auto result = dynamic_cast<ECS::Components::CModelRenderer*>(&p_component))
	{
		m_fastAccessComponents.ModelRenderers.erase(std::remove(m_fastAccessComponents.ModelRenderers.begin(), m_fastAccessComponents.ModelRenderers.end(), result), m_fastAccessComponents.ModelRenderers.end());
	}

	if (auto result = dynamic_cast<ECS::Components::CCamera*>(&p_component))
	{
		m_fastAccessComponents.Cameras.erase(std::remove(m_fastAccessComponents.Cameras.begin(), m_fastAccessComponents.Cameras.end(), result), m_fastAccessComponents.Cameras.end());
	}

	if (auto result = dynamic_cast<ECS::Components::CLight*>(&p_component))
	{
		m_fastAccessComponents.Lights.erase(std::remove(m_fastAccessComponents.Lights.begin(), m_fastAccessComponents.Lights.end(), result), m_fastAccessComponents.Lights.end());
	}
}
