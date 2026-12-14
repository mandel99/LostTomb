#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "core/RingQueue.h"
#include "scenario/PlayerRecord.h"

/* Transport ship walker (Pharaoh.exe 0x004A4FD0): dispatches the transport sailing
   helpers by action state and draws the hull, sinking and wreck frames. */
typedef struct TransportShipLive {
    void *userData;
    void (*floodMoveToDry)(void *,void *,int32_t); /* 0x004BE4A0, receiver first */
    void (*waterTileNextTo)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    int32_t (*scaleToPercent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    void (*assignDock)(void *,int32_t); /* 0x004A45D0 */
    void (*sink)(void *,int32_t); /* 0x004A46F0 */
    void (*waitAtBuilding)(void *,int32_t,int32_t,int32_t *); /* 0x004A4770 */
    void (*moveToDock)(void *,int32_t,int32_t *); /* 0x004A4950 */
    void (*evade)(void *,int32_t,int32_t *); /* 0x004A4A80 */
    void (*sailToDock)(void *,int32_t,int32_t *); /* 0x004A4C40 */
    void (*sailToLegion)(void *,int32_t,int32_t *); /* 0x004A4D00 */
    void (*sailToLanding)(void *,int32_t,int32_t *); /* 0x004A4E10 */
    void (*docked)(void *,int32_t); /* 0x004A4F60 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    int32_t (*sweepHasPassed)(void *,int32_t,int32_t); /* 0x0047A1C0 */
    void *floodWorld; /* 0x00D05720 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const uint8_t *exitPointX; /* 0x00784C8C */
    const uint8_t *exitPointY; /* 0x00784C8E */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *selectedTransport; /* 0x00D05700 */
    const int32_t *selectedTransportActive; /* 0x00D05708 */
    const int32_t *sailImage; /* 0x00F55DFC */
    const int32_t *sinkImage; /* 0x00F55E04 */
    const int32_t *idleImage; /* 0x00F55E0C */
    const int32_t *wreckImage; /* 0x00F56E14 */
    const int32_t *markerImage; /* 0x00F56B2C */
    const int32_t *sweptSailImage; /* 0x00F571A4 */
    const int32_t *sweptSinkImage; /* 0x00F571AC */
    const int32_t *sweptIdleImage; /* 0x00F571B4 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} TransportShipLive;
void WalkerTransportShipActionLive(const TransportShipLive *c); /* 0x004A4FD0 */

/* Warship walker (Pharaoh.exe 0x004A7030): sails off when recalled by an event,
   counts as a soldier, dispatches the warship helpers by action state and draws
   without storing the shared image direction. */
typedef struct WarshipLive {
    void *userData;
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    void (*waterTileNextTo)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    int32_t (*scaleToPercent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    void (*assignDock)(void *,int32_t); /* 0x004A45D0 */
    void (*sink)(void *,int32_t); /* 0x004AD340 */
    void (*waitAtWharf)(void *,int32_t,int32_t *); /* 0x004A58E0 */
    void (*fireAtEnemy)(void *,int32_t); /* 0x004A6BF0 */
    void (*sailToDestination)(void *,int32_t,int32_t *); /* 0x004A6890 */
    void (*moveToAttack)(void *,int32_t,int32_t *); /* 0x004A6160 */
    void (*patrol)(void *,int32_t,int32_t *); /* 0x004A6300 */
    void (*evade)(void *,int32_t,int32_t *); /* 0x004A6970 */
    void (*returnToDock)(void *,int32_t,int32_t *); /* 0x004A6B40 */
    void (*faceEnemy)(void *,int32_t); /* 0x004A6CC0 */
    void (*attackShip)(void *,int32_t,int32_t *); /* 0x004A6D40 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*refreshRoute)(void *,int32_t); /* 0x004B3340 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const uint8_t *exitPointX; /* 0x00784C8C */
    const uint8_t *exitPointY; /* 0x00784C8E */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *selectedWarship; /* 0x00D05704 */
    const int32_t *selectedWarshipActive; /* 0x00D0570C */
    const int32_t *sailImage; /* 0x00F56154 */
    const int32_t *sinkImage; /* 0x00F5615C */
    const int32_t *idleImage; /* 0x00F56164 */
    const int32_t *wreckImage; /* 0x00F56E14 */
    const int32_t *markerImage; /* 0x00F56B2C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} WarshipLive;
void WalkerWarshipActionLive(const WarshipLive *c); /* 0x004A7030 */

/* Ferry walker (Pharaoh.exe 0x004A3B70): shuttles queued walkers between its two
   linked landings, waiting longer when the landing is short of laborers. */
typedef struct FerryLive {
    void *userData;
    int32_t (*scaleToPercent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    int32_t (*passengerCount)(void *,int32_t); /* 0x004A34B0 */
    int32_t (*queueSize)(void *,const FerryQueueRecord *); /* 0x004F6630, receiver first */
    void (*boardPassengers)(void *,int32_t,int32_t,int32_t); /* 0x004A36E0 */
    void (*waterTileNextTo)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*unload)(void *,int32_t,int32_t); /* 0x004A38A0 */
    void (*waitSchedule)(void *,int32_t,int32_t); /* 0x004A3B00 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*sweepHasPassed)(void *,int32_t,int32_t); /* 0x0047A1C0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *laborModels; /* 0x00705EB8, 40-byte entries, laborers first */
    FerryQueueRecord *ferryQueues; /* 0x00EAAF68 */
    FerryPathRecord *paths; /* 0x009784D8, index walker +0x11C */
    const int32_t *sailImage; /* 0x00F5613C */
    const int32_t *sinkImage; /* 0x00F56144 */
    const int32_t *idleImage; /* 0x00F5614C */
    const int32_t *wreckImage; /* 0x00F56E14 */
    const int32_t *sweptSailImage; /* 0x00F571BC */
    const int32_t *sweptSinkImage; /* 0x00F571C4 */
    const int32_t *sweptIdleImage; /* 0x00F571CC */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FerryLive;
void WalkerFerryActionLive(const FerryLive *c); /* 0x004A3B70 */
