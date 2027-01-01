#pragma once

#include "AmberCore/SceneSystem/SceneManager.h"
#include "AmberEditor/Core/CameraController.h"
#include "AmberEditor/Panels/AView.h"

namespace AmberEditor::Panels
{
	class SceneView : public AView
	{
	public:
		SceneView(const std::string& p_title, bool p_opened, AmberUI::Panels::PanelSettings p_panelSettings);

		void Update(float p_deltaTime) override;
		void RenderSceneForActorPicking(bool p_renderGizmo = true);
		void HandleActorPicking();
		void RenderScene(uint8_t p_defaultRenderState);

		AmberEditor::Core::CameraController& GetCameraController();

	protected:
		void RenderImplementation() override;

	private:
		struct PickingResult
		{
			AmberCore::ECS::Actor* Actor = nullptr;
			std::optional<AmberEditor::Core::GizmoBehavior::EDirection> GizmoDirection;
		};

		PickingResult GetPickingResult();

		void OnSceneDropped(const std::string& p_path);
		void OnModelDropped(const std::string& p_path);
		void OnMaterialDropped(const std::string& p_path);

		void HandleRectangleSelectInputs();
		void HandleRectangleSelect();
		void UpdateSelectedActorsTransform();

		void RebuildSelectedActorsData();

		bool FindNearestSnappingVertex(AmberCore::ECS::Actor& p_actor, glm::vec3& p_nearestFoundVertex, const float p_maxSnapDistance = std::numeric_limits<float>::max());

	private:
		AmberCore::SceneSystem::SceneManager& m_sceneManager;
		AmberEditor::Core::CameraController m_cameraController;
		AmberEditor::Core::GizmoBehavior m_gizmoOperations;
		AmberEditor::Core::EGizmoOperation m_currentOperation = AmberEditor::Core::EGizmoOperation::TRANSLATE;
		AmberRendering::Buffers::FrameBuffer m_actorPickingFramebuffer;
		std::optional<std::reference_wrapper<AmberCore::ECS::Actor>> m_highlightedActor;
		std::optional<AmberEditor::Core::GizmoBehavior::EDirection> m_highlightedGizmoDirection;

		glm::vec2 m_selectionStartPosition;
		glm::vec2 m_selectionEndPosition;

		bool m_isSelecting = false;
		bool m_isVertexSnapping = false;
		bool m_isVertexSnappingFound = false;

		float m_vertexSnapThreshold = 2.0f;
		float m_vertexSnapMaxDistance = 50.0f;

		glm::vec3 m_vertexSnappingWorldPosition;

		AmberMaths::Transform m_selectionTransform;

		struct SelectedActorData
		{
			AmberCore::ECS::Actor* Actor;
			glm::vec3 OffsetPosition;
			glm::vec3 OffsetScale;
			glm::quat OffsetRotation;
		};

		std::vector<SelectedActorData> m_selectedActorsData;
	};
}
