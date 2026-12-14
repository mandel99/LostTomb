#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/RingQueue.h"

typedef struct BuildingTypeRecord BuildingTypeRecord;
typedef struct BuildingModelRecord BuildingModelRecord;
typedef struct RoadAccessMap RoadAccessMap;
typedef struct WalkerMeleeContext WalkerMeleeContext;

enum {
    WalkerRecordCount = 2000,
    WalkerRecordSize = 0x184
};

typedef struct WalkerQueryRecord {
    /* a soldier blocked from its formation spot tries the next alternative point */
    union { uint8_t reserved000, alternativeLocationIndex; };
    uint8_t animationFrame;
    uint8_t kingdomService; /* ship on kingdom service (0x0040A600) */
    uint8_t reserved003;
    int32_t imageId;
    int16_t nextWalkerIdOnSameTile;
    uint8_t type;
    union { uint8_t countingAction00b, resourceId; };
    uint8_t useCrossCountry;
    uint8_t reserved00d;
    uint8_t state;
    uint8_t owner;
    uint8_t actionStateBefore6_7;
    uint8_t direction;
    uint8_t previousDirection;
    union { uint8_t reserved013, attackDirection; };
    int16_t x;
    int16_t y;
    union { uint8_t reserved018[4];
        struct { int16_t previousX,previousY; }; };
    uint8_t missileDamage;
    uint8_t damage;
    uint8_t reserved01e[2];
    int32_t gridOffset;
    int16_t destinationX;
    int16_t destinationY;
    int32_t destinationGridOffset;
    int16_t sourceX;
    int16_t sourceY;
    union { struct { int16_t shipLandingX, shipLandingY; };
        /* a soldier's spot in its formation at rest (0x0048E9E0) */
        struct { int16_t formationPositionX, formationPositionY; }; };
    uint8_t reserved034[2];
    int16_t waitTicks;
    uint8_t actionState;
    int8_t progressOnTile;
    int16_t slotLinkId;
    int16_t routeProgress;
    int16_t routeLength;
    union { uint8_t reserved040,crossCountryTerrainTimer; };
    uint8_t isOnRoad;
    int16_t maxRoamLength;
    int16_t roamLength;
    uint8_t reserved046[4];
    union { int16_t monumentFromBuilding, crossCountryX; };
    union { int16_t monumentFromPosition, crossCountryY; };
    union {
        struct {
            int16_t monumentToBuilding;
            int16_t monumentToPosition;
            int16_t monumentTravelProgress;
            int16_t monumentTravelLength;
            uint8_t reserved056[0x5a - 0x56];
        };
        struct {
            int16_t targetX, targetY, deltaX, deltaY, error;
            uint8_t axis, reserved059;
        } crossCountrySetup;
    };
    union { int16_t buildingId, ownerWalkerId; };
    int16_t relatedBuildingId5c;
    union { int16_t entertainmentBuildingId,hunterPreyId,criminalTargetId,laborerSiteId; };
    union { int16_t herdTargetId60, formationId60; };
    union {
        uint8_t reserved062[0x65 - 0x62];
        struct { uint8_t displacedReserved062[2], displacedPeople; };
        struct { uint8_t indexInFormation, formationAtRest; };
        struct { uint8_t animalRestUnits; /* an idle animal waits 5 ticks per unit */
            uint8_t animalNative063[2]; };
    };
    uint8_t isGhost;
    uint8_t reserved066[2];
    int16_t leadingWalkerId;
    union { uint8_t reserved06a[2];
        /* a soldier's attack frame counter and its missile reload ticks */
        struct { union { uint8_t combatDelay, attackImageOffset; };
            union { uint8_t reserved06b,laborerCycle,attackTimer; }; }; };
    int8_t cartOffsetX;
    int8_t cartOffsetY;
    union { uint8_t reserved06e[2];
        struct { uint8_t tradeCityId, tradeLoadsHeld; }; };
    int16_t nameId;
    uint8_t terrainUsage;
    uint8_t reserved073;
    union { uint16_t destinationPayload074;
        int16_t tradeImportLoads; /* a trader buys no more above 7 */
        int16_t shipImportBalance; /* signed WORD of the import unloading 00445980 */ };
    union { uint8_t reserved076[0x7b - 0x76];
        struct { uint8_t isBoat, highLayer077, currentHeight,
            targetHeight; union { uint8_t reserved07a,carrierStockIndex; }; };
    };
    uint8_t dockWaitTicks;
    uint8_t reserved07c[0x7f - 0x7c];
    uint8_t traderRecordId;
    uint8_t waitTicksNextTarget;
    uint8_t reserved081;
    int16_t targetWalkerId;
    union { int16_t targetId084, targetedByWalkerId; };
    int16_t createdSequence;
    int16_t targetWalkerCreatedSequence;
    union { uint8_t reserved08a, tileChainOrdinal; };
    uint8_t combatFlag08b;
    int16_t combatValue08c;
    int16_t combatValue08e;
    int16_t combatValue090;
    union { uint8_t reserved092[0x98 - 0x92];
        struct { uint8_t shipFormationId092, reserved093[5]; };
        struct { uint8_t buyerNative092, buyerSourceCount; };
        struct { uint8_t fishingRestTicks; }; };
    int32_t nameGroup;
    int32_t carriedGoods[4];
    int32_t buyerSources[4]; /* sources visited by a bazaar buyer */
    int32_t buyerAmounts[4];
    uint8_t reserved0cc[0x11c - 0xcc];
    union { int32_t formationId, ferryPathId; };
    union { int16_t monumentAction120, pyramidWalkMode; };
    uint8_t reserved122[2];
    int32_t transportState124;
    int32_t hitPoints;
    int32_t maximumHitPoints;
    uint8_t transportState130;
    uint8_t reserved131;
    int16_t requestEventId;
    union { uint8_t reserved134[0x13c - 0x134];
        /* tiles a soldier crossed since its legion was ordered to march */
        struct { union { int32_t combatActionCounter134, marchTilesMoved; };
            union { uint8_t reserved138[4]; int32_t hunterBuildingId; }; }; };
    /* a marching soldier's last tile (0x004B6A40 seeds it) */
    union { int32_t movementSpeed, marchLastX; };
    union { uint8_t reserved140[0x0c];
        struct { union { int32_t fastRunTileLimit, marchLastY; };
            union { int32_t combatProperty144, framesPerImage; };
            int32_t frameTick; }; };
    int16_t savedSourceX;
    int16_t savedSourceY;
    int32_t combatAttack; /* the type's attack, set by the combat init 00446650 */
    uint8_t transportState154;
    uint8_t reserved155[0x158 - 0x155];
    int32_t combatAttackBonus; /* the attack raised by 20 percent */
    int32_t transportOrder15c;
    union { uint8_t reserved160[0x1c];
        struct { uint8_t reserved160a[4]; int32_t festivalWaitTicks; };
        /* Invasion ships: soldiers carried, invasion number, enemy kind, attack target. */
        struct { uint8_t reserved160b[0x0c]; int32_t invasionSoldiers, invasionSequence,
            invasionNation, invasionFormationParam; }; };
    int32_t invasionEvent17c;  /* scenario event id of an invasion ship */
    int32_t cartImageId;
} WalkerQueryRecord;

