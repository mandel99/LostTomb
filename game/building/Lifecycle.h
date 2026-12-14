#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/Allocation.h"
#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "runtime/RandomGenerator.h"
#include "runtime/SoundEffectRequest.h"
#include "scenario/TutorialComplete.h"
#include "ui/CityMessagePublish.h"
#include "walker/Create.h"
#include "core/RingQueue.h"
#include "map/BuildingTiles.h"
#include "map/FerryRouting.h"
#include "map/NativeLeafQueries.h"
#include "map/SurfaceQueries.h"
#include "map/SurfaceTiles.h"
#include "map/RoadAccess.h"
#include "monuments/TileRemoval.h"
#include "population/HouseConsumption.h"
#include "scenario/SceneAssets.h"
#include "scenario/SceneRouting.h"
#include "simulation/IndustryQueries.h"
#include "ui/CityUndoLive.h"
#include "walker/RecordQueries.h"
#include "walker/TileChain.h"

/* Typed views of native records (generated from verified instruction offsets). */
typedef struct LifecycleBuilding {
    uint8_t state;
    uint8_t reserved001[0x2];
    uint8_t size;
    uint8_t reserved004[0x1];
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved00a[0x2];
    int32_t gridOffset;
    int16_t type;
    int16_t subtype;
    uint8_t reserved014[0x8];
    int16_t housePopulation;
    uint8_t reserved01e[0x2];
    int16_t distanceFromEntry;
    uint8_t reserved022[0x8];
    int16_t walkerId;
    int16_t walkerId2;
    int16_t immigrantWalkerId;
    int16_t walkerId4;
    uint8_t reserved032[0x3];
    uint8_t hasWaterAccess;
    uint8_t reserved036[0x2];
    int16_t monumentLink;
    int16_t nextPart;
    int16_t stock;
    uint8_t reserved03e[0x1];
    uint8_t hasWellAccess;
    uint8_t reserved040[0x3];
    uint8_t native43;
    uint8_t hasRoadAccess;
    uint8_t reserved045[0x1];
    int16_t damageRisk;
    int16_t fireRisk;
    uint16_t ruinTimer;
    uint8_t fireProof;
    uint8_t ruinSeed;
    uint8_t reserved04e[0x2];
    int16_t formationId;
    uint8_t reserved052[0x25];
    uint8_t hasFountain;
    uint8_t reserved078[0xc];
    uint8_t reserved084[0x1a];
    int16_t supply9e[3];
    uint8_t reserved0a4[0x2];
    uint8_t recruitCount;
    uint8_t reserved0a7[0x3];
    uint8_t orientation;
    uint8_t reserved0ab[0x3];
    int16_t workerSlots[3];
    int16_t runtimeValueB4; /* boat or farm laborer id */
    int16_t walkerIdB6;
    uint8_t reserved0b8[0x5];
    uint8_t fireOrigin;
    uint8_t reserved0be[0x3];
    uint8_t storageSlot;
    uint8_t reserved0c2[0x2];
    int32_t linkedFerry;
    uint8_t reserved0c8[0x2];
    uint8_t ferrySlot;
    uint8_t dockQueueId;
    int16_t secondStock;
    int16_t secondResource;
    uint8_t reserved0d0[0x34];
    int16_t cartsPending;
    int16_t cartsMatching;
} LifecycleBuilding;
_Static_assert(sizeof(LifecycleBuilding) == 0x108 &&
    offsetof(LifecycleBuilding, state) == 0x0 &&
    offsetof(LifecycleBuilding, size) == 0x3 &&
    offsetof(LifecycleBuilding, houseSize) == 0x5 &&
    offsetof(LifecycleBuilding, x) == 0x6 &&
    offsetof(LifecycleBuilding, y) == 0x8 &&
    offsetof(LifecycleBuilding, gridOffset) == 0xc &&
    offsetof(LifecycleBuilding, type) == 0x10 &&
    offsetof(LifecycleBuilding, subtype) == 0x12 &&
    offsetof(LifecycleBuilding, housePopulation) == 0x1c &&
    offsetof(LifecycleBuilding, distanceFromEntry) == 0x20 &&
    offsetof(LifecycleBuilding, walkerId) == 0x2a &&
    offsetof(LifecycleBuilding, walkerId2) == 0x2c &&
    offsetof(LifecycleBuilding, immigrantWalkerId) == 0x2e &&
    offsetof(LifecycleBuilding, walkerId4) == 0x30 &&
    offsetof(LifecycleBuilding, hasWaterAccess) == 0x35 &&
    offsetof(LifecycleBuilding, monumentLink) == 0x38 &&
    offsetof(LifecycleBuilding, nextPart) == 0x3a &&
    offsetof(LifecycleBuilding, stock) == 0x3c &&
    offsetof(LifecycleBuilding, hasWellAccess) == 0x3f &&
    offsetof(LifecycleBuilding, native43) == 0x43 &&
    offsetof(LifecycleBuilding, hasRoadAccess) == 0x44 &&
    offsetof(LifecycleBuilding, damageRisk) == 0x46 &&
    offsetof(LifecycleBuilding, fireRisk) == 0x48 &&
    offsetof(LifecycleBuilding, ruinTimer) == 0x4a &&
    offsetof(LifecycleBuilding, fireProof) == 0x4c &&
    offsetof(LifecycleBuilding, ruinSeed) == 0x4d &&
    offsetof(LifecycleBuilding, formationId) == 0x50 &&
    offsetof(LifecycleBuilding, hasFountain) == 0x77 &&
    offsetof(LifecycleBuilding, runtimeValueB4) == 0xb4 &&
    offsetof(LifecycleBuilding, supply9e) == 0x9e &&
    offsetof(LifecycleBuilding, recruitCount) == 0xa6 &&
    offsetof(LifecycleBuilding, orientation) == 0xaa &&
    offsetof(LifecycleBuilding, workerSlots) == 0xae &&
    offsetof(LifecycleBuilding, walkerIdB6) == 0xb6 &&
    offsetof(LifecycleBuilding, fireOrigin) == 0xbd &&
    offsetof(LifecycleBuilding, storageSlot) == 0xc1 &&
    offsetof(LifecycleBuilding, linkedFerry) == 0xc4 &&
    offsetof(LifecycleBuilding, ferrySlot) == 0xca &&
    offsetof(LifecycleBuilding, dockQueueId) == 0xcb &&
    offsetof(LifecycleBuilding, secondStock) == 0xcc &&
    offsetof(LifecycleBuilding, secondResource) == 0xce &&
    offsetof(LifecycleBuilding, cartsPending) == 0x104 &&
    offsetof(LifecycleBuilding, cartsMatching) == 0x106,
    "native PharaohLifecycleBuilding layout");

