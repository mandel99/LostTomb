#include "platform/WindowsCityKeys.h"

#define WIN32_LEAN_AND_MEAN
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "platform/WindowsAdvisors.h"
#include "platform/WindowsCityConstruction.h"
#include "platform/WindowsCityUi.h"
#include "platform/WindowsDisplayMode.h"
#include "platform/WindowsEditor.h"
#include "platform/WindowsGameInput.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsStartupDispatch.h"
#include "platform/WindowsStartupHost.h"
#include "military/LegionFocusCycle.h"
#include "military/NativeOrders.h"
#include "runtime/CityRotation.h"
#include "runtime/GameFrameLive.h"
#include "runtime/TextInputState.h"
#include "scenario/MissionScene.h"
#include "scenario/SavedGameInitialize.h"
#include "scenario/SavedSceneNative.h"
#include "building/TypeQueries.h"
#include "map/ConstructionFootprint.h"
#include "map/FertilityRefreshAll.h"
#include "map/Moisture.h"
#include "map/SurfaceTiles.h"
#include "runtime/TextLoading.h"
#include "simulation/FloodEditorRefresh.h"
#include "ui/BuildMenu.h"
#include "ui/PlayerSelection.h"
#include "commerce/StorageQueries.h"
#include "ui/BuildingInfoLive.h"
#include "ui/CityIngameDispatch.h"
#include "ui/UnitCommandUi.h"
#include "ui/WindowIds.h"
#include "ui/WindowProcedureKeys.h"
#include "ui/WindowStateActions.h"

enum { LegionRecordCount = 50 };

/* Host cells of the keyboard owner. The cells with a mission owner are
   replaced on each bind; the rest keep the native's state here (a key that
   only reaches them changes nothing the host draws). */
static struct {
    WindowsStartupHost *host;
    WindowsCityKeyCity city;
    WindowsStartupDispatch *lists;
    int32_t bound;
    WindowKeyOperations operations;
    WindowKeyContext context;
    uint8_t keyPressed, placementToggle, alternateOverlay, showAll;
    uint8_t rawButtonBits, quitRequested, campaignLoaded;
    /* The -debug keys G/H/J/K/A/numpad 2 belong to WindowsCheats.c. */
    uint8_t cheatsDisabled;
    int32_t controlHeld, shiftHeld;
    int32_t overlay, previousOverlay;
    int32_t selectedFormation, selectedFormationId;
    int32_t transportEnabled, shipEnabled, selectedTransport, selectedShip;
    int32_t panelWarshipId, panelTransportId;
    int32_t buildingInfoKind, selectedBuilding, selectionMode, advisor;
    int32_t debugGod, debugLevel, debugEffect, allowAllBuildings;
    int32_t debugGridOverlay;
    int32_t focusedLegion; /* 0x00578C6C */
    uint32_t messageReturnWindow; /* 0x00D3A6C4 */
    const char *currentText, *secondaryText;
    NativeLegionRecord legion;
    BuildingTypeRecord building;
    uint8_t unitsUnboundLogged;
} keys = { .cheatsDisabled = 1 };

/* Without bound tomb images a zero building count makes the tomb refresh
   0x00547A60 a no-op. */
static const int32_t noBuildings = 0;
static const CityOverlayRefreshContext noTombRefresh = {
    &noBuildings, NULL, {NULL, NULL, NULL, NULL}};

const CityOverlayRefreshContext *WindowsCityKeysTombOverlay(void)
{
    return keys.bound ? WindowsSimulationTombOverlay(keys.city.simulation) : NULL;
}

static const CityOverlayRefreshContext *TombRefresh(void)
{
    const CityOverlayRefreshContext *c = WindowsCityKeysTombOverlay();
    return c != NULL ? c : &noTombRefresh;
}

static CityHotkeyContext HotkeyContext(void)
{
    WindowsStartupHost *const h = keys.host;
    return (CityHotkeyContext){
        .currentWindow = keys.city.currentWindow,
        .redraw = &h->graphics.redrawRequested,
        .messageReturnWindow = &keys.messageReturnWindow,
        .overlay = MissionSceneCurrentOverlay(keys.city.scene),
        .previousOverlay = MissionScenePreviousOverlay(keys.city.scene),
        .overlayRefresh = TombRefresh(),
        .buttonParameter = (uint32_t *)(void *)&h->buttonParameter};
}

static void ClearWarnings(void *data) /* 0x004E2AB0 */
{
    WindowsCityUiClearWarnings(data);
}

