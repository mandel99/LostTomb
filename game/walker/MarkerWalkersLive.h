#pragma once
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"

/* Map flag walker (Pharaoh.exe 0x00494800, type 36): stands on the scenario
   point selected by its resource byte (entry, exit, invasion, river, fishing
   and herd points) and shows the matching flag. */
typedef struct MapFlagLive {
    void *userData;
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachToTile)(void *,int32_t); /* 0x004B52F0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const uint8_t *scenario; /* 0x007848D8, scenario metadata chunk */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} MapFlagLive;
void WalkerMapFlagActionLive(const MapFlagLive *c); /* 0x00494800 */

/* Water drift walker (Pharaoh.exe 0x0049B610, type 67): an animation on the
   water that hops once to a free water tile and dies after 36 frames. */
typedef struct WaterDriftLive {
    void *userData;
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachToTile)(void *,int32_t); /* 0x004B52F0 */
    int32_t (*findFreeWater)(void *,int32_t); /* 0x00480E90 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *resultX; /* 0x00D3B4E4 */
    const int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} WaterDriftLive;
void WalkerWaterDriftActionLive(const WaterDriftLive *c); /* 0x0049B610 */

/* Formation sentry walker (Pharaoh.exe 0x00499010, type 57): a soldier drawn
   with the tower sentry images; the soldier tick 0x004991A0 drives it. */
typedef struct FormationSentryLive {
    void *userData;
    void (*setDead)(void *,int32_t); /* 0x004BD250 */
    void (*soldierTick)(void *); /* 0x004991A0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} FormationSentryLive;
void WalkerFormationSentryActionLive(const FormationSentryLive *c); /* 0x00499010 */
/* River boat walker (Pharaoh.exe 0x00494B30, type 37): a hidden boat waits at
   the boat entry point, sails at half speed to the boat exit point and starts
   over; the longer the trip, the shorter the next wait. */
typedef struct RiverBoatLive {
    void *userData;
    void (*detachFromTile)(void *,int32_t); /* 0x004B5420 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*random)(void *); /* 0x00562348 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const uint32_t *currentPlayer; /* 0x00EAAC28 */
    CityRecord *players; /* 0x00EA1870 */
    const uint32_t *editorActive; /* 0x00605A3C */
    const uint8_t *scenario; /* 0x007848D8, scenario metadata chunk */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const int32_t *sailFrames; /* 0x005DC7EC, 12 entries */
    const int32_t *rowFrames; /* 0x005DC81C, 24 entries */
    const int32_t *raftFrames; /* 0x005DC87C, 24 entries, -1 hides */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} RiverBoatLive;
void WalkerRiverBoatActionLive(const RiverBoatLive *c); /* 0x00494B30 */
