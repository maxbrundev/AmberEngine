#include "Amberpch.h"

#include "AmberCore/Scripting/LuaActorBinder.h"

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
#include "AmberCore/ECS/Components/CTransform.h"

void AmberCore::Scripting::LuaActorBinder::BindActor(sol::state& p_luaState)
{
	p_luaState.new_usertype<ECS::Actor>("Actor",
		"GetName", &ECS::Actor::GetName,
		"SetName", &ECS::Actor::SetName,
		"GetTag", &ECS::Actor::GetTag,
		"SetTag", &ECS::Actor::SetTag,
		"GetChildren", &ECS::Actor::GetChildren,
		"GetID", &ECS::Actor::GetID,
		"GetParent", &ECS::Actor::GetParent,
		"SetParent", sol::overload
		(
			[](ECS::Actor& p_this, ECS::Actor& p_parent)
			{
				p_this.SetParent(p_parent);
			},
			&ECS::Actor::SetParent
		),
		"RemoveParent", sol::overload
		(
			[](ECS::Actor& p_this)
			{
				p_this.RemoveParent();
			},
			&ECS::Actor::RemoveParent
		),
		"Destroy", &ECS::Actor::MarkAsDestroy,
		"IsSelfActive", &ECS::Actor::IsSelfActive,
		"IsActive", &ECS::Actor::IsActive,
		"SetActive", &ECS::Actor::SetActive,

		"GetTransform", &ECS::Actor::GetComponent<ECS::Components::CTransform>,
		"GetPhysicalObject", &ECS::Actor::GetComponent<ECS::Components::CPhysicalObject>,
		"GetPhysicalBox", &ECS::Actor::GetComponent<ECS::Components::CPhysicalBox>,
		"GetPhysicalSphere", &ECS::Actor::GetComponent<ECS::Components::CPhysicalSphere>,
		"GetPhysicalCapsule", &ECS::Actor::GetComponent<ECS::Components::CPhysicalCapsule>,
		"GetCamera", &ECS::Actor::GetComponent<ECS::Components::CCamera>,
		"GetLight", &ECS::Actor::GetComponent<ECS::Components::CLight>,
		"GetPointLight", &ECS::Actor::GetComponent<ECS::Components::CPointLight>,
		"GetSpotLight", &ECS::Actor::GetComponent<ECS::Components::CSpotLight>,
		"GetDirectionalLight", &ECS::Actor::GetComponent<ECS::Components::CDirectionalLight>,
		"GetAmbientBoxLight", &ECS::Actor::GetComponent<ECS::Components::CAmbientBoxLight>,
		"GetAmbientSphereLight", &ECS::Actor::GetComponent<ECS::Components::CAmbientSphereLight>,
		"GetModelRenderer", &ECS::Actor::GetComponent<ECS::Components::CModelRenderer>,
		"GetMaterialRenderer", &ECS::Actor::GetComponent<ECS::Components::CMaterialRenderer>,
		"GetAudioSource", &ECS::Actor::GetComponent<ECS::Components::CAudioSource>,
		"GetAudioListener", &ECS::Actor::GetComponent<ECS::Components::CAudioListener>,
		"GetCharacterController", &ECS::Actor::GetComponent<ECS::Components::CCharacterController>,

		"GetBehavior", [](ECS::Actor& p_this, const std::string& p_name)
		{
			sol::table result = sol::nil;

			ECS::Components::Behavior* behavior = p_this.GetBehavior(p_name);

			if (behavior)
			{
				result = behavior->GetTable();
			}

			return result;
		},

		"AddTransform", &ECS::Actor::AddComponent<ECS::Components::CTransform>,
		"AddModelRenderer", &ECS::Actor::AddComponent<ECS::Components::CModelRenderer>,
		"AddPhysicalBox", &ECS::Actor::AddComponent<ECS::Components::CPhysicalBox>,
		"AddPhysicalSphere", &ECS::Actor::AddComponent<ECS::Components::CPhysicalSphere>,
		"AddPhysicalCapsule", &ECS::Actor::AddComponent<ECS::Components::CPhysicalCapsule>,
		"AddCamera", &ECS::Actor::AddComponent<ECS::Components::CCamera>,
		"AddPointLight", &ECS::Actor::AddComponent<ECS::Components::CPointLight>,
		"AddSpotLight", &ECS::Actor::AddComponent<ECS::Components::CSpotLight>,
		"AddDirectionalLight", &ECS::Actor::AddComponent<ECS::Components::CDirectionalLight>,
		"AddAmbientBoxLight", &ECS::Actor::AddComponent<ECS::Components::CAmbientBoxLight>,
		"AddAmbientSphereLight", &ECS::Actor::AddComponent<ECS::Components::CAmbientSphereLight>,
		"AddMaterialRenderer", &ECS::Actor::AddComponent<ECS::Components::CMaterialRenderer>,
		"AddAudioSource", &ECS::Actor::AddComponent<ECS::Components::CAudioSource>,
		"AddAudioListener", &ECS::Actor::AddComponent<ECS::Components::CAudioListener>,
		"AddCharacterController", &ECS::Actor::AddComponent<ECS::Components::CCharacterController>,

		"RemoveModelRenderer", &ECS::Actor::RemoveComponent<ECS::Components::CModelRenderer>,
		"RemovePhysicalBox", &ECS::Actor::RemoveComponent<ECS::Components::CPhysicalBox>,
		"RemovePhysicalSphere", &ECS::Actor::RemoveComponent<ECS::Components::CPhysicalSphere>,
		"RemovePhysicalCapsule", &ECS::Actor::RemoveComponent<ECS::Components::CPhysicalCapsule>,
		"RemoveCamera", &ECS::Actor::RemoveComponent<ECS::Components::CCamera>,
		"RemovePointLight", &ECS::Actor::RemoveComponent<ECS::Components::CPointLight>,
		"RemoveSpotLight", &ECS::Actor::RemoveComponent<ECS::Components::CSpotLight>,
		"RemoveDirectionalLight", &ECS::Actor::RemoveComponent<ECS::Components::CDirectionalLight>,
		"RemoveAmbientBoxLight", &ECS::Actor::RemoveComponent<ECS::Components::CAmbientBoxLight>,
		"RemoveAmbientSphereLight", &ECS::Actor::RemoveComponent<ECS::Components::CAmbientSphereLight>,
		"RemoveMaterialRenderer", &ECS::Actor::RemoveComponent<ECS::Components::CMaterialRenderer>,
		"RemoveAudioSource", &ECS::Actor::RemoveComponent<ECS::Components::CAudioSource>,
		"RemoveAudioListener", &ECS::Actor::RemoveComponent<ECS::Components::CAudioListener>,
		"RemoveCharacterController", &ECS::Actor::RemoveComponent<ECS::Components::CCharacterController>,

		"AddBehavior", &ECS::Actor::AddBehavior,
		"RemoveBehavior", sol::overload
		(
			sol::resolve<bool(ECS::Components::Behavior&)>(&ECS::Actor::RemoveBehavior),
			sol::resolve<bool(const std::string&)>(&ECS::Actor::RemoveBehavior)
		)
	);
}
