#pragma once

#include "building/TypeQueries.h"
#include "commerce/StorageQueries.h"
#include "commerce/StorageWithdraw.h"
#include "building/Allocation.h"
#include "building/ConstructionSupport.h"
#include "map/FarmTiles.h"
#include "monuments/MausoleumImages.h"
#include "building/ConstructionCommit.h"
#include "editor/TerrainKinds.h"
#include "map/RouteTilePlacement.h"
#include "map/FerryRouting.h"

/* Complete logical AL result of native45B230. Uses the actual264-byte
   building pool and196-byte storage policy pool, including slot0. Resource
   is a native index0..35. No new bounds/clamps or live-register inputs. */
uint8_t CityUndoStorageLimitExceeded(
    const BuildingTypeRecord *buildings,
    const BuildingStorageRecord *storages,
    int32_t building, int32_t amount, int32_t resource);

typedef struct CityUndoStorageContext {
    BuildingTypeRecord *buildings;           /* 0x007999D8 */
    const BuildingStorageRecord *storages;   /* 0x007900B8 */
    const int32_t *highestBuildingId;             /* 0x0078D790 */
    const uint32_t *currentPlayer;                 /* 0x00EAAC28 */
    StorageWithdrawContext *stock; /* Same buildings/counters/images. */
} CityUndoStorageContext;

int32_t CityUndoStorageDeliver(const CityUndoStorageContext *,
    uint32_t player, int32_t building, int32_t resource, int32_t amount); /*45B2A0*/
int32_t CityUndoStoreAnywhere(const CityUndoStorageContext *,
    int32_t resource, int32_t requested, uint8_t countOnly); /*45AFE0*/

typedef struct CityUndoMaintenanceContext {
    ConstructionSupportContext *support;
    BuildingAllocationContext *allocation;
    const int32_t *highestBuildingId; /* 0x0078D790, signed DWORD */
} CityUndoMaintenanceContext;

void CityUndoStorageResetLinks(
    const CityUndoMaintenanceContext *); /*46B320*/
void CityUndoFerryResetLinks(
    const CityUndoMaintenanceContext *); /*46F030*/
void CityUndoRepairResetLinks(
    const CityUndoMaintenanceContext *); /*46A320*/
void CityUndoRestoreHouses(BuildingAllocationContext *,
    MapBuildingTilesContext *); /*485890*/
void CityUndoPlaceFarm(const FarmTileDrawContext *,
    int32_t building, uint8_t extra); /*488E60, logical extra is BYTE*/
void CityUndoMausoleumImages(MausoleumImageContext *,
    int32_t building); /*4E0C80*/

typedef struct CityUndoPlayerExtras {
    /* Each member is the native global plus player * 0x49D8. */
    int32_t *festivalX;            /* 0x00EA6010 */
    int32_t *festivalY;            /* 0x00EA6014 */
    uint32_t *recruiterPlaced;     /* 0x00EA5D20 */
    const int16_t *sphinxStageBeforeDelete; /* 0x00EA6244, WORD */
    uint16_t *templeComplexUpgrades; /* 0x00EA5CFA, WORD */
    uint32_t *templeGodBonus;     /* 0x00EA6200 */
} CityUndoPlayerExtras;

typedef struct CityUndoFormation {
    uint8_t state, faction, legionId, isAtFort;
    int16_t walkerType, buildingId;
    uint8_t reserved08[0x42 - 8], isLegion;
    uint8_t reserved43[0x90 - 0x43];
} CityUndoFormation;

typedef struct CityUndoState {
    const uint32_t *ready;          /* 0x00BC968C */
    uint32_t *available;            /* 0x00BC9694 */
    uint32_t *cost;                 /* 0x00BC9684 */
    uint32_t *count;                /* 0x00BC95F0 */
    const int32_t *savedTool;      /* 0x00BC9690 */
    const uint32_t *resources;      /* 0x00BC95F4, 36 entries */
    const int16_t *buildingIds;    /* 0x00BA746C, 525 entries */
    const BuildingTypeRecord *buildingBackup; /* 0x00BA7888, 525 records */
} CityUndoState;

enum { CityUndoGridCells = 51984 };
typedef struct CityUndoMaps {
    uint32_t *terrain;              /* 0x00AF598C */
    uint32_t *images;               /* 0x00B7482C */
    uint8_t *canals;                /* 0x00AE8E7C */
    uint8_t *bitfields;             /* 0x00B285CC */
    uint8_t *sprites;               /* 0x00ADC36C */
    uint8_t *edges;                 /* 0x00B67D1C */
    const uint32_t *savedTerrain;  /* 0x009DE62C */
    const uint32_t *savedImages;   /* 0x00A1126C */
    const uint8_t *savedCanals;    /* 0x009D1B1C */
    const uint8_t *savedBitfields; /* 0x009B84FC */
    const uint8_t *savedSprites;   /* 0x009C500C */
    const uint8_t *savedEdges;     /* 0x009AB9EC */
    /* All layers hold 51984 cells. */
} CityUndoMaps;

typedef struct CityUndoLiveContext {
    const CityUndoState *state;
    const CityUndoMaps *maps;
    const CityUndoStorageContext *storage;
    const CityUndoMaintenanceContext *maintenance;
    ConstructionLoadContext *load;
    const ConstructionCommitContext *commit;
    ConstructionSupportContext *support;
    const FarmTileDrawContext *farms;
    MausoleumImageContext *mausoleum;
    const CityUndoPlayerExtras *playerExtras; /* one real view per player */
    const CityUndoFormation *formations; /* 0x00BCB9C8, 50 records */
    const ConstructionSavedLegion *finishedLegions; /* 0x006FDCBC, 3 records */
    ConstructionSavedLegion *startedLegions; /* 0x006FDCE4, 3 records */
    const RouteTilePlacementContext *roads;
    EditorTerrainKindState *terrainKind;
    FerryContext *ferry;
    const PyramidDemolitionContext *pyramid;
    MapBuildingUndo *capture; /* actual485100 undo snapshot/IDs */
    uint32_t *pavedRefreshPending; /* 0x0077567C */
    uint8_t *redraw; /* 0x00E38DCA */
} CityUndoLiveContext;

void CityUndoVenueRemove(const CityUndoLiveContext *,
    int32_t building, int32_t kind); /*43FD00*/
void CityUndoGatehouseRemove(const CityUndoLiveContext *,
    int32_t building); /*4BFEE0*/
void CityUndoRestoreBuilding(const CityUndoLiveContext *,
    int32_t building); /*4858E0*/
void CityUndoTempleComplexCreate(const CityUndoLiveContext *,
    int32_t building,int32_t x,int32_t y,uint32_t owner,int32_t kind,
    uint32_t initialize); /*4C3420; actual construction provider*/
void CityUndoPerform(const CityUndoLiveContext *); /*485230*/
void CitySidebarUndo(const CityUndoLiveContext *); /*406010*/

/* All contexts borrow the same live scene, pools, existing Native undo
   snapshots and immutable part descriptors. No world mirror is created.
   Normalized monument methods are reused through a single selected building
   and one-cell views; adapters call actual map/terrain C and write back only
   the exact Native BYTE/WORD/DWORD fields. Existing Native grid restoration
   copies remain part of the undo algorithm. The65..69 restore branch installs
   its actual4C3420 provider in a local470990 context view; no shared callback
   is replaced. capture is used by the complete4C3420 initialize!=0 branch.
   Maps, load/support/stock/maintenance/farm/monument/ferry/routing views and
   playerExtras must alias the same original fields. All real providers are
   required; this API supplies no missing-child callbacks or zero defaults. */
