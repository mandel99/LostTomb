#include "scenario/SceneMonumentImages.h"
#include "monuments/MonumentVtableIds.h"
#include "monuments/ComplexMonumentTables.h"
#include "monuments/MausoleumParts.h"
#include "monuments/RoyalTombQueries.h"
#include "monuments/Stages.h"
#include "rendering/PreviewConstructLive.h"
#include "monuments/StartupGeometry.h"
#include "monuments/SunTempleParts.h"
#include <string.h>

/* Special part (+0x50) each tomb object's constructor stores: 0x0054314B,
   0x00556837, 0x0054FF57 and 0x00548147 (vtables 570160/570268/570228/5701E8). */
static const int32_t tombLastPart[4] = {166, 10, 436, 31};

/* The base constructor 0x004E5210 fills the header (vtable, mode, base part
   and names); the image and work paths read only the derived part records. */
static void ConstructBase(void *userData, MonumentObjectHeader *object)
{
    (void)userData;
    memset(object, 0, sizeof *object);
}

/* vtable +0x20: library 0x0040EB90, Abu Simbel 0x00401AF0 (the caesareum
   place member never asks). */
static void RoadAccess(void *data, void *object, int32_t building, int32_t *x, int32_t *y)
{
    SceneMonumentImages *const m = data;
    if (object == &m->libraryObject)
        (void)LibraryWorkTile(m->place.buildings,
            (const LibraryEntranceDefinition *)(const void *)
            &m->libraryObject.parts[0].preservedWord2, building, x, y); /* 0x006FD62C */
    else if (object == &m->abuSimbelObject)
        (void)AbuSimbelEntranceTile(m->place.buildings, building, x, y);
}

/* vtable +0x18: library 0x0040DCA0, caesareum and Abu Simbel 0x004017A0. */
static void UpdateImages(void *data, void *object, int32_t building)
{
    SceneMonumentImages *const m = data;
    if (object == &m->libraryObject)
        LibraryUpdateMap(&m->complex[SceneMonumentLibrary], building);
    else if (object == &m->caesareumObject)
        MonumentUpdateImageParts(&m->complex[SceneMonumentCaesareum], building);
    else if (object == &m->abuSimbelObject)
        MonumentUpdateImageParts(&m->complex[SceneMonumentAbuSimbel], building);
}

int32_t SceneMonumentNoProgress(void *object, int32_t building, int32_t mode)
{
    (void)mode;
    return MonumentNoProgress(object, building, NULL);
}

void SceneBindMonumentConstruction(SceneMonumentImages *m,
    BuildingAllocationContext *allocation, ConstructionSupportContext *support)
{
    m->place.allocation = allocation;
    m->place.support = support;
    m->mausoleumPlace.allocation = allocation;
    m->mausoleumPlace.support = support;
    m->tombConstruction.allocation = allocation;
    m->tombConstruction.support = support;
    m->sunTempleConstruction.allocation = allocation;
    m->sunTempleConstruction.support = support;
}

void SceneSunTempleCreate(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building)
{
    SunTempleConstructLive(&m->sunTempleConstruction, x, y, building);
}
void SceneLibraryPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    LibraryPlace(&m->place, &m->libraryObject, x, y, building, preview);
}
void SceneCaesareumPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    CaesareumPlace(&m->place, &m->caesareumObject, x, y, building, preview);
}
/* vtable +0x18 of the lighthouse, 0x004E69C0. */
static void LighthouseUpdate(void *data, int32_t building)
{
    SceneMonumentImages *const m = data;
    LighthouseUpdateMap(&m->complex[SceneMonumentLighthouse], building);
}
void SceneLighthousePlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    LighthouseConstructLive(&m->sunTempleConstruction, &m->lighthouse, x, y, building,
        preview);
}
void SceneMausoleumPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t mode)
{
    MausoleumPlace(&m->mausoleumPlace, x, y, building, mode);
}
const int32_t sceneRoyalTombPartCounts[4] = {0xa7, 0x9e, 0x1b5, 0x201};

/* vtable +0x18 of every royal tomb: 0x005468D0 on the receiving object. */
static void TombUpdate(void *user, void *receiver, int32_t building)
{
    SceneMonumentImages *const m = user;
    for (int32_t k = 0; k < 4; ++k)
        if (m->tombObject[k] == receiver) RoyalTombUpdateMap(&m->tomb[k], building);
}
void SceneRoyalTombPlace(SceneMonumentImages *m, int32_t kind, int32_t x,
    int32_t y, int32_t building, uint8_t skip)
{
    void (*const place[4])(LargeConstructionContext *, void *, int32_t, int32_t, int32_t,
        uint8_t) = {MonumentConstructSmallRoyalTomb, MonumentConstructMediumRoyalTomb,
        MonumentConstructLargeRoyalTomb, MonumentConstructGrandRoyalTomb};
    place[kind](&m->tombConstruction, m->tombObject[kind], x, y, building, skip);
}

