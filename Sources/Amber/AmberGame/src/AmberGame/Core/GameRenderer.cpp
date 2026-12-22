#include "Amberpch.h"

#include "AmberGame/Core/GameRenderer.h"

#include "AmberCore/ECS/Actor.h"
#include "AmberCore/SceneSystem/Scene.h"
#include "AmberRendering/Resources/Texture.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"

AmberGame::Core::GameRenderer::GameRenderer(Context& p_context) :
m_context(p_context)
{
	m_emptyMaterial.SetShader(m_context.ShaderManager[":Shaders\\Unlit.glsl"]);
	m_emptyMaterial.SetUniform("u_Diffuse", glm::vec4(1.f, 0.f, 1.f, 1.f));
	m_emptyMaterial.SetUniform<AmberRendering::Resources::Texture*>("u_DiffuseMap", nullptr);

	m_context.Renderer->RegisterModelMatrixSender([this](const glm::mat4& p_modelMatrix)
	{
		m_context.EngineUBO->SetSubData(p_modelMatrix, 0);
	});

	m_context.Renderer->RegisterUserMatrixSender([this](const glm::mat4& p_userMatrix)
	{
		m_context.EngineUBO->SetSubData
		(
			p_userMatrix,

			// Offset of the user matrix in the engine UBO layout.
			sizeof(glm::mat4) +
			sizeof(glm::mat4) +
			sizeof(glm::mat4) +
			sizeof(glm::vec3) +
			sizeof(float)
		);
	});
}

void AmberGame::Core::GameRenderer::RenderScene()
{
	if (AmberCore::SceneSystem::Scene* currentScene = m_context.SceneManager.GetCurrentScene())
	{
		if (AmberCore::ECS::Components::CCamera* mainCameraComponent = m_context.Renderer->FindMainCamera(*currentScene))
		{
			if (mainCameraComponent->HasFrustumLightCulling())
			{
				UpdateLightsInFrustum(*currentScene, mainCameraComponent->GetCamera().GetFrustum());
			}
			else
			{
				UpdateLights(*currentScene);
			}

			auto [winWidth, winHeight] = m_context.Window->GetSize();

			if (winWidth == 0 || winHeight == 0)
			{
				return;
			}

			m_context.Renderer->SetViewport(0, 0, winWidth, winHeight);

			const glm::vec3& cameraPosition = mainCameraComponent->Owner.Transform.GetWorldPosition();
			const glm::quat& cameraRotation = mainCameraComponent->Owner.Transform.GetWorldRotation();
			AmberRendering::Entities::Camera& camera = mainCameraComponent->GetCamera();

			camera.ComputeMatrices(winWidth, winHeight, cameraPosition, cameraRotation);

			UpdateEngineUBO(*mainCameraComponent);

			m_context.Renderer->Clear(camera, true, true, false);

			uint8_t glState = m_context.Renderer->FetchGLState();
			m_context.Renderer->ApplyStateMask(glState);
			m_context.Renderer->RenderScene(*currentScene, cameraPosition, camera, nullptr, &m_emptyMaterial);
			m_context.Renderer->ApplyStateMask(glState);
		}
		else
		{
			m_context.Renderer->SetClearColor(0.0f, 0.0f, 0.0f);
			m_context.Renderer->Clear(true, true, false);
		}
	}
}

void AmberGame::Core::GameRenderer::UpdateEngineUBO(AmberCore::ECS::Components::CCamera& p_mainCamera)
{
	size_t offset = sizeof(glm::mat4);
	AmberRendering::Entities::Camera& camera = p_mainCamera.GetCamera();

	m_context.EngineUBO->SetSubData(camera.GetViewMatrix(), offset);
	m_context.EngineUBO->SetSubData(camera.GetProjectionMatrix(), offset);
	m_context.EngineUBO->SetSubData(p_mainCamera.Owner.Transform.GetWorldPosition(), offset);
}

void AmberGame::Core::GameRenderer::UpdateLights(AmberCore::SceneSystem::Scene& p_scene)
{
	PROFILER_SPY("Light SSBO Update");
	std::vector<glm::mat4> lightMatrices = m_context.Renderer->FindLightMatrices(p_scene);
	m_context.LightSSBO->SendBlocks<glm::mat4>(lightMatrices.data(), lightMatrices.size() * sizeof(glm::mat4));
}

void AmberGame::Core::GameRenderer::UpdateLightsInFrustum(AmberCore::SceneSystem::Scene& p_scene, const AmberRendering::Data::Frustum& p_frustum)
{
	PROFILER_SPY("Light SSBO Update (Frustum culled)");
	std::vector<glm::mat4> lightMatrices = m_context.Renderer->FindLightMatricesInFrustum(p_scene, p_frustum);
	m_context.LightSSBO->SendBlocks<glm::mat4>(lightMatrices.data(), lightMatrices.size() * sizeof(glm::mat4));
}
