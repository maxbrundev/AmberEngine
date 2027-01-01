#include "Amberpch.h"

#include "AmberEditor/Panels/SceneView.h"

#include "AmberCore/ECS/Components/CMaterialRenderer.h"
#include "AmberCore/SceneSystem/Scene.h"
#include "AmberCore/SceneSystem/SceneManager.h"
#include "AmberEditor/Core/Editor.h"
#include "AmberEditor/Core/EditorAction.h"
#include "AmberEditor/Panels/GameView.h"
#include "AmberEditor/Panels/Inspector.h"
#include "AmberEditor/Settings/EditorSettings.h"
#include "AmberTools/Analytics/Profiling/Profiler.h"
#include "AmberTools/Analytics/Profiling/ProfilerSpy.h"
#include "AmberTools/Global/ServiceLocator.h"
#include "AmberTools/Utils/PathParser.h"

AmberEditor::Panels::SceneView::SceneView(const std::string& p_title, bool p_opened, AmberUI::Panels::PanelSettings p_panelSettings) :
AView(p_title, p_opened, p_panelSettings),
m_sceneManager(AmberTools::Global::ServiceLocator::Get<AmberCore::SceneSystem::SceneManager>()),
m_cameraController(m_camera, m_cameraPosition, m_cameraRotation)
{
	m_camera.SetClearColor({ 0.098f, 0.098f, 0.098f });
	m_camera.SetFar(5000.0f);

	m_image->AddDragDropTarget("File").DataReceivedEvent += [this](std::pair<std::string, AmberUI::Widgets::Group*> p_data)
	{
		std::string path = p_data.first;

		switch (AmberTools::Utils::PathParser::GetFileType(path))
		{
		case AmberTools::Utils::PathParser::EFileType::SCENE:
			OnSceneDropped(path);
			break;
		case AmberTools::Utils::PathParser::EFileType::MODEL:
			OnModelDropped(path);
			break;
		case AmberTools::Utils::PathParser::EFileType::MATERIAL:
			OnMaterialDropped(path);
			break;
		}
	};

	EDITOR_EVENT(ActorSelectionEvent) += [&]()
	{
		RebuildSelectedActorsData();
	};

	m_image->DrawnEvent += [this]
	{
		if (m_isSelecting)
		{
			const glm::vec2 imagePosition = m_position + glm::vec2(0.0f, ImGui::GetFrameHeight());
			const glm::vec2 start = imagePosition + m_selectionStartPosition;
			const glm::vec2 end = imagePosition + m_selectionEndPosition;

			ImGui::GetWindowDrawList()->AddRect(ImVec2(std::min(start.x, end.x), std::min(start.y, end.y)), ImVec2(std::max(start.x, end.x), std::max(start.y, end.y)), ImGui::GetColorU32(ImVec4(0.0f, 0.47f, 0.84f, 1.0f)));
		}
	};
}