typedef struct WalkerMovementRecord {
    uint8_t reserved000[9];
    uint8_t direction;
    uint8_t reserved00a[0x31 - 0x0a];
    uint8_t movementTick;
    uint8_t reserved032[0x42 - 0x32];
    int16_t movementX;
    int16_t movementY;
    uint8_t reserved046[0x5d - 0x46];
    uint8_t ghostVisible;
    uint8_t reserved05e[0x6f - 0x5e];
    uint8_t heightAdjustedTicks;
    uint8_t heightCurrent;
    uint8_t heightTarget;
    uint8_t reserved072[WalkerRecordSize - 0x72];
} WalkerMovementRecord;

void WalkerMovementAdvanceTick(
    WalkerMovementRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void WalkerStepField4aToward4e(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void WalkerStepField4cToward50(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId);
void TowerSentryMovementTicks(
    WalkerMovementRecord walkers[WalkerRecordCount],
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
    WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const int32_t *currentWalkerId,
    int32_t mapViewOrientation,
    int32_t walkingImageBase,
    int32_t corpseImageBase,
    const uint8_t *corpseFrameOffsets,
    int32_t *walkerImageDirection,
    ServiceRoamingUpdate updateServiceRoaming,
    void *userData);
int32_t ConstableFindClosestEnemy(
    const WalkerQueryRecord *walkers,
    int32_t x, int32_t y, int32_t maxDistance,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData);
int32_t ConstableTryEngageEnemy(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t securityBreachDuration,
    int32_t enemyFormationCount,
    int32_t *candidateCount, int32_t *searchBestDistance,
    int32_t candidateIds[100], int32_t candidateOffsets[100],
    int32_t *distanceX, int32_t *distanceY, /* 0x00D3B4FC/0x00D3B4F8 */
    ConstableFindFirstTarget findFirstTarget,
    void *userData);

_Static_assert(sizeof(WalkerQueryRecord) == WalkerRecordSize,
    "PharaohWalkerQueryRecord size must match the native walker record");
_Static_assert(offsetof(WalkerQueryRecord, requestEventId) == 0x132,
    "request_event_id must match the native walker field");
_Static_assert(offsetof(WalkerQueryRecord, transportOrder15c) == 0x15c,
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
    WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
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
    uint8_t reserved01[3];
    int32_t childWalkerIds[4];
    uint8_t reserved14[0x2c - 0x14];
} FerryPathRecord;

_Static_assert(sizeof(FerryPathRecord) == 0x2c,
    "PharaohFerryPathRecord size must match the native ferry path record");

typedef struct FormationTotalsRecord {
    uint8_t state;
    uint8_t reserved01;
    uint8_t legionId;
    uint8_t reserved03;
    int16_t kind;
    uint8_t reserved06[2];
    int16_t memberIds[16];
    uint8_t reserved28[2];
    int16_t movementMode;
    int16_t field2c;
    int16_t anchorX;
    int16_t anchorY;
    uint8_t reserved32[4];
    int16_t coordinateX36;
    int16_t coordinateY38;
    uint8_t reserved3a[8];
    uint8_t assignmentCursor;
    uint8_t reserved43[0x19];
    int16_t field5c;
    int16_t field5e;
    uint8_t reserved60[9];
    uint8_t reservedSlot69;
    uint8_t enemyType;
    uint8_t direction;
    int16_t previousX;
    int16_t previousY;
    uint8_t directionDelay;
    uint8_t reserved71[0x1f];
} FormationTotalsRecord;

enum {
    WalkerNameCounterCount = 41
};

typedef struct WalkerNameCounters {
    int32_t bySlot[WalkerNameCounterCount];
} WalkerNameCounters;

int32_t CaravanLeaderOfDonkey(
    const WalkerQueryRecord *walkers, int32_t walkerId);
int32_t WalkerCountAssignedToBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId,
    uint32_t walkerType);
uint8_t WalkerRouteGetFirstAvailable(
    WalkerQueryRecord *walkers, int32_t walkerId,
    int16_t routeOwners[1000], int32_t *routeSlot);
void FormationCalculateLegionTotals(
    FormationTotalsRecord formations[50],
    const WalkerQueryRecord *walkers, int32_t *legionCount,
    int32_t *lastLegionId, int32_t *kind13Count);
int32_t FormationAllocateGroup(
    FormationTotalsRecord formations[50], uint16_t kind,
    int32_t mode, int32_t orientation, uint16_t x, uint16_t y);
void FormationUpdateDirections(
    FormationTotalsRecord formations[50],
    const WalkerQueryRecord walkers[WalkerRecordCount]);
void MonumentWorkerResetTravel(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const int16_t *buildingIdGrid, int32_t walkerId);
uint8_t MonumentWorkerRouteHasGap(
    const WalkerQueryRecord walkers[WalkerRecordCount],
    const BuildingTypeRecord *buildings,
    const int16_t *buildingIdGrid, int32_t walkerId,
    uint32_t pyramidStyle, const int32_t *regularPartCounts,
    const int32_t *styleFivePartCounts);
void LegionDecreaseWalkerDamage(
    WalkerQueryRecord *walkers);
uint8_t WalkerTypeIsHerdAnimal(int32_t walkerType);
int32_t HerdAnimalsCountActiveForBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId);
int32_t HerdAnimalsCountActionForBuilding(
    const WalkerQueryRecord *walkers, int32_t buildingId,
    uint32_t actionState);
