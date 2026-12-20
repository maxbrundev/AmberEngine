#include "Amberpch.h"

#include "AmberGame/Core/Game.h"

#include "AmberCore/SceneSystem/Scene.h"
#include "AmberRendering/Resources/Loaders/ShaderLoader.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

AmberGame::Core::Game::Game(Context& p_context) :
m_context(p_context),
m_gameRenderer(p_context),
m_fpsCounter(*p_context.Window)
#ifdef _DEBUG
,
m_driverInfo(*p_context.Driver, *p_context.Window),
m_gameProfiler(*p_context.Window, 0.25f),
m_frameInfo(*p_context.Renderer, *p_context.Window)
#endif
{
	m_context.UIManager->SetCanvas(m_canvas);
	m_canvas.AddPanel(m_fpsCounter);
	#ifdef _DEBUG
	m_canvas.AddPanel(m_driverInfo);
	m_canvas.AddPanel(m_gameProfiler);
	m_canvas.AddPanel(m_frameInfo);
	#endif

	m_context.SceneManager.LoadScene(m_context.ProjectSettings.GetOrDefault<std::string>("start_scene", "Scenes\\Main.amscene"));
	m_context.SceneManager.GetCurrentScene()->Play();
}

AmberGame::Core::Game::~Game()
{
	m_context.SceneManager.UnloadCurrentScene();
}

void AmberGame::Core::Game::PreUpdate()
{
	#ifdef _DEBUG
	PROFILER_SPY("Pre-Update");
	#endif
	m_context.Device->PollEvents();
}

void AmberGame::Core::Game::Update(float p_deltaTime)
{
	m_elapsed += p_deltaTime;

	m_context.EngineUBO->SetSubData(m_elapsed, 3 * sizeof(glm::mat4) + sizeof(glm::vec3));

	m_context.Renderer->ClearFrameInfo();

	if (AmberCore::SceneSystem::Scene* currentScene = m_context.SceneManager.GetCurrentScene())
	{
		{
			#ifdef _DEBUG
			PROFILER_SPY("Physics Update");
			#endif

			m_fixedUpdateAccumulator = std::min(m_fixedUpdateAccumulator + p_deltaTime, MAX_FIXED_UPDATE_TIME);

			while (m_fixedUpdateAccumulator >= m_fixedDeltaTime)
			{
				m_context.PhysicsEngine->Update(m_fixedDeltaTime);
				currentScene->FixedUpdate(m_fixedDeltaTime);

				m_fixedUpdateAccumulator -= m_fixedDeltaTime;
			}

			// The physics runs at a fixed step, the transforms are interpolated between its last two steps to move on every frame.
			m_context.PhysicsEngine->InterpolateTransforms(m_fixedUpdateAccumulator / m_fixedDeltaTime);
		}

		{
			#ifdef _DEBUG
			PROFILER_SPY("Scene Update");
			#endif
			currentScene->Update(p_deltaTime);
			currentScene->LateUpdate(p_deltaTime);
		}

		{
			#ifdef _DEBUG
			PROFILER_SPY("Audio Update");
			#endif
			m_context.AudioEngine->Update();
		}

		{
			#ifdef _DEBUG
			PROFILER_SPY("Render Scene");
			#endif
			m_gameRenderer.RenderScene();
		}

		{
			#ifdef _DEBUG
			PROFILER_SPY("Scene garbage collection");
			#endif
			currentScene->CollectGarbage();
		}
	}

	m_context.SceneManager.Update();

	if (m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_F12))
	{
		m_showDebugInformation = !m_showDebugInformation;
	}

	#ifdef _DEBUG
	if (m_context.InputManager->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_R))
	{
		AmberRendering::Resources::Loaders::ShaderLoader::Recompile(*m_context.ShaderManager[":Shaders\\Standard.glsl"], "Data\\Engine\\Shaders\\Standard.glsl");
	}
	#endif

	if (m_showDebugInformation)
	{
		m_fpsCounter.Update(p_deltaTime);
		#ifdef _DEBUG
		m_gameProfiler.Update(p_deltaTime);
		m_frameInfo.Update(p_deltaTime);
		#endif
		m_context.UIManager->Render();
		m_context.UIManager->PostRender();
	}
}

void AmberGame::Core::Game::PostUpdate()
{
	#ifdef _DEBUG
	PROFILER_SPY("Post-Update");
	#endif
	m_context.Window->SwapBuffers();
	m_context.InputManager->ClearEvents();
}