void AmberEditor::Panels::SceneView::Update(float p_deltaTime)
{
	AView::Update(p_deltaTime);

	if (IsHovered() && !ImGui::IsAnyItemActive())
	{
		m_cameraController.HandleFocusInputs();
	}

	m_cameraController.Update(p_deltaTime, IsHovered());

	// TODO: Allow changing the gizmo operation while picking, by restarting from the current transform and mouse position to avoid a jump.
	if (IsFocused() && !m_cameraController.IsRightMousePressed() && !m_gizmoOperations.IsPicking())
	{
		if (EDITOR_CONTEXT(InputManager)->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_W))
		{
			m_currentOperation = AmberEditor::Core::EGizmoOperation::TRANSLATE;
		}

		if (EDITOR_CONTEXT(InputManager)->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_E))
		{
			m_currentOperation = AmberEditor::Core::EGizmoOperation::ROTATE;
		}

		if (EDITOR_CONTEXT(InputManager)->IsKeyPressed(AmberWindowing::Inputs::EKey::KEY_R))
		{
			m_currentOperation = AmberEditor::Core::EGizmoOperation::SCALE;
		}
	}

	HandleRectangleSelectInputs();
	UpdateSelectedActorsTransform();

	m_isVertexSnapping = EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_V) == AmberWindowing::Inputs::EKeyState::KEY_DOWN && EDITOR_EXEC(IsAnyActorSelected()) && IsFocused() && !m_cameraController.IsRightMousePressed();

	if (m_isVertexSnapping)
	{
		const std::vector<AmberCore::ECS::Actor*>& selectedActors = EDITOR_EXEC(GetSelectedActors());

		if (selectedActors.size() == 1)
		{
			AmberCore::ECS::Actor* selectedActor = selectedActors[0];

			if (EDITOR_CONTEXT(InputManager)->GetMouseButton(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) != AmberWindowing::Inputs::EMouseButtonState::MOUSE_DOWN)
			{
				m_isVertexSnappingFound = FindNearestSnappingVertex(*selectedActor, m_vertexSnappingWorldPosition);
			}

			if (m_isVertexSnappingFound && EDITOR_CONTEXT(InputManager)->GetMouseButton(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) == AmberWindowing::Inputs::EMouseButtonState::MOUSE_DOWN)
			{
				if (m_highlightedActor.has_value())
				{
					glm::vec3 vertexSnappingTargetWorldPosition;

					const bool isVertexSnappingTargetFound = FindNearestSnappingVertex(m_highlightedActor->get(), vertexSnappingTargetWorldPosition, m_vertexSnapMaxDistance);

					if (isVertexSnappingTargetFound)
					{
						const glm::vec3 targetPosition = selectedActor->Transform.GetWorldPosition() + (vertexSnappingTargetWorldPosition - m_vertexSnappingWorldPosition);

						selectedActor->Transform.SetWorldPosition(targetPosition);
						m_vertexSnappingWorldPosition = vertexSnappingTargetWorldPosition;
					}
				}
			}
		}
	}
	else
	{
		m_isVertexSnappingFound = false;
	}
}

void AmberEditor::Panels::SceneView::RenderSceneForActorPicking(bool p_renderGizmo)
{
	AmberCore::Rendering::ECSRenderer& baseRenderer = *EDITOR_CONTEXT(Renderer).get();

	auto [winWidth, winHeight] = GetSafeSize();

	m_actorPickingFramebuffer.Resize(winWidth, winHeight);
	m_actorPickingFramebuffer.Bind();

	baseRenderer.SetClearColor(1.0f, 1.0f, 1.0f);
	baseRenderer.Clear();

	const std::vector<AmberCore::ECS::Actor*>& selectedActors = EDITOR_EXEC(GetSelectedActors());

	m_editorRenderer.RenderSceneForActorPicking(m_isVertexSnapping && m_isVertexSnappingFound ? selectedActors[0] : nullptr);

	if (p_renderGizmo && EDITOR_EXEC(IsAnyActorSelected()))
	{
		const size_t selectedActorsCount = selectedActors.size();

		baseRenderer.Clear(false, true, false);

		if (selectedActorsCount == 1)
		{
			if (!m_isVertexSnapping || !m_isVertexSnappingFound)
			{
				m_editorRenderer.RenderGizmo(selectedActors.front()->Transform.GetWorldPosition(), selectedActors.front()->Transform.GetWorldRotation(), m_currentOperation, true);
			}
		}
		else if (selectedActorsCount > 1)
		{
			m_editorRenderer.RenderGizmo(m_selectionTransform.GetWorldPosition(), m_selectionTransform.GetWorldRotation(), m_currentOperation, true);
		}
	}

	m_actorPickingFramebuffer.Unbind();
}