static void ChangeGameSpeed(void *data, uint32_t down) /* 0x00416BA0 */
{
    WindowsStartupHost *const h = data;
    HotkeyChangeGameSpeed(down, *keys.city.currentWindow,
        (uint32_t *)(void *)&h->buttonParameter, h->editorFlag605a3c,
        &h->settings.gameSpeed, &h->graphics.redrawRequested);
}

static void ToggleOverlay(void *data, int32_t overlay) /* 0x004168E0 */
{
    (void)data;
    const CityHotkeyContext c = HotkeyContext();
    if (c.overlay == NULL || c.previousOverlay == NULL) return;
    CityHotkeyToggleOverlay(&c, overlay);
}

static void ShowAdvisor(void *data, uint32_t advisor) /* 0x00416990 */
{
    (void)data;
    CityHotkeyContext c = HotkeyContext();
    c.advisors = WindowsAdvisorsHotkeyContext(keys.city.advisors);
    if (c.advisors == NULL) {
        WindowsDiagnosticLog(
            "LostTomb: advisor key skipped (advisor initialize owners unbound)\n");
        return;
    }
    (void)CityHotkeyShowAdvisor(&c, advisor);
}

static void FocusNextLegion(void *data) /* 0x00416A20 */
{
    WindowsStartupHost *const h = data;
    const SavedSceneStorage *const saved =
        MissionSceneStorage(keys.city.scene);
    const SavedGameGeometry *const geometry =
        MissionSceneGeometry(keys.city.scene);
    const CityViewContext *const live = MissionSceneView(keys.city.scene);
    if (saved == NULL || geometry == NULL || live == NULL) return;
    CityViewContext view = *live;
    int32_t focusX = 0, focusY = 0;
    LegionFocusCycleContext c = {
        .currentWindow = keys.city.currentWindow,
        .focusedLegion = &keys.focusedLegion,
        .legions = SavedSceneNativeSymbol(saved, SceneNativeFormations,
            (uint32_t)(LegionRecordCount * sizeof(NativeLegionRecord))),
        .gridStart = &geometry->gridStart, .view = &view,
        .focusX = &focusX, .focusY = &focusY,
        .redrawRequested = &h->graphics.redrawRequested};
    if (c.legions == NULL) return;
    LegionFocusNext(&c);
}

/* The unit command owners the command windows and the legion/ship info
   panels call: the simulation's legion pools, the map click's selection
   cells and the building-info cells. Returns 0 (and logs once) when one of
   them has no owner, which leaves the key inert. */
typedef struct UnitCommands {
    NativeLegionOrderContext orders;
    FerryMapContext shore;
    TransportCursorGrid tileWalkers;
    UnitCommandUiContext units;
} UnitCommands;

static int32_t HostUnitCommands(UnitCommands *u)
{
    WindowsStartupHost *const h = keys.host;
    MissionScene *const scene = keys.city.scene;
    const SavedSceneStorage *const saved = MissionSceneStorage(scene);
    const SavedGameGeometry *const geometry = MissionSceneGeometry(scene);
    MapSurfaceContext *const surface = MissionSceneSurface(scene);
    const RoadAccessContext *const road = MissionSceneRoadAccess(scene);
    BuildingInfoLiveState *const info = WindowsCityUiInfoState(h);
    const ShipwrightOrderRecord *const shipOrders =
        WindowsSimulationShipwrightOrders(keys.city.simulation);
    const WindowsUnitSelectionCells selection =
        WindowsCityConstructionUnitSelection(keys.city.construction);
    *u = (UnitCommands){0};
    if (saved == NULL || geometry == NULL || surface == NULL || road == NULL ||
            info == NULL || shipOrders == NULL || selection.selectedLegion == NULL ||
            !WindowsSimulationBindLegionOrders(keys.city.simulation, &u->orders)) {
        if (keys.unitsUnboundLogged == 0) {
            keys.unitsUnboundLogged = 1;
            WindowsDiagnosticLog("LostTomb: unit command keys unbound\n");
        }
        return 0;
    }
    u->orders.commandLocked = keys.city.gamePaused;
    u->orders.buttonParameter = (const volatile uint32_t *)(const void *)&h->buttonParameter;
    u->orders.selectedFormationId =
        (const volatile uint32_t *)(const void *)&info->formationId;   /* 0x00EADCCC */
    u->orders.redrawUnits = keys.city.currentWindow;
    u->orders.redrawCity = &h->graphics.redrawRequested;
    /* 0x004806C0 reads the origin, terrain, ring tables and the tile,
       adjacent and result cells; its callers restore the result cells. */
    u->shore = (FerryMapContext){
        .origin = (const uint32_t *)(const void *)&geometry->gridStart,
        .orientation = (const uint32_t *)(const void *)saved->view.cityOrientation,
        .shorePatterns = constructionFootprintTables.waterSize2,
        .cornerOffsets = (const int32_t *)(const void *)
            constructionFootprintTables.offsetsSize2,
        .terrain = saved->view.terrain, .ringOffsets = road->ringOffsets,
        .ringXy = (const int32_t (*)[2])(const void *)road->ringXy,
        .currentTile = surface->currentTile, .adjacentFlags = surface->adjacent,
        .resultX = surface->areaX, .resultY = surface->areaY};
    u->units = (UnitCommandUiContext){.orders = &u->orders,
        .buildings = saved->view.buildings, .buildingGrid = saved->view.buildingIds,
        .shipwrightOrders = shipOrders,
        .shore = &u->shore,
        .panelWarshipId = (const volatile uint32_t *)(const void *)&info->warshipId,
        .selectedWarshipId = (volatile uint32_t *)(void *)selection.selectedWarship,
        .selectedTransportId = (volatile uint32_t *)(void *)selection.selectedTransport,
        .warshipActive = (volatile uint32_t *)(void *)selection.warshipActive,
        .transportActive = (volatile uint32_t *)(void *)selection.transportActive,
        .activeFormationId = (volatile uint32_t *)(void *)selection.selectedLegion,
        .buttonParameter = (volatile uint32_t *)(void *)&h->buttonParameter,
        .ordersOpen = (volatile uint32_t *)(void *)&info->ordersShown,
        .panelMode = (const volatile uint32_t *)(const void *)&info->mode};
    return 1;
}