typedef struct LifecycleWalker {
    uint8_t reserved000[0xa];
    uint8_t type;
    uint8_t resource;
    uint8_t reserved00c[0x18];
    int16_t destinationX;
    int16_t destinationY;
    uint8_t reserved028[0x22];
    int16_t crossX;
    int16_t crossY;
    uint8_t reserved04e[0xb];
    uint8_t crossAxis;
    int16_t homeBuilding;
    int16_t immigrantHome;
    int16_t destinationBuilding;
    uint8_t reserved060[0xe];
    uint8_t routeSlot;
    uint8_t reserved06f[0x5];
    int16_t cargo;
    uint8_t reserved076[0x1c];
    uint8_t formationSlot;
    uint8_t reserved093[0x89];
    int32_t boatSlot;
    uint8_t reserved120[0x3c];
    uint32_t crossShort;
    uint8_t reserved160[0x24];
} LifecycleWalker;
_Static_assert(sizeof(LifecycleWalker) == 0x184 &&
    offsetof(LifecycleWalker, type) == 0xa &&
    offsetof(LifecycleWalker, resource) == 0xb &&
    offsetof(LifecycleWalker, destinationX) == 0x24 &&
    offsetof(LifecycleWalker, destinationY) == 0x26 &&
    offsetof(LifecycleWalker, crossX) == 0x4a &&
    offsetof(LifecycleWalker, crossY) == 0x4c &&
    offsetof(LifecycleWalker, crossAxis) == 0x59 &&
    offsetof(LifecycleWalker, homeBuilding) == 0x5a &&
    offsetof(LifecycleWalker, immigrantHome) == 0x5c &&
    offsetof(LifecycleWalker, destinationBuilding) == 0x5e &&
    offsetof(LifecycleWalker, routeSlot) == 0x6e &&
    offsetof(LifecycleWalker, cargo) == 0x74 &&
    offsetof(LifecycleWalker, formationSlot) == 0x92 &&
    offsetof(LifecycleWalker, boatSlot) == 0x11c &&
    offsetof(LifecycleWalker, crossShort) == 0x15c,
    "native PharaohLifecycleWalker layout");

