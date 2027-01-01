#include "Amberpch.h"

#include "AmberEditor/Panels/HelpWindow.h"

#include "AmberUI/Widgets/Column.h"
#include "AmberUI/Widgets/GroupCollapsible.h"
#include "AmberUI/Widgets/Text.h"

AmberEditor::Panels::HelpWindow::HelpWindow
(
	const std::string& p_title,
	bool p_opened,
	AmberUI::Panels::PanelSettings p_panelSettings
) :
APanelWindow(p_title, p_opened, p_panelSettings)
{
	auto& cameraControls = CreateWidget<AmberUI::Widgets::GroupCollapsible>("Camera");

	auto& cameraColumns = cameraControls.CreateWidget<AmberUI::Widgets::Columns<2>>();
	cameraColumns.Widths[0] = 110;

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Slide:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_MIDDLE]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Rotate:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Zoom:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MOUSE_WHEEL]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Forward:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [W]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Backward:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [S]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Left:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [A]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Right:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [D]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Up:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [E]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Down:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [Q]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Move faster:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_RIGHT] + [SHIFT]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Focus:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[F]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Orbit:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[ALT] + [MB_RIGHT]");

	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("Axis views:");
	cameraColumns.CreateWidget<AmberUI::Widgets::Text>("[ARROWS] / [PAGE_UP] / [PAGE_DOWN]");

	auto& gizmoControls = CreateWidget<AmberUI::Widgets::GroupCollapsible>("Gizmo");

	auto& gizmoColumns = gizmoControls.CreateWidget<AmberUI::Widgets::Columns<2>>();
	gizmoColumns.Widths[0] = 110;

	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("Translate:");
	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("[W]");

	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("Rotate:");
	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("[E]");

	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("Scale:");
	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("[R]");

	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("Snap:");
	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL]");

	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("Vertex snap:");
	gizmoColumns.CreateWidget<AmberUI::Widgets::Text>("[V] + [MB_LEFT]");

	auto& selectionControls = CreateWidget<AmberUI::Widgets::GroupCollapsible>("Selection");

	auto& selectionColumns = selectionControls.CreateWidget<AmberUI::Widgets::Columns<2>>();
	selectionColumns.Widths[0] = 110;

	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("Select:");
	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("[MB_LEFT]");

	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("Add / Remove:");
	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + [MB_LEFT]");

	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("Rectangle:");
	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + drag");

	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("Duplicate:");
	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + [D]");

	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("Delete:");
	selectionColumns.CreateWidget<AmberUI::Widgets::Text>("[DELETE]");

	auto& sceneControls = CreateWidget<AmberUI::Widgets::GroupCollapsible>("Scene");

	auto& sceneColumns = sceneControls.CreateWidget<AmberUI::Widgets::Columns<2>>();
	sceneColumns.Widths[0] = 110;

	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("New:");
	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + [N]");

	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("Save:");
	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + [S]");

	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("Save as:");
	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("[CTRL] + [SHIFT] + [S]");

	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("Play:");
	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("[F5]");

	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("Stop:");
	sceneColumns.CreateWidget<AmberUI::Widgets::Text>("[ESCAPE]");

	auto& dragAndDropControls = CreateWidget<AmberUI::Widgets::GroupCollapsible>("Drag and drop in Scene View");

	auto& dragAndDropColumns = dragAndDropControls.CreateWidget<AmberUI::Widgets::Columns<2>>();
	dragAndDropColumns.Widths[0] = 110;

	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Scene:");
	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Load it");

	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Model:");
	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Create an actor");

	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Material:");
	dragAndDropColumns.CreateWidget<AmberUI::Widgets::Text>("Apply it to the actor under the mouse");
}
