#pragma once

#include "AmberTools/Eventing/Event.h"
#include "AmberUI/Panels/APanel.h"
#include "AmberUI/Panels/PanelSettings.h"
#include "AmberUI/Settings/EAlignment.h"

namespace AmberUI::Panels
{
	class APanelWindow : public APanel
	{
	public:
		APanelWindow(const std::string& p_title = "", bool p_opened = true, const PanelSettings p_panelSettings = PanelSettings{});
		virtual ~APanelWindow() override = default;

		void Update();
		void UpdateSize();
		void CopyImGuiSize();
		void UpdatePosition();
		void CopyImGuiPosition();
		void Open();
		void Close();
		void SetOpened(bool p_value);
		void Focus();
		bool IsHovered() const;
		bool IsFocused() const;

		bool IsOpened() const;
		glm::vec2 CalculatePositionAlignmentOffset(bool p_default = false);
		std::pair<uint16_t, uint16_t> GetSafeSize() const;
		void SetPosition(const glm::vec2& p_position);
		void SetSize(const glm::vec2& p_size);
		const glm::vec2 GetSize() const;

	protected:
		void DrawImplementation() override;

	public:
		std::string Title;

		glm::vec2 MinSize = { 0.f, 0.f };
		glm::vec2 MaxSize = { 0.f, 0.f };

		PanelSettings Settings;

		AmberTools::Eventing::Event<> OpenEvent;
		AmberTools::Eventing::Event<> CloseEvent;

	protected:
		glm::vec2 m_defaultPosition = glm::vec2(-1.0f, -1.0f);
		glm::vec2 m_defaultSize;

		bool m_ignoreConfigFile = false;

		glm::vec2 m_position = glm::vec2(0.0f, 0.0f);
		glm::vec2 m_size = glm::vec2(0.0f, 0.0f);

		bool m_positionChanged = false;
		bool m_sizeChanged = false;
		EHorizontalAlignment m_defaultHorizontalAlignment = EHorizontalAlignment::LEFT;
		EVerticalAlignment m_defaultVerticalAlignment = EVerticalAlignment::TOP;
		EHorizontalAlignment m_horizontalAlignment = EHorizontalAlignment::LEFT;
		EVerticalAlignment m_verticalAlignment = EVerticalAlignment::TOP;
		bool m_alignmentChanged = false;
		bool m_firstFrame = true;

		glm::vec2 m_viewportSize = glm::vec2(0.0f, 0.0f);

		bool m_resizable = true;
		bool m_closable = false;
		bool m_movable = true;
		bool m_scrollable = true;
		bool m_dockable = false;
		bool m_hideBackground = false;
		bool m_forceHorizontalScrollbar = false;
		bool m_forceVerticalScrollbar = false;
		bool m_allowHorizontalScrollbar = false;
		bool m_bringToFrontOnFocus = true;
		bool m_collapsible = false;
		bool m_allowInputs = true;
		bool m_titleBar = true;
		bool m_autoSize = true;

	private:
		bool m_opened;
		bool m_hovered = false;
		bool m_focused = false;
		bool m_mustScrollToBottom = false;
		bool m_mustScrollToTop = false;
		bool m_scrolledToBottom = false;
		bool m_scrolledToTop = false;
	};
}