AmberEditor::Panels::SceneView::PickingResult AmberEditor::Panels::SceneView::GetPickingResult()
{
	const glm::vec2 mousePosition = GetMousePosition();

	m_actorPickingFramebuffer.Bind();

	uint8_t pixel[3];
	EDITOR_CONTEXT(Renderer)->GetDriver().ReadPixels(static_cast<int>(mousePosition.x), static_cast<int>(GetSafeSize().second - mousePosition.y), 1, 1, AmberRendering::Settings::EPixelDataFormat::RGB, AmberRendering::Settings::EPixelDataType::UNSIGNED_BYTE, pixel);

	m_actorPickingFramebuffer.Unbind();

	PickingResult result;

	// The gizmo arrows are drawn with the colors (255, 255, 252) to (255, 255, 254).
	if (EDITOR_EXEC(IsAnyActorSelected()) && pixel[0] == 255 && pixel[1] == 255 && pixel[2] >= 252 && pixel[2] <= 254)
	{
		result.GizmoDirection = static_cast<AmberEditor::Core::GizmoBehavior::EDirection>(pixel[2] - 252);
	}
	else
	{
		uint32_t actorID = (0 << 24) | (pixel[2] << 16) | (pixel[1] << 8) | (pixel[0] << 0);

		result.Actor = EDITOR_CONTEXT(SceneManager).GetCurrentScene()->FindActorByID(actorID);
	}

	return result;
}

void AmberEditor::Panels::SceneView::OnSceneDropped(const std::string& p_path)
{
	EDITOR_EXEC(LoadSceneFromDisk(p_path));
}

void AmberEditor::Panels::SceneView::OnModelDropped(const std::string& p_path)
{
	AmberCore::ECS::Actor& actor = EDITOR_EXEC(CreateActorWithModel(p_path, true));

	auto [winWidth, winHeight] = GetSafeSize();

	glm::vec3 mouseRay = glm::normalize(m_gizmoOperations.GetMouseRay(GetMousePosition(), m_camera.GetViewMatrix(), m_camera.GetProjectionMatrix(), { static_cast<float>(winWidth), static_cast<float>(winHeight) }));

	float distance = -m_cameraController.GetPosition().y / mouseRay.y;

	// TODO: Clean the raw values.
	if (distance < 0.0f || distance > 100.0f)
	{
		distance = 10.0f;
	}

	glm::vec3 destination = m_cameraController.GetPosition() + mouseRay * distance;

	actor.Transform.SetWorldPosition(destination);
}

void AmberEditor::Panels::SceneView::OnMaterialDropped(const std::string& p_path)
{
	AmberCore::Rendering::ECSRenderer& baseRenderer = *EDITOR_CONTEXT(Renderer).get();

	uint8_t glState = baseRenderer.FetchGLState();
	RenderSceneForActorPicking(false);
	baseRenderer.ApplyStateMask(glState);

	AmberCore::ECS::Actor* actorUnderMouse = GetPickingResult().Actor;

	if (actorUnderMouse == nullptr)
	{
		return;
	}

	AmberCore::ECS::Components::CMaterialRenderer* materialRenderer = actorUnderMouse->GetComponent<AmberCore::ECS::Components::CMaterialRenderer>();
	AmberCore::Resources::Material* material = EDITOR_CONTEXT(MaterialManager)[p_path];

	if (materialRenderer != nullptr && material != nullptr)
	{
		materialRenderer->FillWithMaterial(*material);

		EDITOR_PANEL(AmberEditor::Panels::Inspector, "Inspector").Refresh();
	}
}

bool IsResizing()
{
	ImGuiMouseCursor cursor = ImGui::GetMouseCursor();

	return cursor == ImGuiMouseCursor_ResizeEW
		|| cursor == ImGuiMouseCursor_ResizeNS
		|| cursor == ImGuiMouseCursor_ResizeNWSE
		|| cursor == ImGuiMouseCursor_ResizeNESW
		|| cursor == ImGuiMouseCursor_ResizeAll;
}