bool WalkerIsQueuedForFerry(
    const WalkerQueryRecord *walkers,
    const FerryQueueRecord *ferryQueues, int32_t walkerId);
uint32_t SchoolchildUpdate(WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t imageBase);
uint32_t WorkerUpdate(WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId);
int32_t WalkerRouteFindFerryOnPath(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings,
    const int16_t *buildingIdGrid, const uint8_t *routePaths,
    const int32_t *directionDeltas, int32_t walkerId,
    int32_t ferryBuildingId);
int32_t WalkerActionIs6_7_22Or23(
    const WalkerQueryRecord *walkers, int32_t walkerId);
int32_t WarshipStrength(
    const WalkerQueryRecord *walkers, int32_t walkerId);
void WalkerSetStateDead(
    WalkerQueryRecord *walkers, int32_t walkerId);
void FigureSeagullsAction(
    WalkerQueryRecord *walkers, int32_t currentWalkerId);
void BoatInitTransport(WalkerQueryRecord *walkers,
    int32_t walkerId, const WalkerTypeProperties *properties);
int32_t WarshipFindTargetAt(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridOffset, int32_t excludedWalkerId);
/* Walkers 0x00BCD5F8, walker grid 0x00B350DC, grid start 0x00BCA2D8. */
int32_t WarshipFindRamTarget(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t gridStart, int32_t walkerId);
int32_t WalkerFindCombatTargetOnTile(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId);
int32_t WalkerFindProjectileVictimOnTile(
    const WalkerQueryRecord *walkers, const int16_t *walkerIdGrid,
    int32_t walkerId);