typedef struct LifecycleCity {
    uint8_t reserved000[0x24];
    int32_t population;
    uint8_t reserved028[0x259c];
    int16_t peopleAtAge[100];
    uint8_t reserved268c[0x58];
    int32_t homelessRemoved;
    uint8_t reserved26e8[0xa0];
    int16_t palaceX;
    int16_t palaceY;
    int32_t palaceGridOffset;
    uint8_t reserved2790[0x14d4];
    int32_t workshopStock[27];
    uint8_t reserved3cd0[0x34];
    int32_t workshopSpace[27];
    uint8_t reserved3d70[0x5ca];
    int16_t sphinxStage;
    uint8_t reserved433c[0xd8];
    int32_t fireRiskTotal4414;
    int32_t damageRiskTotal4418;
    uint8_t reserved441c[0x5c];
    int16_t templeComplexEnabled;
    uint8_t reserved447a[0xc];
    int16_t palacePlaced;
    uint8_t reserved4488[0x2];
    int16_t templeComplexUpgrades;
    uint8_t reserved448c[0x18];
    int16_t mansionX;
    int16_t mansionY;
    int32_t mansionGrid;
    uint8_t reserved44ac[0x4];
    int32_t mansionId;
    uint8_t reserved44b4[0x140];
    int16_t senateX;
    int16_t senateY;
    int32_t senateGrid;
    uint8_t reserved45fc[0x4];
    int32_t senateId;
    uint8_t reserved4604[0x90];
    int32_t rescuedCount;
    uint8_t reserved4698[0x4];
    int32_t highestPopulation;
    uint8_t reserved46a0[0x8c];
    int32_t palaceId;
    int32_t monumentState[3];
    int32_t monumentIds[3];
    uint8_t reserved4748[0x58];
    int32_t festivalSquareX;
    int32_t festivalSquareY;
    uint8_t reserved47a8[0x6c];
    int16_t festivalSquarePlaced;
    uint8_t reserved4816[0x16a];
    int32_t priestsOut;
    uint8_t reserved4984[0x18];
    int32_t dockId;
    int32_t boatsOut;
    uint8_t reserved49a4[0x2c];
    int32_t shipyardId;
    int32_t sphinxStageBeforeDelete;
} LifecycleCity;
_Static_assert(sizeof(LifecycleCity) == 0x49d8 &&
    offsetof(LifecycleCity, population) == 0x24 &&
    offsetof(LifecycleCity, peopleAtAge) == 0x25c4 &&
    offsetof(LifecycleCity, homelessRemoved) == 0x26e4 &&
    offsetof(LifecycleCity, palaceX) == 0x2788 &&
    offsetof(LifecycleCity, palaceY) == 0x278a &&
    offsetof(LifecycleCity, palaceGridOffset) == 0x278c &&
    offsetof(LifecycleCity, workshopStock) == 0x3c64 &&
    offsetof(LifecycleCity, workshopSpace) == 0x3d04 &&
    offsetof(LifecycleCity, sphinxStage) == 0x433a &&
    offsetof(LifecycleCity, fireRiskTotal4414) == 0x4414 &&
    offsetof(LifecycleCity, damageRiskTotal4418) == 0x4418 &&
    offsetof(LifecycleCity, templeComplexEnabled) == 0x4478 &&
    offsetof(LifecycleCity, palacePlaced) == 0x4486 &&
    offsetof(LifecycleCity, templeComplexUpgrades) == 0x448a &&
    offsetof(LifecycleCity, mansionX) == 0x44a4 &&
    offsetof(LifecycleCity, mansionY) == 0x44a6 &&
    offsetof(LifecycleCity, mansionGrid) == 0x44a8 &&
    offsetof(LifecycleCity, mansionId) == 0x44b0 &&
    offsetof(LifecycleCity, senateX) == 0x45f4 &&
    offsetof(LifecycleCity, senateY) == 0x45f6 &&
    offsetof(LifecycleCity, senateGrid) == 0x45f8 &&
    offsetof(LifecycleCity, senateId) == 0x4600 &&
    offsetof(LifecycleCity, rescuedCount) == 0x4694 &&
    offsetof(LifecycleCity, highestPopulation) == 0x469c &&
    offsetof(LifecycleCity, palaceId) == 0x472c &&
    offsetof(LifecycleCity, monumentState) == 0x4730 &&
    offsetof(LifecycleCity, monumentIds) == 0x473c &&
    offsetof(LifecycleCity, festivalSquareX) == 0x47a0 &&
    offsetof(LifecycleCity, festivalSquareY) == 0x47a4 &&
    offsetof(LifecycleCity, festivalSquarePlaced) == 0x4814 &&
    offsetof(LifecycleCity, priestsOut) == 0x4980 &&
    offsetof(LifecycleCity, dockId) == 0x499c &&
    offsetof(LifecycleCity, boatsOut) == 0x49a0 &&
    offsetof(LifecycleCity, shipyardId) == 0x49d0 &&
    offsetof(LifecycleCity, sphinxStageBeforeDelete) == 0x49d4,
    "native PharaohLifecycleCity layout");