static int32_t TombUnwindFilter(void *context, void *exceptionPointers)
{
    (void)context;
    (void)exceptionPointers;
    return 0; /* EXCEPTION_CONTINUE_SEARCH */
}
static void TombConstructBase(void *object)
{
    memset(object, 0, sizeof(MonumentObjectHeader));
}
static void TombDestroyBase(void *object)
{
    (void)object;
}

/* The static initializers 0x00413D00 (small), 0x00413D40 (medium),
   0x00413D80 (grand) and 0x00413DC0 (large) construct the tombs in this
   order from the start of the CRT random sequence; the startup geometry
   0x004141D3 then projects their parts from the tile size. */
static void ConstructRoyalTombs(SceneMonumentImages *m,
    const ProjectionSettings *settings)
{
    static const PreviewBindings base = {NULL, TombConstructBase, RoyalTombBaseVtable};
    static const CrtEhVectorHost vector = {NULL, TombUnwindFilter};
    static const LifecycleGuardLive guard = {NULL, LifecycleGuardRunDirect};
    static const uint32_t vtables[4] = {SmallRoyalTombVtable, MediumRoyalTombVtable,
        LargeRoyalTombVtable, GrandRoyalTombVtable};
    static const uint32_t partsOffset[4] = {offsetof(SmallRoyalTombObject, parts),
        offsetof(MediumRoyalTombObject, parts), offsetof(LargeRoyalTombObject, parts),
        offsetof(GrandRoyalTombObject, parts)};
    void *(*const construct[4])(const PreviewConstructLive *, void *) = {
        PreviewConstructA7Live, PreviewConstruct9eLive,
        PreviewConstruct1b5Live, PreviewConstruct201Live};
    static const int32_t order[4] = {0, 1, 3, 2};
    CrtRandom random;
    CrtRandomSeed(&random, 1u);
    m->tombObject[0] = (uint8_t *)m->tombSmallObject;
    m->tombObject[1] = (uint8_t *)m->tombMediumObject;
    m->tombObject[2] = (uint8_t *)m->tombLargeObject;
    m->tombObject[3] = (uint8_t *)m->tombGrandObject;
    for (int32_t i = 0; i < 4; ++i) {
        const int32_t k = order[i];
        const PreviewConstructLive c = {.base = &base, .vector = &vector,
            .guard = &guard, .random = &random, .destroyBase = TombDestroyBase,
            .vtableWord = vtables[k]};
        (void)construct[k](&c, m->tombObject[k]);
        m->tombParts[k] = (ProjectionRecord *)(void *)(m->tombObject[k] + partsOffset[k]);
    }
    SmallTombPartGeometryInitialize(m->tombParts[0], settings);
    MediumTombPartGeometryInitialize(m->tombParts[1], settings);
    LargeTombPartGeometryInitialize(m->tombParts[2], settings);
    GrandTombPartGeometryInitialize(m->tombParts[3], settings);
    for (int32_t k = 0; k < 4; ++k)
        m->tombPlacement[k] = (MonumentPlacementObject){
            .parts = (const MonumentImagePart *)(const void *)m->tombParts[k],
            .specialPart = (const uint32_t *)(const void *)(m->tombObject[k] + 0x50),
            .predicate = RoyalTombTerrainAllowed}; /* vtable +0x10 0x00547DE0 */
}

void SceneAbuSimbelPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview)
{
    AbuSimbelPlace(&m->place, &m->abuSimbelObject, x, y, building, preview);
}

