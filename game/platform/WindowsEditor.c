#include "platform/WindowsEditor.h"

/* Native globals: one set for the process, as 0x00413ED0 initializes them. */
static WindowsEditorCellsContext editorCells = {.brushSize = 2,
    .empireRoute = 1, .empireRouteDirty = 1, .empireRoutePoint = -1};

WindowsEditorCellsContext *WindowsEditorCells(void)
{
    return &editorCells;
}

/* ---- The editor paint 0x00478440 ------------------------------------- */
#include <stddef.h>
#include <stdio.h>
#include "platform/WindowsStartupHost.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsCheats.h"
#include "platform/WindowsGameInput.h"
#include "scenario/MissionScene.h"
#include "scenario/ScenarioMetadata.h"
#include "editor/PaintApplyLive.h"
#include "editor/TerrainKinds.h"
#include "editor/TerrainRefresh.h"
#include "map/TerrainQueries.h"
#include "map/Moisture.h"
#include "map/FertilityRegion.h"
#include "map/GridGeometry.h"

enum { MeadowImageTag = 534 }; /* F56C64, the meadow image group */

/* 0x005CC778: the brush cells in rings, 1, 5, 13, 25 and 41 entries. */
static const PaintOffset brushOffsets[41] = {
    {0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1},
    {0, -2}, {2, 0}, {0, 2}, {-2, 0}, {0, -3}, {1, -2}, {2, -1}, {3, 0}, {2, 1},
    {1, 2}, {0, 3}, {-1, 2}, {-2, 1}, {-3, 0}, {-2, -1}, {-1, -2}, {0, -4},
    {1, -3}, {2, -2}, {3, -1}, {4, 0}, {3, 1}, {2, 2}, {1, 3}, {0, 4}, {-1, 3},
    {-2, 2}, {-3, 1}, {-4, 0}, {-3, -1}, {-2, -2}, {-1, -3}};
/* The fertility refresh's x87 factors 0x0056F528, 0x0056F670, 0x0056F668
   and 0x0056F660. */
static const double meadowFloodScale = 0.03333333333333333;
static const double meadowScoreScale = 0.11;
static const double meadowImageScale = 0.08333333333333333;
static const double meadowFinalScale = 99.0;

typedef struct EditorPaint {
    const WindowsEditorPaintInputs *in;
    MapSurfaceContext *surface;
    const SavedSceneStorage *saved;
    const SavedGameGeometry *geometry;
    EditorTerrainKindState kinds;
    FertilityRegionContext fertility;
} EditorPaint;

/* One report per missing owner, by its native address. */
static void PaintUnbound(const char *owner)
{
    static const char *logged[8];
    char line[96];
    uint32_t i = 0;
    for (; i < 8 && logged[i] != NULL; ++i) if (logged[i] == owner) return;
    if (i < 8) logged[i] = owner;
    (void)snprintf(line, sizeof(line), "LostTomb: editor paint owner %s unbound\n", owner);
    WindowsDiagnosticLog(line);
}
static uint32_t *Terrain(const EditorPaint *p) { return p->surface->map->terrain; }
static int32_t GridStart(const EditorPaint *p) { return p->geometry->gridStart; }

