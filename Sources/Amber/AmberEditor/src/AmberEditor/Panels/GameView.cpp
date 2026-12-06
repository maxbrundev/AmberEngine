#include "Amberpch.h"

#include "AmberEditor/Panels/GameView.h"

#include "AmberEditor/Core/EditorAction.h"

AmberEditor::Panels::GameView::GameView(const std::string& p_title, bool p_opened, AmberUI::Panels::PanelSettings p_panelSettings) :
AView(p_title, p_opened, p_panelSettings),
m_sceneManager(EDITOR_CONTEXT(SceneManager))
{
}

void AmberEditor::Panels::GameView::Update(float p_deltaTime)
{
	AView::Update(p_deltaTime);

	if (AmberCore::SceneSystem::Scene* currentScene = EDITOR_CONTEXT(SceneManager).GetCurrentScene())
	{
		if (AmberCore::ECS::Components::CCamera* cameraComponent = EDITOR_CONTEXT(Renderer)->FindMainCamera(*currentScene))
		{
			m_camera = cameraComponent->GetCamera();
			m_cameraPosition = cameraComponent->Owner.Transform.GetWorldPosition();
			m_cameraRotation = cameraComponent->Owner.Transform.GetWorldRotation();
			m_hasCamera = true;
			PrepareCamera();
		}
		else
		{
			m_camera.SetClearColor({ 0.f, 0.f, 0.f });
			m_hasCamera = false;
		}
	}
}

bool AmberEditor::Panels::GameView::HasCamera() const
{
	return m_hasCamera;
}

const AmberRendering::Data::Frustum* AmberEditor::Panels::GameView::GetActiveFrustum() const
{
	return m_hasCamera ? &m_camera.GetFrustum() : nullptr;
}

void AmberEditor::Panels::GameView::RenderImplementation()
{
	AmberCore::Rendering::ECSRenderer& baseRenderer = *EDITOR_CONTEXT(Renderer).get();
	AmberCore::SceneSystem::Scene& currentScene = *m_sceneManager.GetCurrentScene();

	m_frameBuffer.Bind();

	baseRenderer.Clear(m_camera);

	uint8_t glState = baseRenderer.FetchGLState();
	baseRenderer.ApplyStateMask(glState);

	if (m_hasCamera)
	{
		if (m_camera.HasFrustumLightCulling())
		{
			m_editorRenderer.UpdateLightsInFrustum(currentScene, m_camera.GetFrustum());
		}
		else
		{
			m_editorRenderer.UpdateLights(currentScene);
		}

		m_editorRenderer.RenderScene(m_cameraPosition, m_camera);
	}

	baseRenderer.ApplyStateMask(glState);

	m_frameBuffer.Unbind();
}