typedef struct LifecycleRoute { /* 0x0077DE00, stride 0x6A */
    uint8_t reserved00[0x54];
    int16_t traderActive;
    uint8_t reserved56[4];
    int16_t traderWalkers[3];
    uint8_t reserved60[0x6a - 0x60];
} LifecycleRoute;
_Static_assert(sizeof(LifecycleRoute) == 0x6a &&
    offsetof(LifecycleRoute, traderWalkers) == 0x5a, "native route layout");

typedef struct LifecycleFormation { /* 0x00BCB9C8, stride 0x90 */
    uint8_t inUse;
    uint8_t reserved01[0x3f];
    int16_t walkerSlot40;
    uint8_t reserved42[0x84 - 0x42];
    int32_t mountedWalker;
    uint8_t reserved88[8];
} LifecycleFormation;
_Static_assert(sizeof(LifecycleFormation) == 0x90 &&
    offsetof(LifecycleFormation, walkerSlot40) == 0x40 &&
    offsetof(LifecycleFormation, mountedWalker) == 0x84, "native formation layout");

typedef struct LifecycleSlot2c { uint8_t active; uint8_t reserved[0x2b]; } LifecycleSlot2c;
typedef struct LifecycleSlotC4 { uint8_t active; uint8_t reserved[0xc3]; } LifecycleSlotC4;
typedef struct LifecycleSlotE0 { int32_t active; uint8_t reserved[0xdc]; } LifecycleSlotE0;

/* One 13x13 footprint mask cell of the 0x005DF9B0 table (stride 20). */
typedef struct LifecycleMaskCell { int32_t used; uint8_t reserved[16]; } LifecycleMaskCell;

typedef struct LifecycleGrids {
    uint32_t *terrain;          /* 0x00AF598C */
    int16_t *buildingIds;      /* 0x00B4E6FC */
    uint8_t *footprint;         /* 0x00B285CC */
    uint8_t *edge;              /* 0x00B67D1C */
    uint32_t *images;           /* 0x00B7482C */
    uint8_t *buildingTypes;    /* 0x00A9010C */
    int16_t *gridA9cc1c;       /* 0x00A9CC1C */
    uint8_t *gridAdc36c;       /* 0x00ADC36C */
    uint8_t *gridAe8e7c;       /* 0x00AE8E7C */
    const uint8_t *random;      /* 0x00ACF85C */
    const int32_t *gridStart;  /* 0x00BCA2D8 */
    const uint32_t *landImageBase; /* 0x00F56B54 */
    const int32_t (*cornerOffsets)[2]; /* 0x005E00CC, by orientation / 2 */
    const LifecycleMaskCell *mask; /* 0x005DF9B0, 13x13 */
} LifecycleGrids;

typedef void (*HouseEvolveFunction)(void *userData);

typedef struct LifecyclePartRect { int32_t size, offsetA, offsetB, reserved; } LifecyclePartRect;
typedef struct LifecycleTileRow { int32_t offsets[6][2]; } LifecycleTileRow;
typedef struct LifecycleDustOffset { int16_t dx, reserved2, dy, reserved6; } LifecycleDustOffset;
typedef struct LifecycleDustFlag { uint8_t direction, reserved[3]; } LifecycleDustFlag;

/* The part records 0x004525F0 reaches through the monument objects' +0x54. */
typedef struct LifecycleMonumentParts {
    const MonumentPartDesc *library;    /* 0x006FD62C */
    const MonumentPartDesc *abuSimbel; /* 0x006DE6A4 */
    const MonumentPartDesc *caesareum;  /* 0x006FD3BC */
    const MonumentPartDesc *lighthouse; /* 0x006DE59C */
} LifecycleMonumentParts;

