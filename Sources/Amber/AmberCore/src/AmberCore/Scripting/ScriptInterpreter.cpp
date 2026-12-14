#include "Amberpch.h"

#include "AmberCore/Scripting/ScriptInterpreter.h"

#include "AmberCore/Scripting/LuaBinder.h"
#include "AmberDebug/Logger.h"

AmberCore::Scripting::ScriptInterpreter::ScriptInterpreter(const std::string& p_scriptRootFolder) :
m_scriptRootFolder(p_scriptRootFolder)
{
	CreateLuaContextAndBindGlobals();

	ECS::Components::Behavior::CREATED_EVENT += std::bind(&ScriptInterpreter::Consider, this, std::placeholders::_1);
	ECS::Components::Behavior::DESTROYED_EVENT += std::bind(&ScriptInterpreter::Unconsider, this, std::placeholders::_1);
}

AmberCore::Scripting::ScriptInterpreter::~ScriptInterpreter()
{
	DestroyLuaContext();
}

void AmberCore::Scripting::ScriptInterpreter::CreateLuaContextAndBindGlobals()
{
	if (!m_luaState)
	{
		m_luaState = std::make_unique<sol::state>();
		m_luaState->open_libraries(sol::lib::base, sol::lib::math);
		LuaBinder::CallBinders(*m_luaState);
		m_isOk = true;

		std::for_each(m_behaviors.begin(), m_behaviors.end(), [this](ECS::Components::Behavior* p_behavior)
		{
			if (!p_behavior->RegisterToLuaContext(*m_luaState, m_scriptRootFolder))
			{
				m_isOk = false;
			}
		});

		if (!m_isOk)
		{
			AB_LOG_ERROR("Script interpreter failed to register scripts. Check your Lua scripts");
		}
	}
}

void AmberCore::Scripting::ScriptInterpreter::DestroyLuaContext()
{
	if (m_luaState)
	{
		std::for_each(m_behaviors.begin(), m_behaviors.end(), [](ECS::Components::Behavior* p_behavior)
		{
			p_behavior->UnregisterFromLuaContext();
		});

		m_luaState.reset();
		m_isOk = false;
	}
}

void AmberCore::Scripting::ScriptInterpreter::Consider(ECS::Components::Behavior* p_toConsider)
{
	if (m_luaState)
	{
		m_behaviors.push_back(p_toConsider);

		if (!p_toConsider->RegisterToLuaContext(*m_luaState, m_scriptRootFolder))
		{
			m_isOk = false;
		}
	}
}

void AmberCore::Scripting::ScriptInterpreter::Unconsider(ECS::Components::Behavior* p_toUnconsider)
{
	if (m_luaState)
	{
		p_toUnconsider->UnregisterFromLuaContext();
	}

	m_behaviors.erase(std::remove_if(m_behaviors.begin(), m_behaviors.end(), [p_toUnconsider](ECS::Components::Behavior* p_behavior)
	{
		return p_toUnconsider == p_behavior;
	}), m_behaviors.end());
}

void AmberCore::Scripting::ScriptInterpreter::RefreshAll()
{
	DestroyLuaContext();
	CreateLuaContextAndBindGlobals();
}

bool AmberCore::Scripting::ScriptInterpreter::IsOk() const
{
	return m_isOk;
}
