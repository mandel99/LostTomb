#pragma once

#include <stddef.h>
#include <stdint.h>

#include "walker/WalkerRecord.h"
#include "core/RingQueue.h"

typedef struct BuildingRecord BuildingRecord;
typedef struct BuildingModelRecord BuildingModelRecord;
typedef struct RoadAccessMap RoadAccessMap;
typedef struct WalkerMeleeContext WalkerMeleeContext;

enum {
    WalkerRecordCount = 2000,
    WalkerRecordSize = 0x184
};


void WalkerMovementAdvanceTick(
    WalkerRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void WalkerStepField4aToward4e(
    WalkerRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void WalkerStepField4cToward50(
    WalkerRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void TowerSentryMovementTicks(
    WalkerRecord walkers[WalkerRecordCount],
    int32_t walkerId, int32_t ticks);
/* Callbacks of the walker records: the native callees are named. */
typedef void (*ServiceRoamingUpdate)(void *userData,
    int32_t primaryOwner);                               /* 0x00493610 */
typedef int32_t (*ConstableFindFirstTarget)(void *userData,
    int32_t x, int32_t y, const int32_t *offsets, int32_t count); /* 0x00518B30 */
typedef int32_t (*WaterFarthestOnLine)(void *, int32_t, int32_t,
    int32_t, int32_t, int32_t *, int32_t *);              /* 0x0040C180 */
/* One formation row of 11 DWORDs (native 0x009784DC, stride 0x2C). */
typedef int32_t FormationValueRow[11];

uint32_t WalkerUpdateWaterCarrier(
    WalkerRecord *walkers,
    const BuildingRecord *buildings,
    const int32_t *currentWalkerId,
    int32_t mapViewOrientation,
    int32_t walkingImageBase,
    int32_t corpseImageBase,
    const uint8_t *corpseFrameOffsets,
    int32_t *walkerImageDirection,
    ServiceRoamingUpdate updateServiceRoaming,
    void *userData);
int32_t ConstableFindClosestEnemy(
    const WalkerRecord *walkers,
    int32_t x, int32_t y, int32_t maxDistance,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData);
int32_t ConstableTryEngageEnemy(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t securityBreachDuration,
    int32_t enemyFormationCount,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData);

_Static_assert(sizeof(WalkerRecord) == WalkerRecordSize,
    "PharaohWalkerQueryRecord size must match the native walker record");
_Static_assert(offsetof(WalkerRecord, requestEventId) == 0x132,
    "request_event_id must match the native walker field");
_Static_assert(offsetof(WalkerRecord, shipOrder) == 0x15c,
    "transport_order_15c must match the native walker field");

typedef struct WalkerTypeProperties {
    int32_t category;
    int32_t maximumDamage;
    int32_t attack;
    int32_t defense;
    int32_t missileDefense;
    int32_t missileAttack;
    int32_t missileRange;
    int32_t missileDelay;
    int32_t speed;
    int32_t invasionPercentage;
    int32_t fastRunTileLimit;
    int32_t activeMoveCallLimit;
    int32_t modelColumnM;
    int32_t modelColumnN;
} WalkerTypeProperties;

/* The walker type rows viewed from their maximumDamage field (0x007090D0),
   the 56-byte rows the walker contexts bind as walkerTypeStats. */
static inline const WalkerTypeProperties *WalkerTypeStatsRow(
    const int32_t *walkerTypeStats, int32_t type)
{
    return (const WalkerTypeProperties *)(const void *)((const uint8_t *)(const void *)
        walkerTypeStats - offsetof(WalkerTypeProperties, maximumDamage)) + type;
}

typedef struct ServiceRoamingOperations {
    void *userData;
    void (*movementUpdate)(void *, int32_t walkerId, int32_t flag); /* 004B1EF0 */
    void (*moveTicks)(void *, int32_t walkerId, uint32_t speed);    /* 004A5DA0 */
} ServiceRoamingOperations;

typedef struct ServiceRoamingContext {
    WalkerRecord *walkers;
    const BuildingRecord *buildings;
    const WalkerTypeProperties *properties;
    const int32_t *currentWalkerId;
    const RoadAccessMap *roadAccess;
    const WalkerMeleeContext *melee;
    int16_t *slotWalkers;
    const ServiceRoamingOperations *operations;
} ServiceRoamingContext;

/* Complete typed C translation of native 0x00493610. */
void WalkerUpdateServiceRoaming(
    const ServiceRoamingContext *context);

typedef struct FerryPathRecord {
    uint8_t active;
    uint8_t reserved[3];
    int32_t childWalkerIds[4];
    uint8_t reserved2[0x2c - 0x14];
} FerryPathRecord;

_Static_assert(sizeof(FerryPathRecord) == 0x2c,
    "PharaohFerryPathRecord size must match the native ferry path record");

typedef struct FormationTotalsRecord {
    uint8_t state;
    uint8_t owner;
    uint8_t legionId;
    uint8_t deploymentBlocked;
    int16_t kind;
    uint8_t reserved[2];
    int16_t memberIds[16];
    uint8_t reserved2[2];
    int16_t movementMode;
    int16_t morale;
    int16_t anchorX;
    int16_t anchorY;
    uint8_t reserved3[4];
    int16_t homeX;
    int16_t homeY;
    uint8_t reserved4[8];
    uint8_t assignmentCursor;
    uint8_t reserved5[0x19];
    int16_t missileFired;
    int16_t missileAttackTimeout;
    uint8_t reserved6[9];
    uint8_t herdKind;
    uint8_t enemyType;
    uint8_t direction;
    int16_t previousX;
    int16_t previousY;
    uint8_t directionDelay;
    uint8_t reserved7[0x1f];
} FormationTotalsRecord;

enum {
    WalkerNameCounterCount = 41
};

typedef struct WalkerNameCounters {
    int32_t bySlot[WalkerNameCounterCount];
} WalkerNameCounters;

int32_t CaravanLeaderOfDonkey(
    const WalkerRecord *walkers, int32_t walkerId);
int32_t WalkerCountAssignedToBuilding(
    const WalkerRecord *walkers, int32_t buildingId,
    uint32_t walkerType);
uint8_t WalkerRouteGetFirstAvailable(
    WalkerRecord *walkers, int32_t walkerId,
    int16_t routeOwners[1000], int32_t *routeSlot);
void FormationCalculateLegionTotals(
    FormationTotalsRecord formations[50],
    const WalkerRecord *walkers, int32_t *legionCount,
    int32_t *lastLegionId, int32_t *kind13Count);
int32_t FormationAllocateGroup(
    FormationTotalsRecord formations[50], uint16_t kind,
    int32_t mode, int32_t orientation, uint16_t x, uint16_t y);
void FormationUpdateDirections(
    FormationTotalsRecord formations[50],
    const WalkerRecord walkers[WalkerRecordCount]);
void MonumentWorkerResetTravel(
    WalkerRecord walkers[WalkerRecordCount],
    const int16_t *buildingIdGrid, int32_t walkerId);
uint8_t MonumentWorkerRouteHasGap(
    const WalkerRecord walkers[WalkerRecordCount],
    const BuildingRecord *buildings,
    const int16_t *buildingIdGrid, int32_t walkerId,
    uint32_t pyramidStyle, const int32_t *regularPartCounts,
    const int32_t *styleFivePartCounts);
void LegionDecreaseWalkerDamage(
    WalkerRecord *walkers);
uint8_t WalkerTypeIsHerdAnimal(int32_t walkerType);
int32_t HerdAnimalsCountActiveForBuilding(
    const WalkerRecord *walkers, int32_t buildingId);
int32_t HerdAnimalsCountActionForBuilding(
    const WalkerRecord *walkers, int32_t buildingId,
    uint32_t actionState);
bool WalkerIsQueuedForFerry(
    const WalkerRecord *walkers,
    const FerryQueueRecord *ferryQueues, int32_t walkerId);
uint32_t SchoolchildUpdate(WalkerRecord *walkers,
    int32_t walkerId, int32_t imageBase);
uint32_t WorkerUpdate(WalkerRecord *walkers,
    const BuildingRecord *buildings, int32_t walkerId);
int32_t WalkerRouteFindFerryOnPath(
    const WalkerRecord *walkers,
    const BuildingRecord *buildings,
    const int16_t *buildingIdGrid, const uint8_t *routePaths,
    const int32_t *directionDeltas, int32_t walkerId,
    int32_t ferryBuildingId);
int32_t WalkerActionIs6_7_22Or23(
    const WalkerRecord *walkers, int32_t walkerId);
int32_t WarshipStrength(
    const WalkerRecord *walkers, int32_t walkerId);
void WalkerSetStateDead(
    WalkerRecord *walkers, int32_t walkerId);
void FigureSeagullsAction(
    WalkerRecord *walkers, int32_t currentWalkerId);
void BoatInitTransport(WalkerRecord *walkers,
    int32_t walkerId, const WalkerTypeProperties *properties);
int32_t WarshipFindTargetAt(
    const WalkerRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridOffset, int32_t excludedWalkerId);
/* Walkers 0x00BCD5F8, walker grid 0x00B350DC, grid start 0x00BCA2D8. */
int32_t WarshipFindRamTarget(
    const WalkerRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridStart, int32_t walkerId);
int32_t WalkerFindCombatTargetOnTile(
    const WalkerRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId);
int32_t WalkerFindProjectileVictimOnTile(
    const WalkerRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId);
int32_t WalkerFindNearestUnassignedSoldier(
    const WalkerRecord *walkers, int32_t x, int32_t y,
    uint32_t *bestDistance, uint32_t *distanceDx, uint32_t *distanceDy);
int32_t BuyerAssertNoPredecessor(
    const WalkerRecord *walkers, int32_t walkerId);
int32_t TradeShipCanLeaveDock(
    WalkerRecord *walkers,
    const BuildingRecord *buildings, int32_t walkerId);
int32_t TradeShipDockActivity(
    const WalkerRecord *walkers,
    const BuildingRecord *buildings, int32_t walkerId);
void FerryCheckPassengers(
    WalkerRecord walkers[WalkerRecordCount],
    const FerryPathRecord paths[50]);
int32_t WalkerEnemyNearBuildingSite(
    const WalkerRecord *walkers,
    int32_t firstX, int32_t firstY, int32_t secondX, int32_t secondY);
void WalkerKillTowerSentriesAt(
    WalkerRecord *walkers, int32_t x, int32_t y,
    uint32_t *distanceDx, uint32_t *distanceDy);
uint8_t SphinxWalkerIsWorkingOn(
    const WalkerRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes, uint32_t walkerType);
uint8_t ObeliskWalkerIsWorkingOn(
    const WalkerRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes, uint32_t walkerType,
    int32_t buildingId);
int32_t DirectionIsSameOrAdjacent(int32_t first, int32_t second);
int32_t WalkerFindLinkedType77(
    const WalkerRecord *walkers, const int16_t *heads,
    int32_t headIndex);
int32_t WalkerFindLinkedType78(
    const WalkerRecord *walkers, const int16_t *heads,
    int32_t headIndex);
uint8_t WalkerHasAnyValueBc(
    const WalkerRecord *walkers, int32_t walkerId);
void WalkerDetachSlotLink(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId);
void EnemyTransportWait(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving, int16_t riverExitX,
    int16_t riverExitY,
    WaterFarthestOnLine waterFarthestOnLine, void *userData);
void EnemyWarshipWait(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int16_t riverEntryX, int16_t riverEntryY);
typedef void (*ShipMove)(void *userData, int32_t walkerId,
    int32_t moveMode);
void EnemyWarshipMove(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving,
    ShipMove shipMove, void *userData);
void EnemyWarshipLeave(
    WalkerRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t currentWalkerId, int32_t *moving,
    ShipMove shipMove, void *userData);
int32_t WalkerFormationPositiveCount(
    const WalkerRecord *walkers, int32_t walkerId,
    const FormationValueRow *formationValues);
void WalkerWaitTick(
    WalkerRecord *walkers, int32_t walkerId);
void ProtestorAction(WalkerRecord *walkers,
    int32_t walkerId, const uint8_t *corpseFrameOffsets,
    int32_t corpseImageBase, int32_t protestorImageBase);
int32_t WalkerFindChainType55(
    const WalkerRecord *walkers, int32_t walkerId,
    int32_t *depth);
int32_t WalkerChainCount(
    const WalkerRecord *walkers, const int16_t *walkerIds,
    int32_t gridOffset);
int32_t WalkerNthActivePlayerType78(
    const WalkerRecord *walkers, int32_t ordinal,
    uint8_t currentPlayer);
void WalkerCountActiveTransportTypes(
    const WalkerRecord *walkers, int32_t *count);
void WalkerRecountPlayerNavalTypes(
    const WalkerRecord *walkers, uint32_t currentPlayer,
    uint8_t *type77Count, uint8_t *type78Count,
    uint8_t *flaggedType78Count);
void WalkerSaveType78Sources(
    WalkerRecord *walkers);
uint8_t AnimalIsAmphibiousClimate(
    uint8_t isPrey, uint8_t climate, int16_t predatorKind,
    const uint8_t *preyTable, const uint8_t *predatorTable);
int32_t MinimapWalkerShipKind(
    const WalkerRecord *walkers, int32_t walkerId);
uint8_t PyramidLinkedWorkerActive(
    const WalkerRecord *walkers,
    int32_t walkerId, int32_t ownerId);
void WalkerRouteClean(
    int16_t routeWalkerIds[1000], const WalkerRecord *walkers);
void WalkerSinkAllShips(
    WalkerRecord *walkers, BuildingRecord *buildings);
int32_t DeliveryBoyFindBuyer(
    const WalkerRecord *walkers, int32_t walkerId);
int32_t WarshipFindEnemyAt(
    const WalkerRecord *walkers,
    const WalkerTypeProperties *properties, int32_t currentWalkerId,
    int32_t x, int32_t y, int32_t range,
    int32_t *resultX, int32_t *resultY, int32_t *bestDistance,
    int32_t *distanceDx, int32_t *distanceDy);
int32_t WarshipFindEnemy(
    const WalkerRecord *walkers,
    const WalkerTypeProperties *properties, int32_t walkerId,
    int32_t range, int32_t *resultX, int32_t *resultY,
    int32_t *bestDistance, int32_t *distanceDx, int32_t *distanceDy);
int32_t CartResourceSpriteGroup(int32_t resourceKind);
void FerryPathsClearAll(
    FerryPathRecord paths[FerryQueueCount]);
int32_t FerryPathAllocate(
    FerryPathRecord paths[FerryQueueCount]);
void FerryQueuesClearAll(
    FerryQueueRecord queues[FerryQueueCount]);
void EnemyShipSink(
    WalkerRecord *walkers, int32_t walkerId);
int32_t WalkerTrainLeader(
    const WalkerRecord *walkers, int32_t walkerId);
void BuyerReturnHome(
    WalkerRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId);
void WalkerInitScenario(
    WalkerRecord walkers[WalkerRecordCount],
    int32_t *highestId, int32_t *clearedCounter);
void FormationClearAll(
    FormationTotalsRecord formations[50], int32_t *lastIdInUse,
    int32_t *reservedCount, int32_t *legionCount);
void WalkerCombatResumeActivityAfterAttack(
    WalkerRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId);
void LaborerArriveAtFarm(
    WalkerRecord walkers[WalkerRecordCount],
    BuildingRecord *buildings,
    const BuildingModelRecord *models,
    int32_t cityLocustsCountdown, int32_t walkerId);
void WalkerNameSet(
    WalkerRecord *walkers,
    const FormationTotalsRecord formations[50],
    WalkerNameCounters *counters, int32_t walkerId);

/* The same420500/4E60F0 algorithms accept concrete borrowed type WORDs.
 * Native actual first=&buildings[0].buildingType, stride264; old API stride2. */
uint8_t SphinxWalkerIsWorkingOnBorrowed(
    const WalkerRecord *walkers,const int16_t *buildingIdGrid,
    const int16_t *buildingTypeFirst,size_t buildingTypeStride,uint32_t walkerType);
uint8_t ObeliskWalkerIsWorkingOnBorrowed(
    const WalkerRecord *walkers,const int16_t *buildingIdGrid,
    const int16_t *buildingTypeFirst,size_t buildingTypeStride,uint32_t walkerType,int32_t buildingId);