static uint8_t PaintSizeCheck(void *d, int32_t x, int32_t y, int32_t size) /* 0x0046F9A0 */
{
    const EditorPaint *const p = d;
    return MapGridSizeReachesOutside(p->surface->geometry, x, y, size) ? 1u : 0u;
}
static uint32_t PaintWaterEdge(void *d, int32_t x, int32_t y) /* 0x00477D40 */
{
    const EditorPaint *const p = d;
    return EditorTileDeepWaterEdge(Terrain(p), GridStart(p), x, y);
}
static int32_t PaintWaterCorner(void *d, int32_t offset) /* 0x0047ED60 */
{
    const EditorPaint *const p = d;
    return MapWaterCornerAt(Terrain(p), offset);
}
static uint32_t PaintTerrainAllowed(void *d, uint32_t value, int8_t wide) /* 0x004EC410 */
{
    const EditorPaint *const p = d;
    uint32_t allowed = 0;
    if (!WindowsSimulationEditorAnimalTerrain(p->in->simulation, value, wide, &allowed))
        PaintUnbound("0x004EC410 animal terrain");
    return allowed;
}
static void PaintRiverEntry(void *d, int32_t x, int32_t y, int32_t generate) /* 0x004BBD40 */
{
    const EditorPaint *const p = d;
    if (!WindowsSimulationSetRiverEntry(p->in->simulation, x, y, generate))
        PaintUnbound("0x004BBD40 river entry");
}
static void PaintClearBuilding(void *d, int32_t building, int32_t x, int32_t y) /* 0x0047C480 */
{
    const EditorPaint *const p = d;
    if (!WindowsSimulationEditorClearBuilding(p->in->simulation, building, x, y))
        PaintUnbound("0x0047C480 building tiles");
}
static void PaintDeleteBuilding(void *d, int32_t building) /* 0x0046AC10 */
{
    const EditorPaint *const p = d;
    if (!WindowsSimulationEditorDeleteBuilding(p->in->simulation, building))
        PaintUnbound("0x0046AC10 building delete");
}
static void PaintClearTile(void *d, int32_t x, int32_t y) /* 0x00477960 */
{
    EditorPaint *const p = d;
    WindowsEditorCellsContext *const e = WindowsEditorCells();
    const SavedSceneViews *const v = &p->saved->view;
    EditorTileClear(Terrain(p), p->surface->canalWater, p->surface->propertyFlags,
        p->surface->buildingIds, (int16_t *)(void *)v->heatGrid, v->buildingDamageGrid,
        p->surface->edgeFlags, GridStart(p), x, y,
        (int32_t *)(void *)p->surface->currentTile, (int32_t *)(void *)&e->paintChanged,
        (int32_t *)(void *)&e->paintBlocked);
}
static void PaintTrees(void *d, int32_t x, int32_t y) /* 0x004779F0 */
{ EditorTerrainSet004779f0(&((EditorPaint *)d)->kinds, x, y); }
static void PaintWater(void *d, int32_t x, int32_t y) /* 0x00477C20 */
{
    EditorPaint *const p = d;
    EditorTerrainSet00477c20(&p->kinds, p->saved->view.elevationGrid, x, y);
}
static void PaintRock(void *d, int32_t x, int32_t y, uint32_t kind) /* 0x00477A40 */
{ EditorTerrainSetRockKind(&((EditorPaint *)d)->kinds, x, y, kind); }
static void PaintDune(void *d, int32_t x, int32_t y) /* 0x00477AB0 */
{ EditorTerrainSet00477ab0(&((EditorPaint *)d)->kinds, x, y); }
static void PaintMeadow(void *d, int32_t x, int32_t y) /* 0x00477B10 */
{ EditorTerrainSet00477b10(&((EditorPaint *)d)->kinds, x, y); }
static void PaintMarsh(void *d, int32_t x, int32_t y) /* 0x00477B70 */
{ EditorTerrainSet00477b70(&((EditorPaint *)d)->kinds, x, y); }
static void PaintFloodplain(void *d, int32_t x, int32_t y) /* 0x00477BD0 */
{
    EditorPaint *const p = d;
    EditorTileSetFloodplain(Terrain(p), p->saved->view.elevationGrid, GridStart(p),
        x, y, (int32_t *)(void *)p->surface->currentTile,
        (int32_t *)(void *)&WindowsEditorCells()->paintChanged);
}
static void PaintCanal(void *d, int32_t x, int32_t y) /* 0x00477CE0 */
{ EditorTerrainSet00477ce0(&((EditorPaint *)d)->kinds, x, y); }
static void PaintRoad(void *d, int32_t x, int32_t y) /* 0x00477C80 */
{ EditorTerrainSet00477c80(&((EditorPaint *)d)->kinds, x, y); }
static uint8_t PaintExtend(void *d, int32_t x, int32_t y) /* 0x00477F70 */
{ return MapExtendFloodplain(((EditorPaint *)d)->surface, x, y); }
static uint8_t PaintRemoveBlocked(void *d, int32_t x, int32_t y) /* 0x00478090 */
{ return MapRemoveBlockedFloodplain(((EditorPaint *)d)->surface, x, y); }
static uint8_t PaintTrim(void *d, int32_t x, int32_t y) /* 0x00478270 */
{ return MapTrimFloodplainSpurs(((EditorPaint *)d)->surface, x, y); }
static void PaintRebuildFertility(void *d, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{ MapRebuildFertility(((EditorPaint *)d)->surface, x0, y0, x1, y1); } /* 0x00487450 */
static void PaintRefreshRegion(void *d, int32_t x, int32_t y, int32_t radius) /* 0x00477DD0 */
{ MapRefreshPaintedRegion(((EditorPaint *)d)->surface, x, y, radius); }
static void PaintRefreshFertility(void *d, int32_t x0, int32_t y0, int32_t x1, int32_t y1,
    int32_t flag) /* 0x00488E90 */
{
    EditorPaint *const p = d;
    if (p->fertility.rings == NULL) {
        PaintUnbound("0x00488E90 fertility rings");
        return;
    }
    MapFertilityRefreshRegion(&p->fertility, x0, y0, x1, y1, (uint8_t)flag);
}

static const PaintOperations paintOperations = {
    .gridSizeCheck = PaintSizeCheck, .waterEdge = PaintWaterEdge,
    .waterCorner = PaintWaterCorner, .terrainAllowed = PaintTerrainAllowed,
    .setRiverEntry = PaintRiverEntry, .clearBuildingTiles = PaintClearBuilding,
    .deleteBuilding = PaintDeleteBuilding, .clearTile = PaintClearTile,
    .setTrees = PaintTrees, .setWater = PaintWater, .setRock = PaintRock,
    .setDune = PaintDune, .setMeadow = PaintMeadow, .setMarsh = PaintMarsh,
    .setFloodplain = PaintFloodplain, .setCanal = PaintCanal, .setRoad = PaintRoad,
    .extendFloodplain = PaintExtend, .removeBlocked = PaintRemoveBlocked,
    .trimSpurs = PaintTrim, .rebuildFertility = PaintRebuildFertility,
    .refreshRegion = PaintRefreshRegion, .refreshFertility = PaintRefreshFertility};

/* The context of 0x00488E90 over the scene's surface. */
static void FertilityRegion(FertilityRegionContext *f, WindowsStartupHost *host,
    MapSurfaceContext *surface, const SavedGameGeometry *geometry,
    WindowsSimulation *simulation)
{
    *f = (FertilityRegionContext){.width = &geometry->width,
        .height = &geometry->height, .origin = &geometry->gridStart,
        .rowSkip = &geometry->gridBorder, .cursor = surface->currentTile,
        .floodTiles = surface->floodTiles, .terrain = surface->map->terrain,
        .images = surface->imageIds,
        .fertility = (uint8_t *)(uintptr_t)surface->meadowValue, /* 0x00A5D4CC */
        .imageBase = &host->spriteTags[MeadowImageTag].imageIndex,
        .floodScale = &meadowFloodScale, .scoreScale = &meadowScoreScale,
        .imageScale = &meadowImageScale, .finalScale = &meadowFinalScale,
        .rings = WindowsSimulationDesirabilityRings(simulation),
        .surface = surface};
}

int32_t WindowsEditorBindFertility(WindowsEditorFertility *f,
    WindowsStartupHost *host, MissionScene *scene,
    WindowsSimulation *simulation)
{
    MapSurfaceContext *const surface =
        scene != NULL ? MissionSceneSurface(scene) : NULL;
    const SavedGameGeometry *const geometry =
        scene != NULL ? MissionSceneGeometry(scene) : NULL;
    if (f == NULL || host == NULL || surface == NULL || geometry == NULL ||
            surface->map == NULL) return 0;
    FertilityRegion(&f->region, host, surface, geometry, simulation);
    if (f->region.rings == NULL) return 0;
    f->all = (FertilityRefreshContext){.width = &geometry->width,
        .height = &geometry->height, .userData = &f->region,
        .refreshRegion = MapFertilityRefreshRegionCallback};
    return 1;
}

int32_t WindowsEditorPaint(const WindowsEditorPaintInputs *in,
    int32_t x, int32_t y)
{
    if (in == NULL || in->host == NULL || in->scene == NULL || in->terrainRefresh == NULL ||
            in->tool == NULL || in->anchorTile == NULL) {
        PaintUnbound("0x00478440 inputs");
        return 0;
    }
    WindowsEditorCellsContext *const e = WindowsEditorCells();
    EditorPaint p = {.in = in, .surface = MissionSceneSurface(in->scene),
        .saved = MissionSceneStorage(in->scene),
        .geometry = MissionSceneGeometry(in->scene)};
    if (p.surface == NULL || p.saved == NULL || p.geometry == NULL ||
            p.surface->map == NULL || p.surface->geometry == NULL) {
        PaintUnbound("0x00478440 map surface");
        return 0;
    }
    /* The refreshes read the scene's image context tables (0x005CA958 and
       0x005CBDC8 besides the surface's own). */
    if (in->terrainRefresh->waterAuxiliary == NULL ||
            in->terrainRefresh->elevationAuxiliary == NULL) {
        SurfaceImageTables *const tables = MissionSceneImageTables(in->scene);
        if (tables == NULL) {
            PaintUnbound("0x00478440 image tables");
            return 0;
        }
        EditorTerrainBindImageTables(in->terrainRefresh, tables);
    }
    /* Chunk 75's bytes are the 0x007848D8 metadata. */
    ScenarioMetadata *const m = (ScenarioMetadata *)(void *)p.saved->view.metadata;
    p.kinds = (EditorTerrainKindState){.terrain = Terrain(&p),
        .gridOrigin = (const uint32_t *)(const void *)&p.geometry->gridStart,
        .currentGridOffset = p.surface->currentTile, .sameKind = &e->paintBlocked,
        .changedKind = &e->paintChanged};
    FertilityRegion(&p.fertility, in->host, p.surface, p.geometry, in->simulation);
    PaintOperations ops = paintOperations;
    ops.userData = &p;
    /* The point tools index their tables from 1: the native bases are one
       element before the saved arrays (0x00784BBE, 0x00784B72, 0x00784B62,
       0x00784CBC, 0x00784DC0 and their y columns). */
    const PaintApplyLive live = {.tool = in->tool, .brushSize = &e->brushSize,
        .toolKind = &e->tool, .herdIndex = &e->riverPoint, .landingIndex = &e->otherPoint,
        .fishingIndex = &e->specialPoint, .invasionIndex = &e->invasionPoint,
        .width = &p.geometry->width, .height = &p.geometry->height,
        .gridOrigin = &p.geometry->gridStart,
        .originX = &p.surface->geometry->bounds.minimumX, /* 0x00BCA2E8 */
        .originY = &p.surface->geometry->bounds.minimumY,
        .herdTile = (const int32_t *)(const void *)in->anchorTile,
        .selectedTile = (int32_t *)(void *)p.surface->currentTile,
        .terrain = Terrain(&p), .buildingIds = p.surface->buildingIds,
        .earthquakeXy = &m->earthquakeX, .entryXy = &m->landEntryX,
        .exitXy = &m->landExitX,
        .invasionX = (int16_t *)(void *)m->invasionPointX - 1,
        .invasionY = (int16_t *)(void *)m->invasionPointY - 1,
        .fishingX = m->fishingPointX - 1, .fishingY = m->fishingPointY - 1,
        .herdX = m->shortEntryX - 1, .herdY = m->shortEntryY - 1,
        .wideHerdX = m->wideEntryX - 1, .wideHerdY = m->wideEntryY - 1,
        .landingX = m->seaLandingX - 1, .landingY = m->seaLandingY - 1,
        .riverEntryXy = &m->riverEntryX, .riverExitXy = &m->riverExitX,
        .offsets = brushOffsets, .immediateRevalidation = WindowsCheatsCtrlHeld(),
        .difficulty = &m->difficultyLevel,
        .pendingRevalidation = p.surface->waterRevalidationPending,
        .refresh = in->terrainRefresh, .ops = &ops};
    EditorPaintApplyLive(&live, x, y);
    return 1;
}

/* ---- The select list 0x00403C00 -------------------------------------- */
static WindowsEditorSelectListContext selectList;

WindowsEditorSelectListContext *WindowsEditorSelectList(void)
{
    return &selectList;
}

void WindowsEditorSelectListOpen(uint8_t *currentWindow,
    const SelectionPopupRequest *r)
{
    if (r != NULL && r->completion != 0) {
        WindowsDiagnosticLog(
            "LostTomb: select list completion action unbound\n");
        return;
    }
    WindowsEditorSelectListOpenAction(currentWindow, r, NULL);
}

void WindowsEditorSelectListOpenAction(uint8_t *currentWindow,
    const SelectionPopupRequest *r, EditorSelectAction *onChoose)
{
    WindowsEditorSelectListContext *const l = &selectList;
    if (currentWindow == NULL || r == NULL) return;
    const EditorSelectListState state = {.x = &l->x, .y = &l->y, .count = &l->count,
        .rows = &l->rows, .columns = &l->columns, .languageGroup = &l->languageGroup,
        .textBase = &l->textBase, .target8 = &l->target8, .target16 = &l->target16,
        .target32 = &l->target32, .use = &l->use, .targetKind = &l->targetKind,
        .heading = &l->heading, .onChoose = &l->onChoose, .items = l->items,
        .buttons = l->buttons.select, .previousWindow = &l->previousWindow,
        .currentWindow = currentWindow, .windowRefreshInterval = &l->windowRefreshInterval};
    EditorSelectListOpen(&state, r->x, r->y, r->count, r->languageGroup,
        r->firstText, r->byteDestination, r->wordDestination, r->dwordDestination,
        r->postAction, r->storageWidth, (uint8_t)r->preserveMapping, onChoose,
        (uint8_t)r->alternateMode, r->rows, r->disableEdges);
}

static void *newMapOwner;
static WindowsEditorNewMapContext newMapRun;

void WindowsEditorBindNewMap(void *owner, WindowsEditorNewMapContext run)
{
    newMapOwner = owner;
    newMapRun = run;
}

int32_t WindowsEditorNewMap(int32_t size, int32_t editorRecords)
{
    return newMapRun != NULL ? newMapRun(newMapOwner, size, editorRecords) : 0;
}

int32_t WindowsEditorNewMapBound(void)
{
    return newMapRun != NULL;
}