void SceneBindMonumentImages(SceneMonumentImages *m,
    const SceneMonumentImageInputs *in, ConstructionLoadContext *load,
    RotatedBuildingOperations *rotated)
{
    static const enum MonumentQueryMethod queries[SceneMonumentCount] = {
        QueryCaesareum, QueryLighthouse, QueryLibrary,
        QueryAbuSimbel};
    /* vtable +0x18: caesareum and Abu Simbel 0x004017A0, lighthouse 0x004E69C0,
       library 0x0040DCA0. */
    static const enum MonumentImageMethod methods[SceneMonumentCount] = {
        ImageParts, ImageLighthouse, ImageLibrary, ImageParts};
    static const int32_t rotatedSlots[SceneMonumentCount] = {
        RotatedCaesareum, RotatedLighthouse, RotatedLibrary,
        RotatedAbuSimbel};
    const MonumentObjectOperations ops = {.constructBase = ConstructBase};
    const SpriteLibraryLoadContext *libraries = in->assets->libraries; /* 0x00F55BB0 */
    const MonumentImagePart *parts[SceneMonumentCount];

    (void)CaesareumObjectConstruct(&ops, &m->caesareumObject);
    (void)LibraryObjectConstruct(&ops, &m->libraryObject);
    (void)AbuSimbelObjectConstruct(&ops, &m->abuSimbelObject);
    {
        /* Startup 0x004141D3..0x00414223 (after the viewport 0x004303A0):
           each part's tile offset and view offsets from the tile size. */
        const ProjectionSettings settings = {(uint32_t)in->viewport->tileHalfHeight,
            (uint32_t)in->viewport->tileHalfWidth};
        AbuSimbelPartGeometryInitialize(m->abuSimbelObject.parts, &settings);
        LibraryPartGeometryInitialize(m->libraryObject.parts, &settings);
        CaesareumPartGeometryInitialize(m->caesareumObject.parts, &settings);
        LighthousePartGeometryInitialize(
            (ProjectionRecord *)(void *)lighthouseParts, &settings);
        SunTemplePartGeometryInitialize(
            (ProjectionRecord *)(void *)sunTempleParts, &settings);
        ConstructRoyalTombs(m, &settings);
    }
    parts[SceneMonumentCaesareum] =
        (const MonumentImagePart *)(const void *)m->caesareumObject.parts;
    parts[SceneMonumentLighthouse] = lighthouseParts;
    parts[SceneMonumentLibrary] =
        (const MonumentImagePart *)(const void *)m->libraryObject.parts;
    parts[SceneMonumentAbuSimbel] =
        (const MonumentImagePart *)(const void *)m->abuSimbelObject.parts;
    for (int32_t k = 0; k < SceneMonumentCount; ++k) {
        m->complexQuery[k] = (MonumentQueryContext){.surface = in->surface,
            .parts = parts[k], .libraries = libraries,
            .stageScripts = k == SceneMonumentCaesareum ? caesareumStageNames :
                k == SceneMonumentLighthouse ? lighthouseStageNames : NULL};
        m->complex[k] = (MonumentImageContext){.surface = in->surface, .parts = parts[k]};
        MonumentBindImageQuery(&m->complex[k], queries[k], &m->complexQuery[k]);
        rotated->monument[rotatedSlots[k]] = MonumentImageBinding(methods[k], &m->complex[k]);
    }

    m->sunTempleQuery = (MonumentQueryContext){.surface = in->surface,
        .parts = sunTempleParts, .libraries = libraries,
        .stageScripts = sunTempleStageScripts}; /* 0x00603228 */
    m->sunTemple = (MonumentImageContext){.surface = in->surface,
        .parts = sunTempleParts,
        .sunParts = (const SunTemplePartDefinition *)(const void *)
            &sunTempleParts[0].size}; /* 0x00601DE0 */
    MonumentBindImageQuery(&m->sunTemple, QuerySunTemple, &m->sunTempleQuery);
    RotatedBindSunTempleImage(rotated, &m->sunTemple);

    m->tileChain = (WalkerTileChainContext){in->walkers, in->walkerGrid};
    /* 0x005E2AD8 is projected in place by the startup 0x004DEE10 (0x00414228). */
    m->mausoleumProjection = (MausoleumProjectionContext){
        .initialParts = mausoleumParts, .projectedParts = mausoleumParts,
        .projectionScaleX = (uint32_t)in->viewport->tileHalfWidth,
        .projectionScaleY = (uint32_t)in->viewport->tileHalfHeight};
    MausoleumProjectionInitialize(&m->mausoleumProjection);
    m->mausoleum = (MausoleumImageContext){.surface = in->surface,
        .projection = &m->mausoleumProjection, .walkers = in->walkers,
        .slotWalkers = in->slotWalkers,
        .currentWalkerId = in->currentWalker, .libraries = libraries,
        .mausoleumSize = in->assets->mausoleumSize, /* 0x00E94E18 */
        .animationSet = in->assets->animationSet}; /* 0x00784CBC */
    MausoleumBindImageQuery(&m->mausoleum);
    MausoleumBindTileChains(&m->mausoleum, &m->tileChain);
    RotatedBindMausoleumImage(rotated, &m->mausoleum);

    m->tombRock = (MapRockVariantContext){.adjacent = in->surface->adjacent,
        .currentTile = in->surface->currentTile, .terrain = in->surface->map->terrain,
        .buildingIds = in->surface->buildingIds, .buildings = in->surface->buildings,
        .random = in->surface->random};
    {
        MonumentImageContext *images[4];
        RoyalTombImageContext *tombQueries[4];
        for (int32_t k = 0; k < 4; ++k) {
            m->tombQuery[k] = (RoyalTombImageContext){.surface = in->surface,
                .walkers = in->walkers, .lastPart = &tombLastPart[k], .idle = &m->tombIdle[k],
                .storedResources = in->tombsDelivered, .requiredResources = in->tombsRequired};
            m->tomb[k] = (MonumentImageContext){.surface = in->surface,
                .cityOverlay = in->overlay, .lastPart = &tombLastPart[k],
                .idle = &m->tombIdle[k], .rock = &m->tombRock};
            images[k] = &m->tomb[k];
            tombQueries[k] = &m->tombQuery[k];
            load->monumentImages[RotatedSmallTomb + k] = &m->tomb[k];
        }
        RotatedBindRoyalTombImages(rotated, images, tombQueries);
    }
    /* vtable +0x10: caesareum and library 0x004E5310, lighthouse 0x004E6620,
       Abu Simbel 0x00401440. */
    MonumentPlacementBindSurface(&m->site, in->surface, &in->surface->geometry->diamondXMin,
        &in->surface->geometry->diamondYMin); /* 0x00BCA2E8/0x00BCA2EC */
    for (int32_t k = 0; k < SceneMonumentCount; ++k)
        m->placement[k] = (MonumentPlacementObject){.parts = parts[k],
            .predicate = k == SceneMonumentLighthouse ? LighthouseTileIsFree :
                k == SceneMonumentAbuSimbel ? AbuSimbelTileIsFree :
                MonumentTileIsFree};
    m->virtuals = (MonumentVirtuals){m, RoadAccess, UpdateImages};
    m->place.buildings = in->surface->buildings;
    m->place.undo = in->surface->undo;
    m->place.surface = in->surface;
    m->place.currentPlayer = in->currentPlayer;
    m->place.gridStart = (const int32_t *)(const void *)&in->surface->map->origin;
    m->place.virtuals = &m->virtuals;
    m->sunTempleConstruction.buildings = in->surface->buildings;
    m->sunTempleConstruction.mapOrigin = m->place.gridStart;
    m->sunTempleConstruction.player = in->currentPlayer;
    m->sunTempleConstruction.sunParts = sunTempleParts; /* 0x00601DD8 */
    m->sunTempleConstruction.image = &m->sunTemple;
    m->sunTempleConstruction.undo = in->surface->undo;
    m->sunTempleConstruction.surface = in->surface;

    m->lighthouse = (LighthouseConstructionReceiver){
        .primaryDx = &lighthouseParts[0].dx, .primaryDy = &lighthouseParts[0].dy,
        .primarySize = &lighthouseParts[0].size, /* +0x4C/+0x50/+0x54 */
        .secondaryDx = &lighthouseParts[1].dx, .secondaryDy = &lighthouseParts[1].dy,
        .secondarySize = &lighthouseParts[1].size,
        .secondarySubtype = &lighthouseParts[1].kind, /* +0x80..+0x8C */
        .state = &m->lighthousePending, .userData = m, .updateMap = LighthouseUpdate};

    m->mausoleumPlace.buildings = in->surface->buildings;
    m->mausoleumPlace.projection = &m->mausoleumProjection;
    m->mausoleumPlace.images = &m->mausoleum;
    m->mausoleumPlace.undo = in->surface->undo;
    m->mausoleumPlace.currentPlayer = in->currentPlayer;
    m->mausoleumPlace.viewOrientation = in->surface->orientation;
    m->mausoleumPlace.previewRotation = in->mausoleumRotation;
    m->mausoleumPlace.gridStart = m->place.gridStart;

    load->sphinxStageNames = sphinxStageLibraryNames; /* 0x00601660 */
    load->sphinxFixedLibrary = sphinxFixedLibraryName; /* 0x005791B8 */
    m->tombConstruction.buildings = in->surface->buildings;
    m->tombConstruction.player = in->currentPlayer;
    m->tombConstruction.mapOrigin = m->place.gridStart;
    m->tombConstruction.undo = in->surface->undo;
    m->tombConstruction.surface = in->surface;
    m->tombConstruction.updateMap = TombUpdate;
    m->tombConstruction.user = m;

    load->sunTempleImages = &m->sunTemple;
    load->mausoleumImages = &m->mausoleum;
    for (int32_t k = 0; k < SceneMonumentCount; ++k)
        load->monumentImages[rotatedSlots[k]] = &m->complex[k];
}
