#include "Amberpch.h"

#include "AmberEditor/Core/Editor.h"

#include "AmberCore/SceneSystem/Scene.h"
#include "AmberEditor/Data/EditorConstants.h"
#include "AmberEditor/Panels/AssetBrowser.h"
#include "AmberEditor/Panels/AssetProperties.h"
#include "AmberEditor/Panels/AssetView.h"
#include "AmberEditor/Panels/Console.h"
#include "AmberEditor/Panels/DriverInfoPanel.h"
#include "AmberEditor/Panels/FrameInfo.h"
#include "AmberEditor/Panels/GameView.h"
#include "AmberEditor/Panels/HardwareInfoPanel.h"
#include "AmberEditor/Panels/HelpWindow.h"
#include "AmberEditor/Panels/Hierarchy.h"
#include "AmberEditor/Panels/Inspector.h"
#include "AmberEditor/Panels/MaterialEditor.h"
#include "AmberEditor/Panels/MenuBar.h"
#include "AmberEditor/Panels/ProfilerPanel.h"
#include "AmberEditor/Panels/ProjectSettings.h"
#include "AmberEditor/Panels/SceneView.h"
#include "AmberEditor/Panels/Toolbar.h"
#include "AmberEditor/Settings/EditorSettings.h"
#include "AmberTools/Analytics/Profiling/Profiler.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"
#include "AmberTools/Global/ServiceLocator.h"

AmberEditor::Core::Editor::Editor(Context& p_context) :
m_context(p_context),
m_editorRenderer(p_context),
m_panelsManager(m_canvas),
m_editorActions(m_context, m_editorRenderer, m_panelsManager)
{
	AmberTools::Global::ServiceLocator::Provide(*this);

	Settings::EditorSettings::Load();

	InitializeUI();

	m_context.SceneManager.LoadEmptyLightedScene();
}

AmberEditor::Core::Editor::~Editor()
{
	Settings::EditorSettings::Save();

	m_context.SceneManager.UnloadCurrentScene();
}

void AmberEditor::Core::Editor::PreUpdate()
{
	PROFILER_SPY("Editor Pre-Update");

	m_context.Device->PollEvents();
	m_context.Renderer->SetClearColor(0.0f, 0.0f, 0.0f);
	m_context.Renderer->Clear();
	m_context.Renderer->ClearFrameInfo();
}

void AmberEditor::Core::Editor::Update(float p_deltaTime)
{
	HandleGlobalShortcuts();
	UpdateCurrentEditorMode(p_deltaTime);
	PrepareRendering(p_deltaTime);
	RenderViews(p_deltaTime);
	UpdateEditorPanels(p_deltaTime);

	ImGui::GetIO().DisableMouseUpdate = m_context.Window->GetCursorMode() == AmberWindowing::Context::ECursorMode::DISABLED;

	RenderEditorUI(p_deltaTime);

	m_editorActions.ExecuteDelayedActions();
}

void AmberEditor::Core::Editor::HandleGlobalShortcuts()
{
	auto& sceneView = m_panelsManager.GetPanelAs<AmberEditor::Panels::SceneView>(Data::EditorConstants::EDITOR_PANEL_SCENE_VIEW_TITLE);
	auto& hierarchy = m_panelsManager.GetPanelAs<AmberEditor::Panels::Hierarchy>(Data::EditorConstants::EDITOR_PANEL_HIERARCHY_TITLE);

	if (m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_DELETE) && m_editorActions.IsAnyActorSelected() && (sceneView.IsFocused() || hierarchy.IsFocused()))
	{
		m_editorActions.DestroySelectedActors();
	}

	if (m_context.InputManager->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN
		&& m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_D)
		&& m_editorActions.IsAnyActorSelected() && (sceneView.IsFocused() || hierarchy.IsFocused()))
	{
		m_editorActions.DuplicateSelectedActors();
	}
}

void AmberEditor::Core::Editor::PrepareRendering(float p_deltaTime)
{
	PROFILER_SPY("Engine UBO Update");
	m_context.EngineUBO->SetSubData(m_context.Device->GetElapsedTime(), 3 * sizeof(glm::mat4) + sizeof(glm::vec3));
}

void AmberEditor::Core::Editor::RenderEditorUI(float p_deltaTime)
{
	PROFILER_SPY("Editor UI Rendering");

	m_editorRenderer.RenderUI();
}