void AmberEditor::Panels::SceneView::HandleActorPicking()
{
	AmberWindowing::Inputs::InputManager& inputManager = *EDITOR_CONTEXT(InputManager);

	if (inputManager.IsMouseButtonReleased(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT))
	{
		m_gizmoOperations.StopPicking();
	}

	if (IsHovered() && !IsResizing())
	{
		RenderSceneForActorPicking();

		const PickingResult pickingResult = GetPickingResult();

		AmberCore::ECS::Actor* actorUnderMouse = pickingResult.Actor;

		std::optional<AmberEditor::Core::GizmoBehavior::EDirection> direction = m_gizmoOperations.IsPicking() ? m_gizmoOperations.GetDirection() : pickingResult.GizmoDirection;

		m_highlightedActor = {};
		m_highlightedGizmoDirection = {};

		if (!m_cameraController.IsRightMousePressed())
		{
			if (direction.has_value())
			{
				m_highlightedGizmoDirection = direction;
			}
			else if (actorUnderMouse != nullptr)
			{
				m_highlightedActor = std::ref(*actorUnderMouse);
			}
		}

		if (inputManager.IsMouseButtonPressed(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) && !m_cameraController.IsRightMousePressed())
		{
			if (direction.has_value())
			{
				if (EDITOR_EXEC(IsAnyActorSelected()) && !EDITOR_EXEC(AreMultipleActorsSelected()))
				{
					m_gizmoOperations.StartPicking(EDITOR_EXEC(GetSelectedActor()), m_cameraPosition, m_currentOperation, direction.value());
				}
				else
				{
					m_gizmoOperations.StartPicking(m_selectionTransform, m_cameraPosition, m_currentOperation, direction.value());
				}
			}
			else if (!m_isVertexSnapping)
			{
				if (actorUnderMouse)
				{
					if (EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN)
					{
						EDITOR_EXEC(ToggleActorSelection(*actorUnderMouse));
					}
					else
					{
						EDITOR_EXEC(SelectActor(*actorUnderMouse));
					}
				}
				else
				{
					if (EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) != AmberWindowing::Inputs::EKeyState::KEY_DOWN)
					{
						EDITOR_EXEC(UnselectActor());
					}
				}
			}
		}
	}
	else
	{
		m_highlightedActor = std::nullopt;
	}

	if (m_gizmoOperations.IsPicking())
	{
		auto [winWidth, winHeight] = GetSafeSize();

		m_gizmoOperations.SetCurrentMouse(GetMousePosition());
		m_gizmoOperations.ApplyOperation(m_camera.GetViewMatrix(), m_camera.GetProjectionMatrix(), m_cameraPosition, { static_cast<float>(winWidth), static_cast<float>(winHeight) });
	}
}