int32_t WindowsCityKeysUnitCommands(WindowsStartupHost *host,
    NativeLegionOrderContext *orders, FerryMapContext *shore,
    UnitCommandUiContext *units)
{
    UnitCommands u;
    if (!keys.bound || host != keys.host || !HostUnitCommands(&u)) return 0;
    *orders = u.orders; *shore = u.shore; *units = u.units;
    units->orders = orders; units->shore = shore;
    return 1;
}

/* The percentage child 0x004CDE60 of the warship buttons divides by the
   maximum hit points; the native faults there (#DE) on a zero maximum. */
static void UnitStatus(PercentageScaleStatus status, const char *name)
{
    if (status == PercentageScaleValue) return;
    char line[128];
    (void)snprintf(line, sizeof(line),
        "LostTomb: %s divide fault (status %d); the native raises #DE here\n",
        name, (int)status);
    WindowsDiagnosticLog(line);
}

static void HostLegionOrderButton(void *data) /* 0x00406720 */
{
    UnitCommands u;
    (void)data;
    if (HostUnitCommands(&u)) UnitLegionOrderButton(&u.units);
}

static void LegionReturn(void *data) /* 0x00406FB0 */
{
    UnitCommands u;
    (void)data;
    if (HostUnitCommands(&u)) LegionReturnButtonNative(&u.orders);
}

/* The text keys 0x004CC250..0x004CC3E0 over the active field of the shared
   text input; with no active field they change nothing. */
#define TEXT_KEY(name, owner) static void name(void *data) { owner(&((WindowsStartupHost *)data)->textInput); }
TEXT_KEY(textHome, KeyboardHome)            /* 0x004CC3C0 */
TEXT_KEY(textEnd, KeyboardEnd)              /* 0x004CC3E0 */
TEXT_KEY(textRight, KeyboardRight)          /* 0x004CC390 */
TEXT_KEY(textLeft, KeyboardLeft)            /* 0x004CC370 */
TEXT_KEY(textInsert, KeyboardInsert)        /* 0x004CC360 */
TEXT_KEY(textDelete, KeyboardDeleteThunk)  /* 0x004CC350 */
TEXT_KEY(textBackspace, KeyboardBackspace)  /* 0x004CC330 */
TEXT_KEY(textReturn, KeyboardReturn)        /* 0x004CC320 */
#undef TEXT_KEY

static void TextCharacter(void *data, uint32_t key) /* 0x004CC250 */
{
    KeyboardCharacter(&((WindowsStartupHost *)data)->textInput, (uint8_t)key);
}

static void RefreshTombOverlay(void *data) /* 0x00547A60 */
{
    (void)data;
    CityRefreshTombOverlay(TombRefresh());
}

static void HostTradeAdvisorScroll(void *data) /* 0x0040C760 */
{
    WindowsCityUiTradeAdvisorScroll(data);
}

/* The list arms read their direction from the button parameter 0x00D3B198,
   which the key owner has just set (0 up or prior, 1 down or next). */
