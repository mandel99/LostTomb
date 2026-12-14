#pragma once
#include <stdint.h>
#include "building/ConstructionLoad.h"
#include "map/RotatedBuildings.h"
#include "monuments/ImageQueries.h"
#include "monuments/MausoleumImages.h"
#include "monuments/ConstructionLive.h"
#include "monuments/MonumentObjects.h"
#include "monuments/MonumentPlacement.h"
#include "monuments/Placement.h"
#include "monuments/RoyalTombImages.h"
#include "monuments/LargeConstructionLive.h"
#include "runtime/CityView.h"
#include "scenario/SceneAssets.h"
#include "walker/TileChain.h"

/* Complex monument order of the image contexts below (the walker work and its
   monument job objects use the same order). */
enum {
    SceneMonumentCaesareum,
    SceneMonumentLighthouse,
    SceneMonumentLibrary,
    SceneMonumentAbuSimbel,
    SceneMonumentCount
};

/* The monument objects' part records and image methods that the construction
   loader 0x00470990, the rotated-building refresh 0x0046D840 and the walker
   work share. The native keeps them in the static monument objects. */
typedef struct SceneMonumentImages {
    CaesareumObject caesareumObject;  /* 0x006FD368 */
    LibraryObject libraryObject;      /* 0x006FD5D8 */
    AbuSimbelObject abuSimbelObject; /* 0x006DE650 */
    MonumentQueryContext sunTempleQuery;
    MonumentQueryContext complexQuery[SceneMonumentCount];
    MonumentImageContext sunTemple; /* 0x00541920 */
    MonumentImageContext complex[SceneMonumentCount];
    MausoleumProjectionContext mausoleumProjection;
    MausoleumImageContext mausoleum; /* 0x004DFBB0, 0x004DFD90 */
    WalkerTileChainContext tileChain;
    /* Small, medium, large and grand royal tombs (0x005468D0). */
    uint32_t tombIdle[4]; /* +0x54 of the tomb objects 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188 */
    RoyalTombImageContext tombQuery[4];
    MapRockVariantContext tombRock;
    MonumentImageContext tomb[4];
    /* Placement through the commit 0x004728A0 and the loader's place members:
       each object's vtable +0x10 site predicate, +0x18 image update and +0x20
       road access tile. The construction host supplies the allocation. */
    MonumentPlacementContext site;
    MonumentPlacementObject placement[SceneMonumentCount];
    MonumentVirtuals virtuals;
    MonumentObjectPlaceContext place;
    MonumentConstructionLive sunTempleConstruction;
    /* Lighthouse object 0x006DE548: parts at +0x4C (lighthouseParts)
       and the pending word +0x08 its place member clears. */
    int32_t lighthousePending;
    LighthouseConstructionReceiver lighthouse;
    MausoleumPlacementContext mausoleumPlace;
    /* The royal tomb objects 0x006F9320 (small), 0x006F5648 (medium),
       0x006DE9E0 (large) and 0x006E9188 (grand) in their native layouts,
       built by 0x005430E0/0x005567D0/0x0054FEF0/0x005480E0. */
    uint32_t tombSmallObject[0x4048 / 4];
    uint32_t tombMediumObject[0x3cd4 / 4];
    uint32_t tombLargeObject[0xa7a4 / 4];
    uint32_t tombGrandObject[0xc4bc / 4];
    uint8_t *tombObject[4];
    ProjectionRecord *tombParts[4];
    MonumentPlacementObject tombPlacement[4];
    LargeConstructionContext tombConstruction;
} SceneMonumentImages;

typedef struct SceneMonumentImageInputs {
    MapSurfaceContext *surface;
    const SceneMonumentAssets *assets;
    WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
    int16_t *walkerGrid;                 /* 0x00B350DC */
    int16_t *slotWalkers;                /* native slot walker WORDs */
    const int32_t *currentWalker;        /* 0x00D056F8 */
    const int32_t *overlay;               /* current overlay */
    const int32_t *tombsDelivered;       /* 0x00784E78 */
    const int32_t *tombsRequired;        /* 0x00784DE8 */
    const uint32_t *currentPlayer;       /* 0x00EAAC28 */
    const CityViewportGeometry *viewport; /* 0x0070E44C/0x0070E45C */
    const uint32_t *mausoleumRotation;   /* 0x00702798, carried mausoleum record */
} SceneMonumentImageInputs;

/* Constructs the caesareum, library and Abu Simbel objects through their C
   constructors, binds every image query and publishes the contexts to the
   construction loader and the rotated-building operations. Bound again after
   every read, because the surface's grid pointers follow the loaded scene. */
void SceneBindMonumentImages(SceneMonumentImages *m,
    const SceneMonumentImageInputs *in, ConstructionLoadContext *load,
    RotatedBuildingOperations *rotated);

/* Allocation and support owners of the place members (the construction host
   binds them once; the scene rebinds everything else per read). */
void SceneBindMonumentConstruction(SceneMonumentImages *m,
    BuildingAllocationContext *allocation, ConstructionSupportContext *support);

/* Loader members 0x005417B0, 0x0040DA90, 0x00417180 and 0x004015A0. */
void SceneSunTempleCreate(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building);
void SceneLibraryPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
void SceneCaesareumPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
void SceneLighthousePlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview); /* 0x004E6840 */
void SceneMausoleumPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t mode); /* 0x004DF9D0 */
/* Royal tomb place members 0x00545C30/0x00559130/0x00556480/0x0054FBA0
   (kind 0 small, 1 medium, 2 large, 3 grand). */
void SceneRoyalTombPlace(SceneMonumentImages *m, int32_t kind, int32_t x,
    int32_t y, int32_t building, uint8_t skip);
extern const int32_t sceneRoyalTombPartCounts[4];
void SceneAbuSimbelPlace(SceneMonumentImages *m, int32_t x, int32_t y,
    int32_t building, uint8_t preview);
/* Object +0x0C progress (vtable +0x0C, 0x004E52D0) of the complex monuments. */
int32_t SceneMonumentNoProgress(void *object, int32_t building, int32_t mode);