void AmberEditor::Panels::SceneView::RenderScene(uint8_t p_defaultRenderState)
{
	AmberCore::Rendering::ECSRenderer& baseRenderer = *EDITOR_CONTEXT(Renderer).get();

	AmberCore::SceneSystem::Scene& currentScene = *m_sceneManager.GetCurrentScene();
	auto& gameView = EDITOR_PANEL(AmberEditor::Panels::GameView, "Game View");

	if (const AmberRendering::Data::Frustum* gameViewFrustum = gameView.GetActiveFrustum(); gameViewFrustum && gameView.GetCamera().HasFrustumLightCulling() && Settings::EditorSettings::SHOW_LIGHT_FRUSTUM_CULLING_IN_SCENE_VIEW)
	{
		m_editorRenderer.UpdateLightsInFrustum(currentScene, *gameViewFrustum);
	}
	else
	{
		m_editorRenderer.UpdateLights(currentScene);
	}

	m_frameBuffer.Bind();

	baseRenderer.Clear(m_camera);

	m_editorRenderer.RenderGrid(m_cameraPosition, m_gridColor, m_div, m_bias, m_lineWidth, m_majorLineWidth);
	m_editorRenderer.RenderCameras();

	if (const AmberRendering::Data::Frustum* gameViewFrustum = gameView.GetActiveFrustum(); gameViewFrustum && gameView.GetCamera().HasFrustumGeometryCulling() && Settings::EditorSettings::SHOW_GEOMETRY_FRUSTUM_CULLING_IN_SCENE_VIEW)
	{
		m_camera.SetFrustumGeometryCulling(gameView.HasCamera() ? gameView.GetCamera().HasFrustumGeometryCulling() : false);
		m_editorRenderer.RenderScene(m_cameraPosition, m_camera, gameViewFrustum);
		m_camera.SetFrustumGeometryCulling(false);
	}
	else
	{
		m_editorRenderer.RenderScene(m_cameraPosition, m_camera);
	}

	m_editorRenderer.RenderLights();

	if (EDITOR_EXEC(IsAnyActorSelected()))
	{
		const std::vector<AmberCore::ECS::Actor*>& selectedActors = EDITOR_EXEC(GetSelectedActors());

		const size_t selectedActorsCount = selectedActors.size();

		m_editorRenderer.RenderActorOutlinePass(selectedActors, true, true);
		baseRenderer.ApplyStateMask(p_defaultRenderState);
		m_editorRenderer.RenderActorOutlinePass(selectedActors, false, true);

		baseRenderer.ApplyStateMask(p_defaultRenderState);
		baseRenderer.Clear(false, true, false);

		int highlightedAxis = -1;

		if (m_highlightedGizmoDirection.has_value())
		{
			highlightedAxis = static_cast<int>(m_highlightedGizmoDirection.value());
		}

		if (selectedActorsCount == 1)
		{
			if (m_isVertexSnapping && m_isVertexSnappingFound)
			{
				m_editorRenderer.RenderGizmo(m_vertexSnappingWorldPosition, glm::quat(), Core::EGizmoOperation::TRANSLATE, false, -1);
			}
			else
			{
				m_editorRenderer.RenderGizmo(selectedActors.front()->Transform.GetWorldPosition(), selectedActors.front()->Transform.GetWorldRotation(), m_currentOperation, false, highlightedAxis);
			}
		}
		else if (selectedActorsCount > 1)
		{
			m_editorRenderer.RenderGizmo(m_selectionTransform.GetWorldPosition(), m_selectionTransform.GetWorldRotation(), m_currentOperation, false, highlightedAxis);
		}
	}

	if (m_highlightedActor.has_value())
	{
		m_editorRenderer.RenderActorOutlinePass(m_highlightedActor.value().get(), true, false);
		baseRenderer.ApplyStateMask(p_defaultRenderState);
		m_editorRenderer.RenderActorOutlinePass(m_highlightedActor.value().get(), false, false);
	}

	m_frameBuffer.Unbind();
}

void AmberEditor::Panels::SceneView::RenderImplementation()
{
	PrepareCamera();

	AmberCore::Rendering::ECSRenderer& baseRenderer = *EDITOR_CONTEXT(Renderer).get();

	uint8_t glState = baseRenderer.FetchGLState();
	baseRenderer.ApplyStateMask(glState);
	HandleActorPicking();
	baseRenderer.ApplyStateMask(glState);
	RenderScene(glState);
	baseRenderer.ApplyStateMask(glState);
}