static void FileListScroll(void *data) /* 0x00402980 */
{
    const WindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        WindowsStartupDispatchScrollFileList(keys.lists,
            host->buttonParameter);
}

static void MapListScroll(void *data) /* 0x0041F460 */
{
    const WindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        WindowsStartupDispatchScrollMapList(keys.lists,
            host->buttonParameter);
}

static void HostPlayerListScroll(void *data) /* 0x00516890 */
{
    const WindowsStartupHost *const host = data;
    if (keys.lists != NULL)
        WindowsStartupDispatchScrollPlayerList(keys.lists,
            host->buttonParameter);
}

void WindowsCityKeysBindLists(WindowsStartupDispatch *dispatch)
{
    keys.lists = dispatch;
}

static void HostStorageOrdersScroll(void *data) /* 0x0040C6B0 */
{
    WindowsCityUiRunInfoAction(data, 0x0040C6B0u);
}

static void ToggleOrdersView(void *data) /* 0x0040C630 */
{
    WindowsStartupHost *const h = data;
    const BuildingInfoLiveState *const info = WindowsCityUiInfoState(h);
    const SavedSceneStorage *const saved = MissionSceneStorage(keys.city.scene);
    if (info == NULL || saved == NULL || saved->view.buildings == NULL) return;
    BuildingToggleOrdersView(saved->view.buildings, info->buildingId,
        &h->graphics.redrawRequested);
}

static int32_t HostStorageOrdersVisibleRows(void *data) /* 0x00502780 */
{
    WindowsStartupHost *const h = data;
    return StorageOrdersVisibleRows(h->settings.displayMode);
}

static void TransportButton(void *data) /* 0x00406B40 */
{
    WindowsCityUiRunInfoAction(data, 0x00406B40u);
}

static void TransportReturn(void *data) /* 0x00406E80 */
{
    WindowsCityUiRunInfoAction(data, 0x00406E80u);
}

static void HostLegionOrderToggle(void *data) /* 0x00407110 */
{
    WindowsCityUiRunInfoAction(data, 0x00407110u);
}

static void WarshipButton(void *data) /* 0x00406C90 */
{
    UnitCommands u;
    (void)data;
    if (HostUnitCommands(&u))
        UnitStatus(UnitWarshipButton(&u.units), "warship button 0x00406C90");
}

static void WarshipReturn(void *data) /* 0x00406DE0 */
{
    UnitCommands u;
    (void)data;
    if (HostUnitCommands(&u))
        UnitStatus(UnitWarshipReturnButton(&u.units),
            "warship return 0x00406DE0");
}

int32_t WindowsCityKeysFrameCursor(GameFrameLiveState *frame,
    const int32_t *mapX, const int32_t *mapY)
{
    static TransportCursorGrid grid;
    static uint32_t column, row, origin;
    UnitCommands u;
    if (!keys.bound || frame == NULL || mapX == NULL || mapY == NULL ||
            !HostUnitCommands(&u)) return 0;
    const SavedSceneStorage *const saved = MissionSceneStorage(keys.city.scene);
    const SavedGameGeometry *const geometry = MissionSceneGeometry(keys.city.scene);
    MapSurfaceContext *const surface = MissionSceneSurface(keys.city.scene);
    const WindowsUnitSelectionCells selection =
        WindowsCityConstructionUnitSelection(keys.city.construction);
    if (selection.selectedTransport == NULL || selection.selectedWarship == NULL ||
            selection.transportActive == NULL || selection.warshipActive == NULL)
        return 0;
    column = (uint32_t)*mapX; row = (uint32_t)*mapY; origin = (uint32_t)geometry->gridStart;
    grid = (TransportCursorGrid){.firstWalkerIdByTile = saved->view.walkerIds,
        .walkersById = (const TransportCursorWalkerRecord *)(const void *)saved->view.walkers,
        .flagsByTile = saved->view.terrain, .currentColumn = column,
        .currentRow = row, .tileOrigin = origin};
    /* The frame indexes 0x00BCB9C0 + index * 0x90: its strength class and
       movement mode fields are those of the legion record 0x00BCB9C8. */
    frame->formations = (const FrameFormationLive *)(const void *)
        ((const uint8_t *)&u.orders.formations[0].strengthClass -
         offsetof(FrameFormationLive, native0c));
    frame->selectedFormation = selection.selectedLegion;
    frame->selectedTile = surface->currentTile;
    frame->selectedTransport = selection.selectedTransport;
    frame->selectedShip = selection.selectedWarship;
    frame->transportEnabled = (const uint32_t *)(const void *)selection.transportActive;
    frame->shipEnabled = (const uint32_t *)(const void *)selection.warshipActive;
    frame->walkers = grid.walkersById;
    frame->transportGrid = &grid;
    frame->transportColumn = &column; frame->transportRow = &row;
    frame->transportOrigin = &origin;
    return 1;
}

