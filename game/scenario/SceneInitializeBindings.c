#include "scenario/SceneInitializeBindings.h"
#include "building/VenueImages.h"
#include "scenario/SavedSceneStorage.h"
#include "scenario/ScenarioMetadata.h"

static uint8_t Inside(void *userData, int32_t x, int32_t y)
{
    const SceneInitializeBindings *const c = userData;
    return MapGridIsInside(c->records->grid, x, y);
}

static void Floods(void *userData, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    const SceneInitializeBindings *const c = userData;
    FloodsBuild(c->floods, x0, y0, x1, y1);
}

static void Lookup(void *userData, int32_t orientation, int32_t force)
{
    const SceneInitializeBindings *const c = userData;
    /* Native00430530's second stack slot is unused. */
    (void)force;
    CityViewCalculateLookup(c->records->view, orientation);
}

static int32_t Warships(void *userData)
{
    const SceneInitializeBindings *const c = userData;
    return BuildingCountActiveTypeB6(c->records->buildings,
        *c->records->highestBuilding);
}

void SavedGameBindScene(SavedGameInitializeOperations *ops,
    SceneInitializeBindings *c)
{
    c->initialize->operations = ops;
    c->records->initialize = c->initialize;
    c->counts->initialize = c->initialize;
    c->storage->initialize = c->initialize;
    c->exportKeep->initialize = c->initialize;
    c->rotated->surface = c->surface;
    c->rotated->venue->citizenRouting = c->routing->citizen;
    c->rotated->highestId = c->records->highestBuilding;
    c->rotated->pyramidStyle = c->storage->assetMonuments->pyramidStyle;
    c->rotated->pyramidPartCounts = (const int32_t *)pyramidPartCounts;
    c->rotated->mastabaPartCounts = (const int32_t *)mastabaPartCounts;
    c->rotatedOperations = c->rotated->operations != NULL ?
        *c->rotated->operations : (RotatedBuildingOperations){0};
    c->surface->pyramidStyle =
        (const uint32_t *)c->storage->assetMonuments->pyramidStyle;
    c->surface->pyramidRegular = pyramidRegularSpecial;
    c->surface->pyramidStyleFive = pyramidMastabaSpecial;
    c->surface->pyramidComplexOffsets = pyramidComplexTempleOffsets;
    c->pyramidImages = (PyramidImageContext){c->surface,
        &pyramidImageInitialData,
        pyramidPartCounts, mastabaPartCounts};
    RotatedBindVenueAdjacentImages(&c->rotatedOperations,c->surface);
    RotatedBindPyramidImage(&c->rotatedOperations,&c->pyramidImages);
    c->rotated->operations = &c->rotatedOperations;
    c->floods->surface = c->surface;
    c->floodLists->random = c->surface->random;
    FloodBuildBindLists(c->floods, c->floodOperations, c->floodLists);
    SavedGameBindAssetSteps(ops, c->assets);
    SavedGameBindRecordSteps(ops, c->records);
    SavedGameBindRouteSteps(ops, c->routing);
    SavedGameBindCountSteps(ops, c->counts);
    SavedGameBindUiSteps(ops, c->ui);
    SavedGameBindStorageSteps(ops, c->storage);
    SavedGameBindEconomySteps(ops, c->economy);
    SavedGameBindSurfaceStep(ops, c->surface);
    SavedGameBindMoistureStep(ops, c->surface);
    SavedGameBindKingdomAccessStep(ops, c->kingdom);
    SavedGameBindRotatedBuildingsStep(ops, c->rotated);
    SavedGameBindExportKeep(ops, c->exportKeep);
    ops->userData = c;
    ops->mapInside = Inside;
    ops->buildFloods = Floods;
    ops->calculateLookup = Lookup;
    ops->countWarshipWharves = Warships;
}

/* Attach the deserialized scene, not preview/map-only storage. Run after the
 * reader and before initialization: map origin/dimensions are serialized and
 * may change between missions. Mutable process-lifetime tables and child
 * providers are retained in the caller's contexts. */