void AmberEditor::Panels::SceneView::HandleRectangleSelectInputs()
{
	PROFILER_SPY("HandleRectangleSelectInputs");

	if (m_gizmoOperations.IsPicking())
	{
		m_isSelecting = false;
		return;
	}

	if (EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN && EDITOR_CONTEXT(InputManager)->IsMouseButtonPressed(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) && !m_cameraController.IsRightMousePressed() && !m_highlightedGizmoDirection.has_value() && IsHovered())
	{
		m_selectionStartPosition = GetMousePosition();
		m_selectionEndPosition = m_selectionStartPosition;

		m_isSelecting = true;
	}

	if (EDITOR_CONTEXT(InputManager)->GetKey(AmberWindowing::Inputs::EKey::KEY_LEFT_CONTROL) == AmberWindowing::Inputs::EKeyState::KEY_DOWN && EDITOR_CONTEXT(InputManager)->GetMouseButton(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) == AmberWindowing::Inputs::EMouseButtonState::MOUSE_DOWN && m_isSelecting)
	{
		m_selectionEndPosition = GetMousePosition();

		if (m_selectionEndPosition != m_selectionStartPosition)
		{
			HandleRectangleSelect();
		}
	}

	if (EDITOR_CONTEXT(InputManager)->IsMouseButtonReleased(AmberWindowing::Inputs::EMouseButton::MOUSE_BUTTON_LEFT) && m_isSelecting)
	{
		m_isSelecting = false;
	}
}

void AmberEditor::Panels::SceneView::HandleRectangleSelect()
{
	PROFILER_SPY("HandleRectangleSelect");

	std::vector<AmberCore::ECS::Actor*>& actors = m_sceneManager.GetCurrentScene()->GetActors();

	float minX = std::min(m_selectionStartPosition.x, m_selectionEndPosition.x);
	float maxX = std::max(m_selectionStartPosition.x, m_selectionEndPosition.x);
	float minY = std::min(m_selectionStartPosition.y, m_selectionEndPosition.y);
	float maxY = std::max(m_selectionStartPosition.y, m_selectionEndPosition.y);

	glm::vec2 windowSize = glm::vec2(GetSafeSize().first, GetSafeSize().second);

	std::vector<AmberCore::ECS::Actor*> selectedActors;

	for (AmberCore::ECS::Actor* actor : actors)
	{
		glm::vec4 clipSpacePosition = m_camera.GetProjectionMatrix() * m_camera.GetViewMatrix() * glm::vec4(actor->Transform.GetWorldPosition(), 1.0f);

		if (clipSpacePosition.w <= 0.0f)
		{
			continue;
		}

		glm::vec3 ndcSpacePosition = glm::vec3(clipSpacePosition) / clipSpacePosition.w;

		glm::vec2 screenPosition;
		screenPosition.x = ((ndcSpacePosition.x + 1.0f) / 2.0f) * windowSize.x;
		screenPosition.y = ((1.0f - ndcSpacePosition.y) / 2.0f) * windowSize.y;

		if (screenPosition.x >= minX && screenPosition.x <= maxX && screenPosition.y >= minY && screenPosition.y <= maxY)
		{
			selectedActors.push_back(actor);
		}
	}

	if (!selectedActors.empty())
	{
		EDITOR_EXEC(SelectActors(selectedActors));
	}
	else
	{
		EDITOR_EXEC(UnselectActors());
	}
}

void AmberEditor::Panels::SceneView::UpdateSelectedActorsTransform()
{
	if (m_selectedActorsData.size() <= 1)
	{
		return;
	}

	if (!m_gizmoOperations.IsPicking())
	{
		RebuildSelectedActorsData();
		return;
	}

	const glm::vec3& selectionActorPosition = m_selectionTransform.GetWorldPosition();
	const glm::vec3& selectionActorScale = m_selectionTransform.GetWorldScale();
	const glm::quat& selectionActorRotation = m_selectionTransform.GetWorldRotation();

	for (SelectedActorData& data : m_selectedActorsData)
	{
		data.Actor->Transform.SetWorldPosition(selectionActorPosition + selectionActorRotation * (data.OffsetPosition * selectionActorScale));
		data.Actor->Transform.SetWorldScale(selectionActorScale * data.OffsetScale);
		data.Actor->Transform.SetWorldRotation(selectionActorRotation * data.OffsetRotation);
	}
}

