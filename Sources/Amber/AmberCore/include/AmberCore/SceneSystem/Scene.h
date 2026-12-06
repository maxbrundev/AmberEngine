#pragma once

#include "tinyxml2.h"

#include "AmberCore/API/ISerializable.h"
#include "AmberCore/ECS/Components/CCamera.h"

namespace AmberCore::ECS
{
	class Actor;
}

namespace AmberCore::ECS::Components
{
	class AComponent;
	class CLight;
	class CModelRenderer;

}

namespace AmberCore::SceneSystem
{
	class Scene : public API::ISerializable
	{
	public:
		static AmberTools::Eventing::Event<bool> DIRTY_EVENT;

	public:
		struct FastAccessComponents
		{
			std::vector<ECS::Components::CModelRenderer*> ModelRenderers;
			std::vector<ECS::Components::CCamera*>        Cameras;
			std::vector<ECS::Components::CLight*>         Lights;
		};

		Scene() = default;
		~Scene();

		void Play();
		bool IsPlaying() const;
		void Update(float p_deltaTime);
		void FixedUpdate(float p_deltaTime);
		void LateUpdate(float p_deltaTime);
		void AddActor(ECS::Actor* p_actor);
		ECS::Actor& CreateActor();
		ECS::Actor& CreateActor(const std::string& p_name, const std::string& p_tag = "");
		bool DestroyActor(ECS::Actor& p_target);
		ECS::Actor* FindActorByID(int64_t p_id);
		ECS::Actor* FindActorByName(const std::string& p_name);
		ECS::Actor* FindActorByTag(const std::string& p_tag);
		std::vector<std::reference_wrapper<ECS::Actor>> FindActorsByName(const std::string& p_name);
		std::vector<std::reference_wrapper<ECS::Actor>> FindActorsByTag(const std::string& p_tag);
		void CollectGarbage();
		void SetDirty(bool p_isDirty);
		void OnComponentAdded(ECS::Components::AComponent& p_component);
		void OnComponentRemoved(ECS::Components::AComponent& p_component);

		std::vector<ECS::Actor*>& GetActors();

		const FastAccessComponents& GetFastAccessComponents() const;

		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

	private:
		int64_t m_availableID = 1;
		std::vector<ECS::Actor*> m_actors;
		FastAccessComponents m_fastAccessComponents;
		bool m_isDirty = false;
		bool m_isPlaying = false;
	};
}
