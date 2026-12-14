/* Host of the release build's debug panels: city 0x00534610, evolution
   0x00534DF0, building 0x00535080 and walker 0x00536120, drawn by the
   foreground 0x004D75D0 in the city window in that order. The shipped game
   only clears their flags (0x00540B65); under -debug the host toggles them
   with F2 (city), F3 (evolution), F4 (building) and F1 (walker), the keys the
   panel titles name. The flags are host cells, so saved games stay as the
   shipped game writes them. */
#include "platform/WindowsDebugPanels.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsStartupHost.h"
#include "scenario/SavedSceneNative.h"
#include "scenario/SavedSceneStorage.h"
#include "ui/DebugInfo.h"

#include <windows.h>

enum { MapTiles = 228 * 228, RouteSlots = 1000 };

static struct {
    int32_t city, evolution, building, walker; /* 0x00EA181C, 0x0078D7DC, 0x0078D7D8, 0x0078D7D4 */
    int32_t watched;                           /* 0x00F535CC */
} panels;

/* Cells the host does not keep read as zero: alignas for the WORD and
   DWORD grids indexed by a tile. */
static __declspec(align(16)) uint8_t absent[MapTiles * 2];

/* Native 0x005F80FC, read from the pinned EXE. */
static const int32_t directionDeltas[8] = {-228, -227, 1, 229, 228, 227, -1, -229};

static void *Cell(const SavedSceneStorage *saved, uint32_t address, uint32_t bytes)
{
    void *const p = SavedSceneNativeAddress(saved, address, bytes);
    return p != NULL ? p : absent;
}

int32_t WindowsDebugPanelsKey(uintptr_t key)
{
    int32_t *flag = NULL;
    switch (key) {
    case VK_F1: flag = &panels.walker; break;
    case VK_F2: flag = &panels.city; break;
    case VK_F3: flag = &panels.evolution; break;
    case VK_F4: flag = &panels.building; break;
    default: return 0;
    }
    *flag = *flag != 1;
    return 1;
}

void WindowsDebugPanelsDraw(WindowsStartupHost *host,
    const SavedSceneStorage *saved, const CityViewContext *view,
    int32_t *selectedGrid)
{
    if (host == NULL || saved == NULL || view == NULL || selectedGrid == NULL ||
            host->gameInput == NULL ||
            (panels.city | panels.evolution | panels.building | panels.walker) == 0) {
        return;
    }
    DebugInfoText text;
    BitmapTextCenteredNativeContext centered;
    PanelBlocksContext panel;
    if (WindowsCityUiBindDebugText(host, &text, &centered, &panel) == 0) return;
    MouseUpdateState *const mouse = &host->gameInput->mouse;
    CityPixelHit hit = { 0 };
    const int32_t *const cells = (const int32_t *)(const void *)absent;
    const DebugCityContext city = {
        .text = &text, .enabled = &panels.city, .currentPlayer = saved->view.currentPlayer,
        .highestBuilding = Cell(saved, 0x0078d790u, 4),
        .players = (DebugCityPlayer *)(void *)saved->view.players,
        .buildings = saved->view.buildings,
        .dockCount = Cell(saved, 0x00705c1cu, 4), .orientation = saved->view.cityOrientation,
        .mapStyle = Cell(saved, 0x00e94e0cu, 4),
        .wasInInt = cells, .wasInSet = cells, .alertCount = cells, .lastAlert = cells,
        .removedTiles = Cell(saved, 0x00f535bcu, 4),
        .test1 = cells, .test2 = cells, .test3 = cells, .test4 = cells,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY,
        .mouseMovement = (const int32_t *)(const void *)&mouse->pointerChanged,
        .sidebarX = cells, .buildingInProgress = cells };
    const DebugEvolutionContext evolution = {
        .text = &text, .enabled = &panels.evolution,
        .tick = Cell(saved, 0x0078d7ccu, 4), .day = Cell(saved, 0x0078d7c4u, 4),
        .month = Cell(saved, 0x0078d7c0u, 4), .year = Cell(saved, 0x0078d7bcu, 4),
        .buildingBound = Cell(saved, 0x0078d790u, 4),
        .buildingsEver = Cell(saved, 0x0078d78cu, 4),
        .connectionCount = Cell(saved, 0x0078d7e8u, 4),
        .totalConnections = Cell(saved, 0x0078d794u, 4), .error = Cell(saved, 0x0078d7e0u, 4),
        .routings = Cell(saved, 0x00eadfd4u, 4), .barbarians = Cell(saved, 0x00eadfd8u, 4) };
    const DebugBuildingContext building = {
        .text = &text, .enabled = &panels.building,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY,
        .gridOverlay = &host->settings.debugGridOverlay, .city = view, .hit = &hit,
        .selectedGrid = selectedGrid,
        .buildingIds = saved->view.buildingIds,
        .undoIds = Cell(saved, 0x00ba746cu, MapTiles * 2),
        .buildings = (const DebugBuilding *)(const void *)saved->view.buildings,
        .undoBuildings = Cell(saved, 0x00ba7888u, sizeof(DebugBuilding)),
        .models = host->houseModels,
        .undoReady = Cell(saved, 0x00bc968cu, 4), .undoAvailable = Cell(saved, 0x00bc9694u, 4),
        .undoCount = Cell(saved, 0x00bc95f0u, 4), .directionDeltas = directionDeltas,
        .waterRouting = Cell(saved, 0x00ed4140u, MapTiles),
        .redraw = WindowsCityUiRedrawCell(host) };
    const DebugWalkerContext walker = {
        .text = &text, .enabled = &panels.walker,
        .count = Cell(saved, 0x00d056f4u, 4), .ever = Cell(saved, 0x00bcd5f0u, 4),
        .selectedGrid = selectedGrid, .watched = &panels.watched,
        .walkerHeads = saved->view.walkerIds,
        .routeSlots = Cell(saved, 0x00d04e5au, RouteSlots * 2),
        .walkers = saved->view.walkers, .city = view, .hit = &hit,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY };
    DebugCityDraw(&city);
    DebugEvolutionDraw(&evolution);
    DebugBuildingDraw(&building);
    DebugWalkerDraw(&walker);
}
