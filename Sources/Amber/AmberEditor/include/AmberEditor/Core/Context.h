#pragma once

#include "AmberAudio/Core/AudioEngine.h"
#include "AmberAudio/Core/AudioPlayer.h"
#include "AmberCore/Rendering/ECSRenderer.h"
#include "AmberCore/ResourceManagement/MaterialManager.h"
#include "AmberCore/ResourceManagement/ModelManager.h"
#include "AmberCore/ResourceManagement/ShaderManager.h"
#include "AmberCore/ResourceManagement/SoundManager.h"
#include "AmberCore/ResourceManagement/TextureManager.h"
#include "AmberCore/SceneSystem/SceneManager.h"
#include "AmberCore/Scripting/ScriptInterpreter.h"
#include "AmberEditor/Core/EditorResources.h"
#include "AmberEditor/Core/ShapeDrawer.h"
#include "AmberPhysics/Core/PhysicsEngine.h"
#include "AmberRendering/Buffers/ShaderStorageBuffer.h"
#include "AmberRendering/Buffers/UniformBuffer.h"
#include "AmberRendering/Context/Driver.h"
#include "AmberTools/FileSystem/IniFile.h"
#include "AmberUI/Core/UIManager.h"
#include "AmberWindowing/Context/Device.h"
#include "AmberWindowing/Context/Window.h"
#include "AmberWindowing/Inputs/InputManager.h"

namespace AmberEditor::Core
{
	class Context final
	{
	public:
		Context(const std::string& p_projectPath, const std::string& p_projectName);
		~Context();

		Context(const Context& p_other) = delete;
		Context(Context&& p_other) = delete;
		Context& operator=(const Context& p_other) = delete;
		Context& operator=(Context&& p_other) = delete;

		void ResetProjectSettings();
		bool IsProjectSettingsIntegrityVerified();
		void ApplyProjectSettings();

	public:
		const std::string ProjectPath;
		const std::string ProjectName;
		const std::string ProjectFilePath;
		const std::string EngineAssetsPath;
		const std::string EditorAssetsPath;
		const std::string ProjectAssetsPath;
		const std::string ProjectScriptsPath;

		std::unique_ptr<AmberWindowing::Context::Device> Device;
		std::unique_ptr<AmberWindowing::Context::Window> Window;
		std::unique_ptr<AmberRendering::Context::Driver> Driver;
		std::unique_ptr<AmberWindowing::Inputs::InputManager> InputManager;
		std::unique_ptr<AmberCore::Rendering::ECSRenderer> Renderer;
		std::unique_ptr<AmberUI::Core::UIManager> UIManager;
		std::unique_ptr<AmberRendering::Buffers::UniformBuffer> EngineUBO;
		std::unique_ptr<AmberRendering::Buffers::ShaderStorageBuffer> LightSSBO;
		std::unique_ptr<AmberRendering::Buffers::ShaderStorageBuffer> SimulatedLightSSBO;
		std::unique_ptr<Core::EditorResources> EditorResources;
		std::unique_ptr<Core::ShapeDrawer> ShapeDrawer;
		std::unique_ptr<AmberPhysics::Core::PhysicsEngine> PhysicsEngine;
		std::unique_ptr<AmberAudio::Core::AudioEngine> AudioEngine;
		std::unique_ptr<AmberAudio::Core::AudioPlayer> AudioPlayer;
		std::unique_ptr<AmberCore::Scripting::ScriptInterpreter> ScriptInterpreter;

		AmberCore::ResourceManagement::ModelManager ModelManager;
		AmberCore::ResourceManagement::TextureManager TextureManager;
		AmberCore::ResourceManagement::ShaderManager ShaderManager;
		AmberCore::ResourceManagement::MaterialManager MaterialManager;
		AmberCore::ResourceManagement::SoundManager SoundManager;

		AmberCore::SceneSystem::SceneManager SceneManager;

		AmberTools::FileSystem::IniFile ProjectSettings;

		AmberMaths::Transform SimulatedLightTransform;

	private:
		uint64_t m_deviceErrorEventListenerId;
	};
}
