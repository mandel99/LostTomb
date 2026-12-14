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
#include "scenario/PlayerRecord.h"


typedef struct LifecycleWalker {
    uint8_t reserved[0xa];
    uint8_t type;
    uint8_t resource;
    uint8_t reserved2[0x18];
    int16_t destinationX;
    int16_t destinationY;
    uint8_t reserved3[0x22];
    int16_t crossX;
    int16_t crossY;
    uint8_t reserved4[0xb];
    uint8_t crossAxis;
    int16_t homeBuilding;
    int16_t immigrantHome;
    int16_t destinationBuilding;
    uint8_t reserved5[0xe];
    uint8_t routeSlot;
    uint8_t reserved6[0x5];
    int16_t cargo;
    uint8_t reserved7[0x1c];
    uint8_t formationSlot;
    uint8_t reserved8[0x89];
    int32_t boatSlot;
    uint8_t reserved9[0x3c];
    uint32_t crossShort;
    uint8_t reserved10[0x24];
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


typedef struct LifecycleRoute { /* 0x0077DE00, stride 0x6A */
    uint8_t reserved[0x54];
    int16_t traderActive;
    uint8_t reserved2[4];
    int16_t traderWalkers[3];
    uint8_t reserved3[0x6a - 0x60];
} LifecycleRoute;
_Static_assert(sizeof(LifecycleRoute) == 0x6a &&
    offsetof(LifecycleRoute, traderWalkers) == 0x5a, "native route layout");

typedef struct LifecycleFormation { /* 0x00BCB9C8, stride 0x90 */
    uint8_t inUse;
    uint8_t reserved[0x3f];
    int16_t walkerSlot40;
    uint8_t reserved2[0x84 - 0x42];
    int32_t mountedWalker;
    uint8_t reserved3[8];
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
    int16_t *wallValues;       /* 0x00A9CC1C */
    uint8_t *sprites;       /* 0x00ADC36C */
    uint8_t *canals;       /* 0x00AE8E7C */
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
    BuildingRecord *buildings;
    const int32_t *highestBuildingId;   /* 0x0078D790 */
    LifecycleWalker *walkers;
    const int32_t *currentWalkerId;      /* 0x00D056F8 */
    CityRecord *cities;          /* 0x00EA1870 */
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