typedef struct LifecycleContext {
    LifecycleBuilding *buildings;
    const int32_t *highestBuildingId;   /* 0x0078D790 */
    LifecycleWalker *walkers;
    const int32_t *currentWalkerId;      /* 0x00D056F8 */
    LifecycleCity *cities;          /* 0x00EA1870 */
    const uint32_t *currentPlayer;
    LifecycleFormation *formations; /* 0x00BCB9C8 */
    int32_t *legionCount, *lastLegionId; /* 0x00BCB9B4, 0x00BCB9B8 */
    int32_t *kind13Count;                /* current player record + 4698h */
    DynamicQueueSlot *dockQueues; /* 0x009783A4 */
    LifecycleRoute *routes;         /* 0x0077DE00 */
    LifecycleSlot2c *boatSlots;  /* 0x009784D8 */
    LifecycleSlotC4 *storageSlots; /* 0x007900C0 */
    LifecycleSlotE0 *ferrySlots; /* 0x00EAAF68 */
    const IndustryQueryContext *industry;
    int16_t *slotWalkers;
    WalkerTileChainContext *tileChain;
    BuildingRepairQueueEntry *repairQueue; /* 0x009783C0 */
    const SceneMonumentAssets *monumentAssets;
    MapSurfaceContext *surface;
    FerryContext *ferry;
    const CityUndoLiveContext *undo;
    MapBuildingTilesContext *tiles;
    MonumentTileContext *monumentTiles;
    const LifecycleMonumentParts *monumentParts;
    SceneRouting *routing;
    RoadAccessContext *roadAccess;
    const MapTerrainView *terrain;
    const NativeMapLeafContext *mapLeaf;
    const HouseConsumptionContext *consumption;
    LifecycleGrids grids;
    const uint32_t *randomPool;          /* 0x00D3B1C8 */
    const int32_t *randomPoolIndex;     /* 0x00D3B1C4 */
    /* Native globals. */
    int32_t *dockCount;            /* 0x00BCB9B0 */
    int32_t *obeliskState;         /* 0x00775678 */
    const int32_t *buildingTool;   /* 0x00BC9690 */
    int32_t *buildingToolPending; /* 0x00BC9694 */
    uint8_t *floodRevalidation;    /* 0x00BCA30C */
    const uint32_t *placementCursor; /* 0x00BC9728 */
    uint32_t *undoCursor;          /* 0x00BC9684 */
    int32_t *undoTicks;            /* 0x00BC9688 */
    int32_t *undoReady;            /* 0x00BC968C */
    uint8_t *redrawRequested;      /* 0x00E38DCA */
    int16_t *wellList;             /* 0x0078D9A8 */
    int32_t *wellCount;            /* 0x0078D7F0 */
    int32_t *wellIndex;            /* 0x0078D7F4 */
    /* House tick 0x004528B0. */
    int32_t *houseCursor;          /* 0x0078D838 */
    int32_t *houseTickScratch;    /* 0x0078D7E4 */
    int32_t *routingDirty;         /* 0x0078D588 */
    const int32_t *gameDay;              /* 0x0078D7C4 */
    const HouseEvolveFunction *evolveByType; /* 0x005DA3D4, indexed by type */
    void *evolveUserData;
    HouseExpansionRecord *expansion; /* 0x007999D8, the building records */
    int32_t gridWidth, gridHeight, gridBorder; /* 0x00BCA2D0, 0x00BCA2D4, 0x00BCA2DC */
    uint32_t *repairAttempts, *repairFailures; /* 0x0078D5C4, 0x0078D5C0 */
    /* Fire, collapse and rubble (0x00468B70 branch). */
    BuildingAllocationContext *allocation;
    const RandomGeneratorContext *random;
    const BuildingModelRecord *models; /* 0x00705EA4 */
    SoundEffectRequestState *sound;
    const SoundEffectRequestOperations *soundOperations;
    const TutorialCompletionContext *tutorial;
    const CityMessagePublishContext *messages;
    WalkerCreateContext *walkerCreate;
    const int32_t *viewOrientation;          /* 0x00BCA2E0 */
    const int32_t (*complexParts)[4];        /* 0x005DF78C, per orientation */
    const LifecyclePartRect *partRects; /* 0x005DF814 */
    const int32_t (*squareOffsets)[2];       /* 0x005CCD10, (dx, dy) */
    const LifecycleTileRow *tileRows; /* 0x005CC8C0 */
    const int32_t *mapWidth, *mapHeight;    /* 0x00BCA2D0, 0x00BCA2D4 */
    int32_t *tilesOutOfRange;              /* 0x00BC9734 */
    const uint32_t *rubbleImageBase;        /* 0x00F56C5C */
    const uint32_t *houseRubbleImageBase;  /* 0x00F56C54 */
    const uint32_t *clearedImageBase;       /* 0x00F56C4C */
    const int32_t *neighbourOffsets;         /* 0x005F80FC, 8 directions */
    const int32_t *spreadDirection;          /* 0x0078D808 */
    int16_t *burningList;          /* 0x0078DD90 */
    int32_t *burningCount, *burningTotal, *burningScratch; /* 0x0078D7FC, 0x0078D804, 0x0078D800 */
    const int32_t *dustCenter;               /* 0x005DC5FC, by size */
    const int32_t *dustPixel;                /* 0x005DC614, by size */
    const LifecycleDustOffset *dustOffsets; /* 0x005DC62C */
    const LifecycleDustFlag *dustFlags;     /* 0x005DC6AC */
    const int32_t *housesFrozen;             /* 0x00978D70 */
    const uint8_t *difficulty;                /* 0x00784CB0 */
    const int32_t *gameTick;                 /* 0x00E92E0C */
    int32_t *lastFireMessageTick, *lastCollapseMessageTick, *messageFlag; /* 0x00E950F0, 0x00E950EC, 0x00E950E0 */
    int32_t *fireMessageCooldown, *collapseMessageCooldown; /* 0x00E95128, 0x00E9512C */
    int32_t *fireCount, *collapseCount;     /* 0x00E95178, 0x00E9517C */
} LifecycleContext;

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t DynamicQueueRemoveValue(DynamicQueueHeader *queue, int32_t value); /* 0x004F6950 */
uint8_t WalkerLeaveDockQueue(LifecycleContext *c, int32_t walkerId);       /* 0x004A43A0 */
void WalkerDelete(LifecycleContext *c, int32_t walkerId);                    /* 0x004B4980 */
void MonumentUnlink(LifecycleContext *c, int32_t buildingId);                /* 0x004F4AE0 */
void MonumentUnlinkThunk(LifecycleContext *c, int32_t buildingId);          /* 0x004E5830 */
void FormationClear(LifecycleContext *c, int32_t formationId);               /* 0x004B82E0 */
void MonumentAreaClear(LifecycleContext *c, int32_t buildingId);            /* 0x004C0920 */
void BuildingReleaseLinks(LifecycleContext *c, int32_t buildingId);         /* 0x0046AC50 */
void BuildingDelete(LifecycleContext *c, int32_t buildingId);                /* 0x0046AC10 */
void CityPopulationRemovePeople(LifecycleContext *c, int32_t player, int32_t people); /* 0x004E9170 */
void BuildingUpdateLifecycle(LifecycleContext *c);                            /* 0x004525F0 */
void HouseTickEvolve(LifecycleContext *c);                                    /* 0x004528B0 */
void CityUpdateWaterAccess(LifecycleContext *c);                             /* 0x00455430 */
void CityWorkshopStockUpdate(LifecycleContext *c);                           /* 0x0045E6C0 */
void CityWorkshopStockRebuild(LifecycleContext *c, int32_t player);          /* 0x0045E6E0 */
void MapClearBuildingRect(LifecycleContext *c, int32_t buildingId,
    int32_t x, int32_t y, int32_t width, int32_t height);                                     /* 0x0047C2B0 */
void BuildingComplexToRubble(LifecycleContext *c, int32_t buildingId);      /* 0x004C04A0 */
void BuildingComplexClearParts(LifecycleContext *c, int32_t buildingId);    /* 0x004C03D0 */
void BuildingDestroyByFire(LifecycleContext *c, int32_t buildingId, uint8_t origin); /* 0x0046D100 */
void BuildingDestroyLinkedParts(LifecycleContext *c, int32_t buildingId, int32_t burn); /* 0x004695D0 */
void BuildingBurnComplex(LifecycleContext *c, int32_t buildingId);           /* 0x00468B20 */
void BuildingSpawnDust(LifecycleContext *c, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
void BuildingUpdateRisks(LifecycleContext *c);                          /* 0x00468B70 */
void FireManagerProcessBurningBuildings(LifecycleContext *c);                            /* 0x00469730 */