/* 0x004D8310 cases 0x1E/0x49/0x1F/0x20: a left press on the map runs the
   open command window's target owner over the hovered tile 0x00BCA2C4, the
   map cells 0x00BCA2C8/0x00BCA2CC and the cursor handles of the window
   (0x00E390DC current, 0x00E390C8 embark, 0x00E390C4 land). */
void WindowsCityKeysUnitTarget(WindowsStartupHost *host, uint8_t window,
    const int32_t *mapX, const int32_t *mapY)
{
    UnitCommands u;
    if (!keys.bound || host != keys.host || mapX == NULL || mapY == NULL ||
            !HostUnitCommands(&u)) return;
    const SavedSceneStorage *const saved = MissionSceneStorage(keys.city.scene);
    const SavedGameGeometry *const geometry = MissionSceneGeometry(keys.city.scene);
    MapSurfaceContext *const surface = MissionSceneSurface(keys.city.scene);
    ApplicationWindowState *const cursors = &host->windowStartup.window;
    u.tileWalkers = (TransportCursorGrid){.firstWalkerIdByTile = saved->view.walkerIds,
        .walkersById = (const TransportCursorWalkerRecord *)(const void *)saved->view.walkers,
        .flagsByTile = saved->view.terrain, .currentColumn = (uint32_t)*mapX,
        .currentRow = (uint32_t)*mapY, .tileOrigin = (uint32_t)geometry->gridStart};
    u.units.tileWalkers = &u.tileWalkers;
    u.units.cursorX = (const volatile int32_t *)mapX;
    u.units.cursorY = (const volatile int32_t *)mapY;
    u.units.gridStart = (const volatile int32_t *)(const void *)&geometry->gridStart;
    u.units.cursorEnabled = (const volatile uint32_t *)surface->currentTile;
    u.units.cursorImage = (const volatile uint32_t *)(const void *)&cursors->currentCursor;
    u.units.embarkImage = (const volatile uint32_t *)(const void *)&cursors->cursors[13];
    u.units.landImage = (const volatile uint32_t *)(const void *)&cursors->cursors[12];
    if (window == WindowLegionCommand) UnitLegionTargetInput(&u.units); /* 0x0040C440 */
    else if (window == WindowFortLegionCommand) UnitLegionFortInput(&u.units); /* 0x0040C570 */
    else if (window == WindowTransportCommand) /* 0x0040BA40 */
        UnitStatus(UnitTransportTargetInput(&u.units), "transport target 0x0040BA40");
    else if (window == WindowWarshipCommand) UnitWarshipTargetInput(&u.units); /* 0x0040B830 */
}

static int32_t *CityBookmarks(void)
{
    const SavedSceneStorage *const saved = MissionSceneStorage(keys.city.scene);
    return saved != NULL ? SavedSceneNativeSymbol(saved,
        SceneNativeCityBookmarks, 10u * sizeof(int32_t)) : NULL;
}

/* Ctrl+F1..F4: store the projected tile at the middle of the view. */
static void SetBookmark(void *data, int32_t bookmark) /* 0x00416B10 */
{
    (void)data;
    int32_t *const bookmarks = CityBookmarks();
    const CityViewContext *const view = MissionSceneView(keys.city.scene);
    if (bookmarks == NULL || view == NULL || view->state == NULL ||
            view->state->viewport == NULL || view->projection == NULL) return;
    MapSampleState sample = {.currentWindow = *keys.city.currentWindow,
        .viewX = view->state->viewport->heightTiles, /* 0x0070E460 */
        .viewY = view->state->viewport->widthTiles,  /* 0x0070E464 */
        .mapBaseX = *view->state->cameraX,          /* 0x00BCA2BC */
        .mapBaseY = *view->state->cameraY,          /* 0x00BCA2C0 */
        .mapValues = view->projection->cells};        /* 0x0070E494 */
    memcpy(sample.sampledValues, bookmarks, sizeof sample.sampledValues);
    WindowSampleMapValue(&sample, bookmark);
    *keys.city.currentWindow = sample.currentWindow;
    memcpy(bookmarks, sample.sampledValues, sizeof sample.sampledValues);
}

