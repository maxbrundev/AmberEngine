#include "Amberpch.h"

#include "AmberGame/Core/Context.h"

#include "AmberTools/Global/ServiceLocator.h"

AmberGame::Core::Context::Context() :
EngineAssetsPath("Data\\Engine\\"),
ProjectAssetsPath("Data\\User\\Assets\\"),
ProjectScriptsPath("Data\\User\\Scripts\\"),
ProjectSettings("Data\\User\\Game.ini"),
SceneManager(ProjectAssetsPath)
{
	AmberCore::ResourceManagement::ModelManager::ProvideAssetPaths(ProjectAssetsPath, EngineAssetsPath);
	AmberCore::ResourceManagement::TextureManager::ProvideAssetPaths(ProjectAssetsPath, EngineAssetsPath);
	AmberCore::ResourceManagement::ShaderManager::ProvideAssetPaths(ProjectAssetsPath, EngineAssetsPath);
	AmberCore::ResourceManagement::MaterialManager::ProvideAssetPaths(ProjectAssetsPath, EngineAssetsPath);
	AmberCore::ResourceManagement::SoundManager::ProvideAssetPaths(ProjectAssetsPath, EngineAssetsPath);

	AmberWindowing::Settings::DeviceSettings deviceSettings;
	deviceSettings.ContextVersionMajor = 4;
	deviceSettings.ContextVersionMinor = 3;
	deviceSettings.DebugProfile = false;

	const std::string executableName = ProjectSettings.GetOrDefault<std::string>("executable_name", "Amber Game");

	AmberWindowing::Settings::WindowSettings windowSettings;
	windowSettings.Title = executableName.c_str();
	windowSettings.Width = static_cast<uint16_t>(ProjectSettings.GetOrDefault<int>("x_resolution", 1280));
	windowSettings.Height = static_cast<uint16_t>(ProjectSettings.GetOrDefault<int>("y_resolution", 720));
	windowSettings.FullScreen = ProjectSettings.GetOrDefault<bool>("fullscreen", false);
	windowSettings.Resizable = false;
	windowSettings.Vsync = ProjectSettings.GetOrDefault<bool>("vsync", true);
	windowSettings.Samples = static_cast<uint8_t>(ProjectSettings.GetOrDefault<int>("samples", 4));

	Device = std::make_unique<AmberWindowing::Context::Device>(deviceSettings);
	Window = std::make_unique<AmberWindowing::Context::Window>(*Device, windowSettings);

	auto [monWidth, monHeight] = Device->GetMonitorSize();
	auto [winWidth, winHeight] = Window->GetSize();
	Window->SetPosition(monWidth / 2 - winWidth / 2, monHeight / 2 - winHeight / 2);

	InputManager = std::make_unique<AmberWindowing::Inputs::InputManager>(*Window);

	AmberRendering::Settings::DriverSettings driverSettings;
	driverSettings.EnableDepthTest = true;
	driverSettings.EnableBlend = true;
	driverSettings.EnableBackFaceCulling = true;
	driverSettings.EnableMultisample = ProjectSettings.GetOrDefault<bool>("multisampling", true);
	driverSettings.EnableDebugCallback = false;

	Driver = std::make_unique<AmberRendering::Context::Driver>(driverSettings);
	Renderer = std::make_unique<AmberCore::Rendering::ECSRenderer>(*Driver);

	UIManager = std::make_unique<AmberUI::Core::UIManager>(Window->GetGlfwWindow());
	UIManager->LoadFont("Ruda_Small", EngineAssetsPath + "Fonts\\Ruda-Bold.ttf", 12);
	UIManager->LoadFont("Ruda_Medium", EngineAssetsPath + "Fonts\\Ruda-Bold.ttf", 14);
	UIManager->LoadFont("Ruda_Big", EngineAssetsPath + "Fonts\\Ruda-Bold.ttf", 16);
	UIManager->UseFont("Ruda_Medium");
	UIManager->EnableEditorLayoutSave(false);
	UIManager->EnableDocking(false);

	PhysicsEngine = std::make_unique<AmberPhysics::Core::PhysicsEngine>(AmberPhysics::Settings::PhysicsSettings{ { 0.0f, ProjectSettings.GetOrDefault<float>("gravity", -9.81f), 0.0f } });

	AudioEngine = std::make_unique<AmberAudio::Core::AudioEngine>(ProjectAssetsPath);
	AudioPlayer = std::make_unique<AmberAudio::Core::AudioPlayer>(*AudioEngine);

	ScriptInterpreter = std::make_unique<AmberCore::Scripting::ScriptInterpreter>(ProjectScriptsPath);

	AmberTools::Global::ServiceLocator::Provide(*Window);
	AmberTools::Global::ServiceLocator::Provide(*InputManager);
	AmberTools::Global::ServiceLocator::Provide(*Renderer);
	AmberTools::Global::ServiceLocator::Provide(ModelManager);
	AmberTools::Global::ServiceLocator::Provide(TextureManager);
	AmberTools::Global::ServiceLocator::Provide(ShaderManager);
	AmberTools::Global::ServiceLocator::Provide(MaterialManager);
	AmberTools::Global::ServiceLocator::Provide(SoundManager);
	AmberTools::Global::ServiceLocator::Provide<AmberCore::SceneSystem::SceneManager>(SceneManager);
	AmberTools::Global::ServiceLocator::Provide<AmberUI::Core::UIManager>(*UIManager);
	AmberTools::Global::ServiceLocator::Provide<AmberPhysics::Core::PhysicsEngine>(*PhysicsEngine);
	AmberTools::Global::ServiceLocator::Provide<AmberAudio::Core::AudioEngine>(*AudioEngine);
	AmberTools::Global::ServiceLocator::Provide<AmberAudio::Core::AudioPlayer>(*AudioPlayer);

	EngineUBO = std::make_unique<AmberRendering::Buffers::UniformBuffer>
	(
		sizeof(glm::mat4) +
		sizeof(glm::mat4) +
		sizeof(glm::mat4) +
		sizeof(glm::vec3) +
		sizeof(float) +
		sizeof(glm::mat4),
		0, 0,
		AmberRendering::Buffers::EAccessSpecifier::STREAM_DRAW
	);

	LightSSBO = std::make_unique<AmberRendering::Buffers::ShaderStorageBuffer>(AmberRendering::Buffers::EAccessSpecifier::STREAM_DRAW);
	LightSSBO->Bind(0);
}

AmberGame::Core::Context::~Context()
{
	ModelManager.UnloadResources();
	TextureManager.UnloadResources();
	ShaderManager.UnloadResources();
	MaterialManager.UnloadResources();
	SoundManager.UnloadResources();
}
