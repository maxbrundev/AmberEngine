#pragma once

#include "AmberEditor/Core/Context.h"
#include "AmberEditor/Core/EditorAction.h"
#include "AmberEditor/Core/EditorRenderer.h"
#include "AmberEditor/Core/PanelsManager.h"
#include "AmberUI/Canvas.h"

namespace AmberEditor::Core
{
	class Editor final
	{
	public:
		Editor(Context& p_context);
		~Editor();

		Editor(const Editor& p_other) = delete;
		Editor(Editor&& p_other) = delete;
		Editor& operator=(const Editor& p_other) = delete;
		Editor& operator=(Editor&& p_other) = delete;

		void PreUpdate();
		void Update(float p_deltaTime);
		void HandleGlobalShortcuts();
		void PrepareRendering(float p_deltaTime);
		void RenderEditorUI(float p_deltaTime);
		void UpdateEditorPanels(float p_deltaTime);
		void PostUpdate();
		void UpdateCurrentEditorMode(float p_deltaTime);
		void RenderViews(float p_deltaTime);
		void PostRenderUI() const;
		void InitializeUI();
		void UpdatePlayMode(float p_deltaTime);
		void UpdateEditMode(float p_deltaTime);
		EditorRenderer& GetRenderer();

	private:
		static constexpr float MAX_FIXED_UPDATE_TIME = 0.25f;

		Context& m_context;
		EditorRenderer m_editorRenderer;
		PanelsManager m_panelsManager;
		Core::EditorAction m_editorActions;
		AmberUI::Canvas m_canvas;

		uint64_t m_elapsedFrames = 0;
		float m_fixedDeltaTime = 1.0f / 60.0f;
		float m_fixedUpdateAccumulator = 0.0f;
	};
}