void SavedGameBindSceneStorage(
    SceneInitializeBindings *c, SavedSceneStorage *scene,
    const SavedGameReadContext *reader)
{
    const SavedSceneViews *const v = &scene->view;
    SavedGameInitializeContext *const init = c->initialize;
    MapSurfaceContext *const surface = c->surface;
    ScenarioMetadata *const metadata =
        (ScenarioMetadata *)(void *)v->metadata;

    /* 004D52A0: source7848D8, climate7848DC, geometry784904,
     * invasion pairs784BC0/784BE0. These are byte offsets in chunk75;
     * they do not depend on Ghidra DAT pointer units. */
    init->scenarioClimate = &metadata->environment;
    init->scenarioGeometry =
        (const SavedGameGeometry *)(const void *)&metadata->mapWidth;
    init->invasionX = (int16_t *)(void *)metadata->invasionPointX;
    init->invasionY = (int16_t *)(void *)metadata->invasionPointY;
    init->mapImageGrid = v->images;
    init->players = v->players;
    init->currentPlayer = v->currentPlayer;
    init->cityViewOrientation = v->cityOrientation;
    init->fileVersion = &reader->chunkIo->fileVersion;

    c->records->terrain = v->terrain;
    c->records->propertyFlags = v->properties;
    c->records->buildings = v->buildings;
    c->records->walkers = v->walkers;
    c->records->routeWalkerIds = scene->destinations[22];

    c->routing->geometry = init->geometry;
    c->routing->terrain = v->terrain;
    c->routing->buildingIds = v->buildingIds;
    c->routing->buildings = v->buildings;
    c->routing->random = v->random;
    c->routing->images = v->images;
    c->routing->edges = v->edges;
    c->routing->cityOrientation = v->cityOrientation;

    c->counts->buildings = v->buildings;
    c->counts->walkers = v->walkers;
    c->counts->roads->terrain = v->terrain;
    c->counts->roads->citizenRouting =
        (const int8_t *)c->routing->citizen;
    c->counts->access->buildingIds = v->buildingIds;

    c->storage->buildings = v->buildings;
    c->storage->storages = (BuildingStorageRecord *)(void *)v->storages;
    c->kingdom->buildings = v->buildings;
    c->kingdom->players = v->players;
    c->kingdom->currentPlayer = v->currentPlayer;
    c->kingdom->routes = c->routing;
    c->kingdom->surface = surface;
    c->kingdom->view = c->records->view;
    c->exportKeep->events =
        (ScenarioEvent *)(void *)((uint8_t *)scene->destinations[136] + 4);
    c->exportKeep->eventCount = scene->destinations[136];
    c->exportKeep->monuments->players = v->players;
    c->exportKeep->monuments->currentPlayer = v->currentPlayer;

    surface->map->terrain = v->terrain;
    surface->map->origin = init->scenarioGeometry->gridStart;
    surface->map->width = init->scenarioGeometry->width;
    surface->map->height = init->scenarioGeometry->height;
    surface->geometry = c->records->grid;
    c->records->surfaceMap = surface->map;
    surface->borderSize = &init->geometry->gridBorder;
    surface->rowXStart = c->records->rowXStart;
    surface->rowXEnd = c->records->rowXEnd;
    surface->rowStartOffset = c->records->rowStartOffset;
    surface->heightValues = v->heightValues;
    surface->imageIds = v->images;
    surface->propertyFlags = v->properties;
    surface->edgeFlags = v->edges;
    surface->canalWater = v->canalWater;
    surface->fertility = v->fertility;
    surface->variationTag = v->variationTag;
    surface->meadowValue = v->meadowValue;
    surface->random = v->random;
    /* surface->climate remains the caller-owned current-climate view;
       native004D52A0 updates it from scenarioClimate during initialize. */
    surface->buildingIds = v->buildingIds;
    surface->buildings = v->buildings;
    c->floods->map = surface->map;
    c->floods->surface = surface;
}
