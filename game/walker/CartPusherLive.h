#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "scenario/PlayerRecord.h"

/* Cart pusher walker (Pharaoh.exe 0x0048B620): waits at its producer until a
   destination accepts the load, pushes the cart there, unloads into the storage
   yard, granary, workshop or recruiter and walks home. */
typedef struct CartPusherLive {
    void *userData;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpseTick)(void *,int32_t); /* 0x004B1D50 */
    void (*cartImage)(void *,int32_t); /* 0x0048B4A0 */
    void (*removeRoute)(void *,int32_t); /* 0x004B3250 */
    uint32_t (*chooseDestination)(void *,int32_t,int32_t); /* 0x0048AE50 */
    void (*moveTicks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*followLink)(void *,int32_t); /* 0x00475B50, result unused */
    int32_t (*storageDeliver)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*granaryAdd)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E220 */
    int32_t (*workshopAdd)(void *,int32_t,int32_t,int32_t); /* 0x0045FE20 */
    int32_t (*recruiterAdd)(void *,int32_t,int32_t,int32_t); /* 0x00460890 */
    void (*finish)(void *,int32_t,int32_t,int32_t); /* 0x0048AEF0 */
    uint8_t (*isFarm)(void *,int32_t); /* 0x00488030, this=00BCA350 */
    uint8_t (*farmOccupied)(void *,int32_t); /* 0x004894A0, this=00BCA350 */
    uint8_t (*queuedForFerry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *floodState; /* 0x00D386D4 */
    int32_t *understaffed; /* 0x00D05628 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const uint8_t *roadNetworks; /* 0x00A76AEC, per tile */
    const uint8_t *landRouting; /* 0x00EE0C50, per tile */
    const CityRecord *players; /* 0x00EA1870 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} CartPusherLive;
void WalkerCartPusherActionLive(const CartPusherLive *c); /* 0x0048B620 */
