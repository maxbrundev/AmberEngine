#include "Amberpch.h"

#include "AmberCore/ECS/Components/Behavior.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/ECS/Components/CPhysicalObject.h"
#include "AmberDebug/Logger.h"
#include "AmberUI/Widgets/TextColored.h"

AmberTools::Eventing::Event<AmberCore::ECS::Components::Behavior*> AmberCore::ECS::Components::Behavior::CREATED_EVENT;
AmberTools::Eventing::Event<AmberCore::ECS::Components::Behavior*> AmberCore::ECS::Components::Behavior::DESTROYED_EVENT;

AmberCore::ECS::Components::Behavior::Behavior(ECS::Actor& p_owner, const std::string& p_name) :
AComponent(p_owner),
Name(p_name)
{
	CREATED_EVENT.Invoke(this);
}

AmberCore::ECS::Components::Behavior::~Behavior()
{
	DESTROYED_EVENT.Invoke(this);
}

std::string AmberCore::ECS::Components::Behavior::GetName()
{
	return "Behavior";
}

bool AmberCore::ECS::Components::Behavior::RegisterToLuaContext(sol::state& p_luaState, const std::string& p_scriptFolder)
{
	sol::protected_function_result result = p_luaState.safe_script_file(p_scriptFolder + Name + ".lua", &sol::script_pass_on_error);

	if (!result.valid())
	{
		sol::error err = result;
		AB_LOG_ERROR(err.what());
		return false;
	}
	else
	{
		if (result.return_count() == 1 && result[0].is<sol::table>())
		{
			m_object = result[0];
			m_object["owner"] = &Owner;
			return true;
		}
		else
		{
			AB_LOG_ERROR("'" + Name + ".lua' is missing a return expression");
			return false;
		}
	}
}

void AmberCore::ECS::Components::Behavior::UnregisterFromLuaContext()
{
	m_object = sol::nil;
}

sol::table& AmberCore::ECS::Components::Behavior::GetTable()
{
	return m_object;
}

void AmberCore::ECS::Components::Behavior::OnAwake()
{
	LuaCall("OnAwake");
}

void AmberCore::ECS::Components::Behavior::OnStart()
{
	LuaCall("OnStart");
}

void AmberCore::ECS::Components::Behavior::OnEnable()
{
	LuaCall("OnEnable");
}

void AmberCore::ECS::Components::Behavior::OnDisable()
{
	LuaCall("OnDisable");
}

void AmberCore::ECS::Components::Behavior::OnDestroy()
{
	LuaCall("OnDestroy");
}

void AmberCore::ECS::Components::Behavior::OnUpdate(float p_deltaTime)
{
	LuaCall("OnUpdate", p_deltaTime);
}

void AmberCore::ECS::Components::Behavior::OnFixedUpdate(float p_deltaTime)
{
	LuaCall("OnFixedUpdate", p_deltaTime);
}

void AmberCore::ECS::Components::Behavior::OnLateUpdate(float p_deltaTime)
{
	LuaCall("OnLateUpdate", p_deltaTime);
}

void AmberCore::ECS::Components::Behavior::OnCollisionEnter(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnCollisionStart", p_otherObject);
	LuaCall("OnCollisionEnter", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnCollisionStay(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnCollisionStay", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnCollisionExit(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnCollisionStop", p_otherObject);
	LuaCall("OnCollisionExit", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnTriggerEnter(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnTriggerStart", p_otherObject);
	LuaCall("OnTriggerEnter", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnTriggerStay(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnTriggerStay", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnTriggerExit(Components::CPhysicalObject& p_otherObject)
{
	LuaCall("OnTriggerStop", p_otherObject);
	LuaCall("OnTriggerExit", p_otherObject);
}

void AmberCore::ECS::Components::Behavior::OnSerialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
}

void AmberCore::ECS::Components::Behavior::OnDeserialize(tinyxml2::XMLDocument& p_doc, tinyxml2::XMLNode* p_node)
{
}

void AmberCore::ECS::Components::Behavior::OnInspector(AmberUI::WidgetContainer& p_root)
{
	if (m_object.valid())
	{
		p_root.CreateWidget<AmberUI::Widgets::TextColored>("Ready", AmberRendering::Data::Color::GREEN);
		p_root.CreateWidget<AmberUI::Widgets::TextColored>("Your script was successfully interpreted by the engine", AmberRendering::Data::Color::WHITE);
	}
	else
	{
		p_root.CreateWidget<AmberUI::Widgets::TextColored>("Compilation failed!", AmberRendering::Data::Color::RED);
		p_root.CreateWidget<AmberUI::Widgets::TextColored>("Check the console for more information", AmberRendering::Data::Color::WHITE);
	}
}

void AmberCore::ECS::Components::Behavior::OnInspector(AmberUI::WidgetContainer& p_root, const std::vector<ECS::Components::AComponent*>& p_components)
{
	OnInspector(p_root);
}