int32_t WalkerFindNearestUnassignedSoldier(
    const WalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *bestDistance, uint32_t *distanceDx, uint32_t *distanceDy);
int32_t BuyerAssertNoPredecessor(
    const WalkerQueryRecord *walkers, int32_t walkerId);
int32_t TradeShipCanLeaveDock(
    WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId);
int32_t TradeShipDockActivity(
    const WalkerQueryRecord *walkers,
    const BuildingTypeRecord *buildings, int32_t walkerId);
void FerryCheckPassengers(
    WalkerQueryRecord walkers[WalkerRecordCount],
    const FerryPathRecord paths[50]);
int32_t WalkerEnemyNearBuildingSite(
    const WalkerQueryRecord *walkers,
    int32_t firstX, int32_t firstY, int32_t secondX, int32_t secondY);
void WalkerKillTowerSentriesAt(
    WalkerQueryRecord *walkers, int32_t x, int32_t y,
    uint32_t *distanceDx, uint32_t *distanceDy);
uint8_t SphinxWalkerIsWorkingOn(
    const WalkerQueryRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes, uint32_t walkerType);
uint8_t ObeliskWalkerIsWorkingOn(
    const WalkerQueryRecord *walkers, const int16_t *buildingIdGrid,
    const int16_t *buildingTypes, uint32_t walkerType,
    int32_t buildingId);
int32_t DirectionIsSameOrAdjacent(int32_t first, int32_t second);
int32_t WalkerFindLinkedType77(
    const WalkerQueryRecord *walkers, const int16_t *heads,
    int32_t headIndex);
int32_t WalkerFindLinkedType78(
    const WalkerQueryRecord *walkers, const int16_t *heads,
    int32_t headIndex);
uint8_t WalkerHasAnyValueBc(
    const WalkerQueryRecord *walkers, int32_t walkerId);
void WalkerDetachSlotLink(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId);
void EnemyTransportWait(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving, int16_t riverExitX,
    int16_t riverExitY,
    WaterFarthestOnLine waterFarthestOnLine, void *userData);
void EnemyWarshipWait(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int16_t riverEntryX, int16_t riverEntryY);
typedef void (*ShipMove)(void *userData, int32_t walkerId,
    int32_t moveMode);
void EnemyWarshipMove(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t *moving,
    ShipMove shipMove, void *userData);
void EnemyWarshipLeave(
    WalkerQueryRecord *walkers, int16_t *slotWalkers,
    int32_t walkerId, int32_t currentWalkerId, int32_t *moving,
    ShipMove shipMove, void *userData);
