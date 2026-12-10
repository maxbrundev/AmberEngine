#pragma once

#include "AmberRendering/Data/Color.h"

namespace AmberEditor::Data::EditorConstants
{
	constexpr const char* ENGINE_ASSETS_PATH = "Data\\Engine\\";
	constexpr const char* EDITOR_ASSETS_PATH = "Data\\Editor\\";
	constexpr const char* PROJECT_ASSETS_PATH = "Assets\\";
	constexpr const char* PROJECT_SCRIPTS_PATH = "Scripts\\";
	constexpr const char* EDITOR_FONT_PATH = "Data\\Editor\\Fonts\\Ruda-Bold.ttf";

	constexpr const char* EDITOR_PANEL_SCENE_VIEW_TITLE = "Scene View";
	constexpr const char* EDITOR_PANEL_HIERARCHY_TITLE = "Hierarchy";
	constexpr const char* EDITOR_PANEL_MENU_BAR_TITLE = "Menu Bar";
	constexpr const char* EDITOR_PANEL_INSPECTOR_TITLE = "Inspector";
	constexpr const char* EDITOR_PANEL_FRAME_INFO_TITLE = "Frame Info";

	constexpr float EDITOR_FONT_SIZE_SMALL = 12;
	constexpr float EDITOR_FONT_SIZE_MEDIUM = 14;
	constexpr float EDITOR_FONT_SIZE_BIG = 16;

	inline const AmberRendering::Data::Color BUTTON_VALIDATE_COLOR = { 0.14f, 0.47f, 0.24f };
	inline const AmberRendering::Data::Color BUTTON_ACTION_COLOR = { 0.79f, 0.42f, 0.0f };
	inline const AmberRendering::Data::Color BUTTON_DELETE_COLOR = { 0.6f, 0.16f, 0.16f };
}