void AmberEditor::Core::Editor::UpdateEditorPanels(float p_deltaTime)
{
	const auto& frameInfo = m_panelsManager.GetPanelAs<AmberEditor::Panels::FrameInfo>(Data::EditorConstants::EDITOR_PANEL_FRAME_INFO_TITLE);
	auto& hardwareInfo = m_panelsManager.GetPanelAs<AmberEditor::Panels::HardwareInfoPanel>("Hardware Info");
	auto& profiler = m_panelsManager.GetPanelAs<AmberEditor::Panels::ProfilerPanel>("Profiler");

	auto& sceneView = m_panelsManager.GetPanelAs<AmberEditor::Panels::SceneView>("Scene View");
	auto& menuBar = m_panelsManager.GetPanelAs<AmberEditor::Panels::MenuBar>(Data::EditorConstants::EDITOR_PANEL_MENU_BAR_TITLE);

	menuBar.HandleShortcuts(p_deltaTime);

	// The first frame is skipped so that the scene view is the first view to be focused.
	if (m_elapsedFrames == 1)
	{
		sceneView.Focus();
	}

	if (frameInfo.IsOpened())
	{
		PROFILER_SPY("Frame Info Update");
		frameInfo.Update(p_deltaTime);
	}

	if (profiler.IsOpened())
	{
		PROFILER_SPY("Profiler Update");
		profiler.Update(p_deltaTime);
	}

	if (hardwareInfo.IsOpened())
	{
		PROFILER_SPY("Hardware Info Update");
		hardwareInfo.Update(p_deltaTime);
	}
}

void AmberEditor::Core::Editor::PostUpdate()
{
	PROFILER_SPY("Editor Post-Update");

	PostRenderUI();
	m_context.Window->SwapBuffers();
	m_context.InputManager->ClearEvents();

	++m_elapsedFrames;
}

void AmberEditor::Core::Editor::UpdateCurrentEditorMode(float p_deltaTime)
{
	if (EditorAction::EEditorMode editorMode = m_editorActions.GetCurrentEditorMode(); editorMode == EditorAction::EEditorMode::PLAY || editorMode == EditorAction::EEditorMode::FRAME_BY_FRAME)
	{
		UpdatePlayMode(p_deltaTime);
	}
	else
	{
		UpdateEditMode(p_deltaTime);
	}

	{
		PROFILER_SPY("Scene garbage collection");
		m_context.SceneManager.GetCurrentScene()->CollectGarbage();
		m_context.SceneManager.Update();
	}
}

void AmberEditor::Core::Editor::RenderViews(float p_deltaTime)
{
	auto& sceneView = m_panelsManager.GetPanelAs<AmberEditor::Panels::SceneView>(Data::EditorConstants::EDITOR_PANEL_SCENE_VIEW_TITLE);
	auto& gameView = m_panelsManager.GetPanelAs<AmberEditor::Panels::GameView>("Game View");
	auto& assetView = m_panelsManager.GetPanelAs<AmberEditor::Panels::AssetView>("Asset View");

	{
		PROFILER_SPY("Editor Views Update");

		assetView.Update(p_deltaTime);
		gameView.Update(p_deltaTime);
		sceneView.Update(p_deltaTime);
	}

	if (assetView.IsOpened())
	{
		PROFILER_SPY("Asset View Rendering");

		m_context.SimulatedLightSSBO->Bind(0);
		assetView.Render();
		m_context.SimulatedLightSSBO->Unbind();
	}

	m_context.LightSSBO->Bind(0);

	if (gameView.IsOpened())
	{
		PROFILER_SPY("Game View Rendering");

		gameView.Render();
	}

	if (sceneView.IsOpened())
	{
		PROFILER_SPY("Scene View Rendering");

		sceneView.Render();
	}

	m_context.LightSSBO->Unbind();
}

void AmberEditor::Core::Editor::PostRenderUI() const
{
	m_context.UIManager->PostRender();
}

