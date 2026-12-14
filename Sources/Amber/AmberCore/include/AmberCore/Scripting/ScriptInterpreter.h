#pragma once

#include <vector>

#include <sol/sol.hpp>

#include "AmberCore/ECS/Components/Behavior.h"

namespace AmberCore::Scripting
{
	class ScriptInterpreter
	{
	public:
		ScriptInterpreter(const std::string& p_scriptRootFolder);
		~ScriptInterpreter();

		void CreateLuaContextAndBindGlobals();
		void DestroyLuaContext();

		void Consider(ECS::Components::Behavior* p_toConsider);
		void Unconsider(ECS::Components::Behavior* p_toUnconsider);

		void RefreshAll();
		bool IsOk() const;

	private:
		std::unique_ptr<sol::state> m_luaState;
		std::string m_scriptRootFolder;
		std::vector<ECS::Components::Behavior*> m_behaviors;
		bool m_isOk;
	};
}