void AmberEditor::Panels::SceneView::RebuildSelectedActorsData()
{
	const std::vector<AmberCore::ECS::Actor*>& selectedActors = EDITOR_EXEC(GetSelectedActors());

	m_selectedActorsData.clear();

	if (selectedActors.size() > 1)
	{
		const glm::vec3 selectedActorsCenterWorldPosition = EDITOR_EXEC(GetSelectedActorsCenterWorldPosition());

		m_selectionTransform.SetWorldPosition(selectedActorsCenterWorldPosition);
		m_selectionTransform.SetWorldScale({ 1.0f, 1.0f, 1.0f });
		m_selectionTransform.SetWorldRotation(glm::quat());

		for (AmberCore::ECS::Actor* actor : selectedActors)
		{
			SelectedActorData selectedActorData;

			selectedActorData.Actor = actor;
			selectedActorData.OffsetPosition = actor->Transform.GetWorldPosition() - selectedActorsCenterWorldPosition;
			selectedActorData.OffsetScale = actor->Transform.GetWorldScale();
			selectedActorData.OffsetRotation = actor->Transform.GetWorldRotation();
			m_selectedActorsData.push_back(selectedActorData);
		}
	}
}

bool AmberEditor::Panels::SceneView::FindNearestSnappingVertex(AmberCore::ECS::Actor& p_actor, glm::vec3& p_nearestFoundVertex, const float p_maxSnapDistance)
{
	bool isVertexSnappingFound = false;

	AmberCore::ECS::Components::CModelRenderer* modelRenderer = p_actor.GetComponent<AmberCore::ECS::Components::CModelRenderer>();

	if (modelRenderer != nullptr)
	{
		AmberRendering::Resources::Model* model = modelRenderer->GetModel();

		if (model != nullptr)
		{
			glm::vec2 windowSize = glm::vec2(GetSafeSize().first, GetSafeSize().second);

			glm::vec2 mousePosition = GetMousePosition();

			auto& meshes = model->GetMeshes();

			float nearestVertexDistance = std::numeric_limits<float>::max();
			float nearestCameraDistance = std::numeric_limits<float>::max();

			glm::vec4 nearestWorldPosition(0.0f);

			for (auto mesh : meshes)
			{
				auto& vertexPositions = mesh->GetVertexPositions();

				for (auto vertexPosition : vertexPositions)
				{
					glm::vec4 worldPosition = p_actor.Transform.GetWorldMatrix() * glm::vec4(vertexPosition, 1.0f);
					glm::vec4 clipSpacePosition = m_camera.GetProjectionMatrix() * m_camera.GetViewMatrix() * worldPosition;

					if (clipSpacePosition.w <= 0.0f)
					{
						continue;
					}

					glm::vec3 ndcSpacePosition = glm::vec3(clipSpacePosition) / clipSpacePosition.w;

					glm::vec2 screenPosition;
					screenPosition.x = ((ndcSpacePosition.x + 1.0f) / 2.0f) * windowSize.x;
					screenPosition.y = ((1.0f - ndcSpacePosition.y) / 2.0f) * windowSize.y;

					float distance = glm::distance(mousePosition, screenPosition);
					float distanceFromCamera = glm::distance(glm::vec3(worldPosition), m_cameraPosition);

					if (distance <= p_maxSnapDistance && (distance < nearestVertexDistance - m_vertexSnapThreshold || (abs(distance - nearestVertexDistance) <= m_vertexSnapThreshold && distanceFromCamera < nearestCameraDistance)))
					{
						nearestVertexDistance = distance;
						nearestCameraDistance = distanceFromCamera;
						nearestWorldPosition = worldPosition;

						isVertexSnappingFound = true;
					}
				}
			}

			if (isVertexSnappingFound)
			{
				p_nearestFoundVertex = nearestWorldPosition;
			}
		}
	}

	return isVertexSnappingFound;
}

AmberEditor::Core::CameraController& AmberEditor::Panels::SceneView::GetCameraController()
{
	return m_cameraController;
}