void AmberEditor::Core::Editor::InitializeUI()
{
	AmberUI::Panels::PanelSettings settings;
	settings.Closable = true;
	settings.Dockable = true;

	m_panelsManager.CreatePanel<AmberEditor::Panels::MenuBar>(Data::EditorConstants::EDITOR_PANEL_MENU_BAR_TITLE);
	m_panelsManager.CreatePanel<AmberEditor::Panels::AssetBrowser>("Asset Browser", true, settings, m_context.EngineAssetsPath, m_context.ProjectAssetsPath, m_context.ProjectScriptsPath);
	m_panelsManager.CreatePanel<AmberEditor::Panels::SceneView>(Data::EditorConstants::EDITOR_PANEL_SCENE_VIEW_TITLE, true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::GameView>("Game View", true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::Hierarchy>(Data::EditorConstants::EDITOR_PANEL_HIERARCHY_TITLE, true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::Inspector>(Data::EditorConstants::EDITOR_PANEL_INSPECTOR_TITLE, true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::FrameInfo>(Data::EditorConstants::EDITOR_PANEL_FRAME_INFO_TITLE, true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::HelpWindow>("Help", false, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::ProfilerPanel>("Profiler", true, settings, 0.25f);
	m_panelsManager.CreatePanel<AmberEditor::Panels::DriverInfoPanel>("Driver Info", true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::MaterialEditor>("Material Editor", false, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::AssetView>("Asset View", false, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::HardwareInfoPanel>("Hardware Info", false, settings, 0.1f, 50);
	m_panelsManager.CreatePanel<AmberEditor::Panels::AssetProperties>("Asset Properties", false, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::Console>("Console", true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::Toolbar>("Toolbar", true, settings);
	m_panelsManager.CreatePanel<AmberEditor::Panels::ProjectSettings>("Project Settings", false, settings);

	auto& hierarchy = m_panelsManager.GetPanelAs<AmberEditor::Panels::Hierarchy>(Data::EditorConstants::EDITOR_PANEL_HIERARCHY_TITLE);
	auto& inspector = m_panelsManager.GetPanelAs<AmberEditor::Panels::Inspector>(Data::EditorConstants::EDITOR_PANEL_INSPECTOR_TITLE);

	hierarchy.SelectActorEvent += [&](AmberCore::ECS::Actor& p_actor)
	{
		if (EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN)
		{
			EDITOR_EXEC(ToggleActorSelection(p_actor));
		}
		else
		{
			EDITOR_EXEC(SelectActor(p_actor));
		}
	};

	m_canvas.MakeDockspace(true);
	m_context.UIManager->SetCanvas(m_canvas);

	if (!Settings::EditorSettings::LATEST_LAYOUT.Get().empty())
	{
		m_context.UIManager->SetIniLayout(Settings::EditorSettings::LATEST_LAYOUT.Get());
	}
}

void AmberEditor::Core::Editor::UpdatePlayMode(float p_deltaTime)
{
	AmberCore::SceneSystem::Scene* currentScene = m_context.SceneManager.GetCurrentScene();

	// The game only receives the inputs while the Game View is focused.
	m_context.InputManager->SetEnabled(m_panelsManager.GetPanelAs<AmberEditor::Panels::GameView>("Game View").IsFocused());

	m_fixedUpdateAccumulator = std::min(m_fixedUpdateAccumulator + p_deltaTime, MAX_FIXED_UPDATE_TIME);

	while (m_fixedUpdateAccumulator >= m_fixedDeltaTime)
	{
		{
			PROFILER_SPY("Physics Update");
			m_context.PhysicsEngine->Update(m_fixedDeltaTime);
		}

		{
			PROFILER_SPY("FixedUpdate");
			currentScene->FixedUpdate(m_fixedDeltaTime);
		}

		m_fixedUpdateAccumulator -= m_fixedDeltaTime;
	}

	// The physics runs at a fixed step, the transforms are interpolated between its last two steps to move on every frame.
	m_context.PhysicsEngine->InterpolateTransforms(m_fixedUpdateAccumulator / m_fixedDeltaTime);

	{
		PROFILER_SPY("Update");
		currentScene->Update(p_deltaTime);
	}

	{
		PROFILER_SPY("LateUpdate");
		currentScene->LateUpdate(p_deltaTime);
	}

	m_context.InputManager->SetEnabled(true);

	{
		PROFILER_SPY("Audio Update");
		m_context.AudioEngine->Update();
	}

	if (m_editorActions.GetCurrentEditorMode() == EditorAction::EEditorMode::FRAME_BY_FRAME)
	{
		m_editorActions.PauseGame();
	}

	if (m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_ESCAPE))
	{
		m_editorActions.StopPlaying();
	}
}

void AmberEditor::Core::Editor::UpdateEditMode(float p_deltaTime)
{
	if (m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_F5))
	{
		m_editorActions.StartPlaying();
	}
}

AmberEditor::Core::EditorRenderer& AmberEditor::Core::Editor::GetRenderer()
{
	return m_editorRenderer;
}
