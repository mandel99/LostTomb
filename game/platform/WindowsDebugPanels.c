/* Host of the release build's debug panels: city 0x00534610, evolution
   0x00534DF0, building 0x00535080 and walker 0x00536120, drawn by the
   foreground 0x004D75D0 in the city window in that order. The shipped game
   only clears their flags (0x00540B65); under -debug the host toggles them
   in the city window with Ctrl+1 (walker), Ctrl+2 (city), Ctrl+3 (evolution)
   and Ctrl+4 (building). The panel titles keep their native F1..F4 names, but
   F1..F4 stay the native bookmark keys of 0x004158D4. The flags are host
   cells, so saved games stay as the shipped game writes them. */
#include "platform/WindowsDebugPanels.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsStartupHost.h"
#include "map/SurfaceTiles.h"
#include "scenario/MissionScene.h"
#include "scenario/SceneRouting.h"
#include "scenario/SavedSceneStorage.h"
#include "ui/DebugInfo.h"

#include <windows.h>
#include "building/BuildingRecord.h"

enum { MapTiles = 228 * 228 };

static WindowsDebugPanelCells panels;
static int32_t watched; /* 0x00F535CC */

WindowsDebugPanelCells *WindowsDebugPanelsCells(void)
{
    return &panels;
}

/* Cells the host does not keep read as zero: alignas for the WORD and
   DWORD grids indexed by a tile. */
static __declspec(align(16)) uint8_t absent[MapTiles * 2];

/* Native 0x005F80FC, read from the pinned EXE. */
static const int32_t directionDeltas[8] = {-228, -227, 1, 229, 228, 227, -1, -229};

int32_t WindowsDebugPanelsKey(uintptr_t key)
{
    uint32_t *flag = NULL;
    switch (key) {
    case '1': flag = &panels.walker; break;
    case '2': flag = &panels.city; break;
    case '3': flag = &panels.evolution; break;
    case '4': flag = &panels.building; break;
    default: return 0;
    }
    *flag = *flag != 1;
    return 1;
}

void WindowsDebugPanelsDraw(WindowsStartupHost *host,
    MissionScene *scene, const SavedSceneStorage *saved, const CityViewContext *view,
    int32_t *selectedGrid, const int32_t *undoReady)
{
    if (host == NULL || scene == NULL || saved == NULL || view == NULL || selectedGrid == NULL ||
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
    const int16_t *routeSlots = saved->destinations[ChunkRouteWalkerIds];
    /* 0x004B3320 counts entries 1..999 of 0x00D04E58 itself. */
    if (routeSlots == NULL) routeSlots = (const int16_t *)(const void *)absent;
    const DebugCityContext city = {
        .text = &text, .enabled = (const int32_t *)(const void *)&panels.city, .currentPlayer = saved->view.currentPlayer,
        .highestBuilding = saved->destinations[ChunkHighestBuilding],
        .players = saved->view.players,
        .buildings = saved->view.buildings,
        .dockCount = cells, .orientation = saved->view.cityOrientation,
        .mapStyle = MissionSceneCurrentOverlay(scene),
        .wasInInt = cells, .wasInSet = cells, .alertCount = cells, .lastAlert = cells,
        .removedTiles = cells,
        .test1 = cells, .test2 = cells, .test3 = cells, .test4 = cells,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY,
        .mouseMovement = (const int32_t *)(const void *)&mouse->pointerChanged,
        .sidebarX = cells, .buildingInProgress = cells };
    const DebugEvolutionContext evolution = {
        .text = &text, .enabled = (const int32_t *)(const void *)&panels.evolution,
        .tick = saved->destinations[ChunkTickCounter], .day = saved->destinations[ChunkDay],
        .month = saved->destinations[ChunkMonth], .year = saved->destinations[ChunkYear],
        .buildingBound = saved->destinations[ChunkHighestBuilding],
        .buildingsEver = saved->destinations[ChunkHighestBuildingEver],
        .connectionCount = cells,
        .totalConnections = cells, .error = cells,
        .routings = saved->destinations[ChunkRouteSearchCount],
        .barbarians = saved->destinations[ChunkWeightedRouteCount] };
    const MapBuildingUndo *const undo = MissionSceneUndo(scene);
    const SceneRouting *const routing = MissionSceneRouting(scene);
    if (undo == NULL || routing == NULL || undo->ids == NULL || routing->water == NULL) return;
    const DebugBuildingContext building = {
        .text = &text, .enabled = (const int32_t *)(const void *)&panels.building,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY,
        .gridOverlay = &host->settings.debugGridOverlay, .city = view, .hit = &hit,
        .selectedGrid = selectedGrid,
        .buildingIds = saved->view.buildingIds,
        .undoIds = undo->ids,
        .buildings = saved->view.buildings,
        .undoBuildings = undo->backup,
        .models = host->houseModels,
        .undoReady = undoReady != NULL ? undoReady : cells,
        .undoAvailable = (const int32_t *)(const void *)undo->available,
        .undoCount = (const int32_t *)(const void *)undo->count,
        .directionDeltas = directionDeltas,
        .waterRouting = (const int8_t *)(const void *)routing->water,
        .redraw = WindowsCityUiRedrawCell(host) };
    const DebugWalkerContext walker = {
        .text = &text, .enabled = (const int32_t *)(const void *)&panels.walker,
        .count = cells, .ever = cells,
        .selectedGrid = selectedGrid, .watched = &watched,
        .walkerHeads = saved->view.walkerIds,
        .routeSlots = routeSlots,
        .walkers = saved->view.walkers, .city = view, .hit = &hit,
        .mouseX = &mouse->logicalX, .mouseY = &mouse->logicalY };
    DebugCityDraw(&city);
    DebugEvolutionDraw(&evolution);
    DebugBuildingDraw(&building);
    DebugWalkerDraw(&walker);
}