int32_t WalkerFormationPositiveCount(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    const FormationValueRow *formationValues);
void WalkerWaitTick(
    WalkerQueryRecord *walkers, int32_t walkerId);
void ProtestorAction(WalkerQueryRecord *walkers,
    int32_t walkerId, const uint8_t *corpseFrameOffsets,
    int32_t corpseImageBase, int32_t protestorImageBase);
int32_t WalkerFindChainType55(
    const WalkerQueryRecord *walkers, int32_t walkerId,
    int32_t *depth);
int32_t WalkerChainCount(
    const WalkerQueryRecord *walkers, const int16_t *walkerIds,
    int32_t gridOffset);
int32_t WalkerNthActivePlayerType78(
    const WalkerQueryRecord *walkers, int32_t ordinal,
    uint8_t currentPlayer);
void WalkerCountActiveTransportTypes(
    const WalkerQueryRecord *walkers, int32_t *count);
void WalkerRecountPlayerNavalTypes(
    const WalkerQueryRecord *walkers, uint32_t currentPlayer,
    uint8_t *type77Count, uint8_t *type78Count,
    uint8_t *flaggedType78Count);
void WalkerSaveType78Sources(
    WalkerQueryRecord *walkers);
uint8_t AnimalIsAmphibiousClimate(
    uint8_t isPrey, uint8_t climate, int16_t predatorKind,
    const uint8_t *preyTable, const uint8_t *predatorTable);
int32_t MinimapWalkerShipKind(
    const WalkerQueryRecord *walkers, int32_t walkerId);
uint8_t PyramidLinkedWorkerActive(
    const WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t ownerId);
void WalkerRouteClean(
    int16_t routeWalkerIds[1000], const WalkerQueryRecord *walkers);
void WalkerSinkAllShips(
    WalkerQueryRecord *walkers, BuildingTypeRecord *buildings);
int32_t DeliveryBoyFindBuyer(
    const WalkerQueryRecord *walkers, int32_t walkerId);
int32_t WarshipFindEnemyAt(
    const WalkerQueryRecord *walkers,
    const WalkerTypeProperties *properties, int32_t currentWalkerId,
    int32_t x, int32_t y, int32_t range,
    int32_t *resultX, int32_t *resultY, int32_t *bestDistance,
    int32_t *distanceDx, int32_t *distanceDy);
int32_t WarshipFindEnemy(
    const WalkerQueryRecord *walkers,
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
    WalkerQueryRecord *walkers, int32_t walkerId);
int32_t WalkerTrainLeader(
    const WalkerQueryRecord *walkers, int32_t walkerId);
void BuyerReturnHome(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId);
void WalkerInitScenario(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t *highestId, int32_t *clearedCounter);
void FormationClearAll(
    FormationTotalsRecord formations[50], int32_t *lastIdInUse,
    int32_t *reservedCount, int32_t *legionCount);
void WalkerCombatResumeActivityAfterAttack(
    WalkerQueryRecord walkers[WalkerRecordCount],
    int16_t *slotWalkers, int32_t walkerId);
void LaborerArriveAtFarm(
    WalkerQueryRecord walkers[WalkerRecordCount],
    BuildingTypeRecord *buildings,
    const BuildingModelRecord *models,
    int32_t cityLocustsCountdown, int32_t walkerId);
void WalkerNameSet(
    WalkerQueryRecord *walkers,
    const FormationTotalsRecord formations[50],
    WalkerNameCounters *counters, int32_t walkerId);

/* The same420500/4E60F0 algorithms accept concrete borrowed type WORDs.
 * Native actual first=&buildings[0].buildingType, stride264; old API stride2. */
uint8_t SphinxWalkerIsWorkingOnBorrowed(
    const WalkerQueryRecord *walkers,const int16_t *buildingIdGrid,
    const int16_t *buildingTypeFirst,size_t buildingTypeStride,uint32_t walkerType);
uint8_t ObeliskWalkerIsWorkingOnBorrowed(
    const WalkerQueryRecord *walkers,const int16_t *buildingIdGrid,
    const int16_t *buildingTypeFirst,size_t buildingTypeStride,uint32_t walkerType,int32_t buildingId);