/* F1..F4: centre the view on a stored bookmark. */
static void GoToBookmark(void *data, int32_t bookmark) /* 0x00416AC0 */
{
    (void)data;
    const CityViewContext *const live = MissionSceneView(keys.city.scene);
    CityHotkeyContext c = HotkeyContext();
    CityViewContext view;
    int32_t focusX = 0, focusY = 0; /* 0x00D3B4E4, 0x00D3B4E0 */
    c.bookmarks = CityBookmarks();
    c.view = &view;
    c.focusX = &focusX;
    c.focusY = &focusY;
    if (c.bookmarks == NULL || live == NULL) return;
    view = *live;
    CityHotkeyGoToBookmark(&c, bookmark);
}

static void RotateCity(void *data) /* 0x00409EB0 */
{
    (void)data;
    CityRotationContext *const rotation =
        WindowsSimulationCityRotation(keys.city.simulation);
    if (rotation != NULL) CityRotateCommand(rotation);
}

/* The keypad keys of window 0x0E over the city UI's numeric dialog. */
static void NumericDigit(void *data) /* 0x004035A0 */
{ WindowsCityUiEditorKeypadKey(data, WindowsKeypadDigit); }
static void NumericCancel(void *data) /* 0x00403770 */
{ WindowsCityUiEditorKeypadKey(data, WindowsKeypadCancel); }
static void NumericConfirm(void *data) /* 0x004035F0 */
{ WindowsCityUiEditorKeypadKey(data, WindowsKeypadConfirm); }
static void NudgeEmpireObject(void *data, int32_t direction, int32_t step) /* 0x00407C10 */
{
    (void)data;
    WindowsAdvisorsEmpireNudge(keys.city.advisors, direction, step);
}
static void SelectText(void *data, int32_t group, int32_t entry) /* 0x004CC110 */
{ TextSelect(&((WindowsStartupHost *)data)->textSelection, group, entry); }
static void SelectSecondaryText(void *data, int32_t group, int32_t entry) /* 0x004CC160 */
{
    TextSelectSecondary(&((WindowsStartupHost *)data)->textSelection,
        group, entry);
}
/* The -debug arms (G/H/J/K, A, numpad 2) behind the lock 0x00578C68, which
   stays set here: WindowsCheats.c runs them before this procedure. These
   are the same owners. */
static void GodDebugEffect(void *data, int32_t god, int32_t level, int32_t effect) /* 0x004C47A0 */
{
    (void)data;
    (void)level;
    if (keys.city.simulation != NULL)
        (void)WindowsSimulationGodEffect(keys.city.simulation, god, effect);
}
static void UpdateBuildMenu(void *data) /* 0x00404350 */
{
    (void)data;
    BuildMenuContext *const menu = MissionSceneBuildMenuLive(keys.city.scene);
    if (menu != NULL) BuildMenuUpdate(menu);
}
static void UpdateBuildButtons(void *data) /* 0x004051A0 */
{
    (void)data;
    BuildMenuContext *const menu = MissionSceneBuildMenuLive(keys.city.scene);
    if (menu != NULL) SidebarUpdateBuildButtons(menu);
}
static void UnlockCampaign(void *data) /* 0x0041BAE0 */
{ WindowsStartupHostUnlockCampaign(data); }
static const char *HostPlayerRecordPath(void *data) /* 0x00516A20 */
{
    static char path[MAX_PATH];
    return PlayerRecordPath(path,
        ((WindowsStartupHost *)data)->settings.playerName);
}
static void SaveCampaignProfile(void *data, const char *path) /* 0x0041B8A0 */
{
    /* The host's profile write recomputes the same path 0x00516A20. */
    (void)path;
    WindowsStartupHostSaveProfile(data);
}
/* Alt+Z 0x00406090 in the editor's city view. */
static void FloodNormalize(void *data) /* 0x00478420 */
{ MapNormalizeFloodplainAll(MissionSceneSurface(data)); }
static void FloodRevalidateWater(void *data) /* 0x00486E70 */
{ MapRevalidateWaterImages(MissionSceneSurface(data)); }
static void FloodRefreshTiles(void *data) /* 0x004DEA50 */
{ MapRefreshAllTiles(MissionSceneSurface(data)); }
static void FloodBuild(void *data, int32_t x0, int32_t y0, int32_t x1, int32_t y1) /* 0x004BE160 */
{ MissionSceneBuildFloods(data, x0, y0, x1, y1); }
static void FloodFertility(void *data) /* 0x00489030 */
{
    WindowsEditorFertility fertility;
    if (WindowsEditorBindFertility(&fertility, keys.host, data, keys.city.simulation))
        MapFertilityRefreshAll(&fertility.all);
    else WindowsDiagnosticLog("LostTomb: Alt+Z fertility 0x00489030 unbound\n");
}
static void RefreshFloodEditor(void *data) /* 0x00406090 */
{
    WindowsStartupHost *const host = data;
    MissionScene *const scene = keys.city.scene;
    const SavedGameGeometry *const geometry = MissionSceneGeometry(scene);
    MapSurfaceContext *const surface = MissionSceneSurface(scene);
    if (geometry == NULL || surface == NULL || surface->map == NULL) return;
    const FloodEditorRefreshState state = {.currentWindow = keys.city.currentWindow,
        .editorActive = &host->editorFlag605a3c, .mapWidth = &geometry->width,
        .mapHeight = &geometry->height};
    const FloodEditorRefreshOperations operations = {.userData = scene,
        .normalizeFloodplain = FloodNormalize, .revalidateWater = FloodRevalidateWater,
        .refreshTiles = FloodRefreshTiles, .buildFloods = FloodBuild,
        .refreshFertility = FloodFertility};
    FloodEditorRefresh(&state, &operations);
    host->graphics.redrawRequested = 1;
}

