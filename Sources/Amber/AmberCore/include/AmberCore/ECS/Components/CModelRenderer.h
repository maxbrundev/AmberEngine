#pragma once

#include "AmberCore/ECS/Components/AComponent.h"
#include "AmberRendering/Resources/Model.h"
#include "AmberRendering/Settings/EFrustumBehavior.h"
#include "AmberRendering/Settings/EFrustumBounding.h"
#include "AmberTools/Eventing/Event.h"

namespace AmberCore::ECS { class Actor; }

namespace AmberCore::ECS::Components
{
	class CModelRenderer : public AComponent
	{
	public:
		CModelRenderer(Actor& p_owner);
		virtual ~CModelRenderer() override = default;

		void SetModel(AmberRendering::Resources::Model* p_model);
		AmberRendering::Resources::Model* GetModel() const;

		void SetFrustumBehavior(AmberRendering::Settings::EFrustumBehavior p_boundingMode);
		AmberRendering::Settings::EFrustumBehavior GetFrustumBehavior() const;

		void SetFrustumBounding(AmberRendering::Settings::EFrustumBounding p_boundingMode);
		AmberRendering::Settings::EFrustumBounding GetFrustumBounding() const;

		const AmberRendering::Geometry::BoundingSphere& GetCustomBoundingSphere() const;
		void SetCustomBoundingSphere(const AmberRendering::Geometry::BoundingSphere& p_boundingSphere);

		virtual std::string GetName() override;

		virtual void OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;
		virtual void OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node) override;

		virtual void OnInspector(AmberUI::WidgetContainer& p_root) override;
		virtual void OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components) override;

	private:
		AmberRendering::Resources::Model* m_model = nullptr;
		AmberTools::Eventing::Event<> m_modelChangedEvent;
		AmberRendering::Geometry::BoundingSphere m_customBoundingSphere = { {}, 1.0f };
		AmberRendering::Settings::EFrustumBehavior m_frustumBehavior = AmberRendering::Settings::EFrustumBehavior::CULL_MODEL;
		AmberRendering::Settings::EFrustumBounding m_frustumBounding = AmberRendering::Settings::EFrustumBounding::SPHERE;
	};
}