void WindowsCityKeysRefreshEditor(WindowsStartupHost *host)
{
    if (keys.bound && host == keys.host) RefreshFloodEditor(host);
}

void WindowsCityKeysBind(WindowsStartupHost *host,
    const WindowsCityKeyCity *city)
{
    keys.host = host;
    keys.bound = host != NULL && city != NULL && city->scene != NULL &&
        city->currentWindow != NULL && city->gamePaused != NULL;
    if (!keys.bound) return;
    keys.city = *city;
    keys.operations = (WindowKeyOperations){.userData = host,
        .changeGameSpeed = ChangeGameSpeed, .toggleOverlay = ToggleOverlay,
        .showAdvisor = ShowAdvisor, .focusNextLegion = FocusNextLegion,
        .rotateCity = RotateCity, .setBookmark = SetBookmark, .clearWarnings = ClearWarnings,
        .goToBookmark = GoToBookmark, .legionOrderButton = HostLegionOrderButton,
        .transportButton = TransportButton, .transportReturn = TransportReturn,
        .legionOrderToggle = HostLegionOrderToggle,
        .textCharacter = TextCharacter, .textHome = textHome, .textEnd = textEnd,
        .textRight = textRight, .textLeft = textLeft, .textInsert = textInsert,
        .textDelete = textDelete, .textBackspace = textBackspace,
        .textReturn = textReturn,
        .refreshTombOverlay = RefreshTombOverlay, .tradeAdvisorScroll = HostTradeAdvisorScroll,
        .storageOrdersScroll = HostStorageOrdersScroll, .toggleOrdersView = ToggleOrdersView,
        .storageOrdersVisibleRows = HostStorageOrdersVisibleRows,
        .fileListScroll = FileListScroll, .mapListScroll = MapListScroll,
        .playerListScroll = HostPlayerListScroll,
        .legionReturn = LegionReturn, .warshipButton = WarshipButton,
        .warshipReturn = WarshipReturn,
        .numericDigit = NumericDigit, .numericCancel = NumericCancel,
        .numericConfirm = NumericConfirm, .nudgeEmpireObject = NudgeEmpireObject,
        .selectText = SelectText, .selectSecondaryText = SelectSecondaryText,
        .godDebugEffect = GodDebugEffect, .updateBuildMenu = UpdateBuildMenu,
        .updateBuildButtons = UpdateBuildButtons, .unlockCampaign = UnlockCampaign,
        .playerRecordPath = HostPlayerRecordPath,
        .saveCampaignProfile = SaveCampaignProfile,
        .refreshFloodEditor = RefreshFloodEditor};
    /* .cityHotkey stays NULL: 0x0041D110 runs first in
       WindowsCheatsWindowMessage (0x00414DC9), once per message. */
    int32_t *const overlay = MissionSceneCurrentOverlay(city->scene);
    int32_t *const previous = MissionScenePreviousOverlay(city->scene);
    const SavedSceneStorage *const saved = MissionSceneStorage(city->scene);
    NativeLegionRecord *const legions = saved != NULL ?
        SavedSceneNativeSymbol(saved, SceneNativeFormations,
            (uint32_t)(LegionRecordCount * sizeof(NativeLegionRecord))) : NULL;
    /* The map click's selected units and the building-info window cells;
       the key owner falls back to its own cells before they exist. */
    const WindowsUnitSelectionCells units =
        WindowsCityConstructionUnitSelection(city->construction);
    BuildingInfoLiveState *const info = WindowsCityUiInfoState(host);
    uint8_t *const showAll = WindowsCityUiShowAllCell(host);
    keys.context = (WindowKeyContext){
        .operations = &keys.operations, .currentWindow = city->currentWindow,
        .redraw = &host->graphics.redrawRequested, .keyPressed = &keys.keyPressed,
        .buttonParameter = (uint32_t *)(void *)&host->buttonParameter,
        .buttonSecondaryParameter = (uint32_t *)(void *)&host->buttonSecondaryParameter,
        .controlHeld = &keys.controlHeld, .shiftHeld = &keys.shiftHeld,
        .editorActive = (const int32_t *)(const void *)&host->editorFlag605a3c,
        .cheatsDisabled = &keys.cheatsDisabled, .campaignLoaded = &keys.campaignLoaded,
        .gamePaused = city->gamePaused,
        .placementToggle = city->selectionLocked != NULL ?
            city->selectionLocked : &keys.placementToggle,
        /* Alt+D (0x00415071) toggles the scene cell 0x006FDC50 that the
           camera bounds and the editor minimap read. */
        .extraCameraBounds = MissionSceneExtraCameraBounds(city->scene),
        .alternateOverlay = city->alternateOverlay != NULL ?
            city->alternateOverlay : &keys.alternateOverlay,
        .showAll = showAll != NULL ? showAll : &keys.showAll,
        .overlay = overlay != NULL ? overlay : &keys.overlay,
        .previousOverlay = previous != NULL ? previous : &keys.previousOverlay,
        .keyScrollEast = (int32_t *)(void *)&host->keyScrollEast,
        .keyScrollWest = (int32_t *)(void *)&host->keyScrollWest,
        .keyScrollSouth = (int32_t *)(void *)&host->keyScrollSouth,
        .keyScrollNorth = (int32_t *)(void *)&host->keyScrollNorth,
        .selectedFormation = units.selectedLegion != NULL ?
            units.selectedLegion : &keys.selectedFormation,
        .legions = legions != NULL ? legions : &keys.legion,
        .selectedFormationId = info != NULL ? &info->formationId : &keys.selectedFormationId,
        .transportEnabled = units.transportActive != NULL ?
            units.transportActive : &keys.transportEnabled,
        .shipEnabled = units.warshipActive != NULL ? units.warshipActive : &keys.shipEnabled,
        .selectedTransport = units.selectedTransport != NULL ?
            units.selectedTransport : &keys.selectedTransport,
        .selectedShip = units.selectedWarship != NULL ?
            units.selectedWarship : &keys.selectedShip,
        .panelWarshipId = info != NULL ? &info->warshipId : &keys.panelWarshipId,
        .panelTransportId = info != NULL ? &info->transportId : &keys.panelTransportId,
        .buildingInfoKind = info != NULL ? &info->mode : &keys.buildingInfoKind,
        .selectedBuilding = info != NULL ? &info->buildingId : &keys.selectedBuilding,
        .selectionMode = info != NULL ? &info->ordersShown : &keys.selectionMode,
        .buildings = saved != NULL && saved->view.buildings != NULL ?
            saved->view.buildings : &keys.building,
        .advisor = &keys.advisor,
        .debugGod = &keys.debugGod, .debugLevel = &keys.debugLevel,
        .debugEffect = &keys.debugEffect, .allowAllBuildings = &keys.allowAllBuildings,
        .debugGridOverlay = &keys.debugGridOverlay,
        .currentText = &keys.currentText, .secondaryText = &keys.secondaryText,
        .rawButtonBits = &keys.rawButtonBits, .quitRequested = &keys.quitRequested};
    /* F5 and F7..F9: the display operations and the graphics cells. */
    WindowsDisplayModeBindKeys(host, &keys.operations, &keys.context);
}

int32_t WindowsCityKeysMessage(WindowsStartupHost *host,
    void *window, uint32_t message, uintptr_t wparam, intptr_t lparam,
    intptr_t *result)
{
    if (!keys.bound || host != keys.host || result == NULL) return 0;
    if (message != WM_KEYDOWN && message != WM_KEYUP && message != WM_CHAR &&
            message != WM_SYSKEYDOWN)
        return 0;
    /* F6 0x0041614C flips 0x00E38E5C and re-creates the session; with the
       flag set 0x00426B40 takes the exclusive cooperative level 0x13 and
       SetDisplayMode, then maximizes the window. The native path has no
       windowed form, and the host keeps its windowed session, so F6 and
       the Options full-screen row (which posts F6) change nothing here. */
    if (message == WM_KEYDOWN && (wparam == VK_ESCAPE || wparam == VK_F6))
        return 0;
    *result = WindowProcedureKeyboard(&keys.context, window, message,
        wparam, lparam);
    host->currentWindowId = *keys.city.currentWindow;
    return 1;
}
