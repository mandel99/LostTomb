#pragma once

#include <stdint.h>
#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"
#include "walker/WalkerRecord.h"

typedef struct TraderSpawnOperations {
    void *userData;
    int32_t (*countLuxuryKinds)(void *, uint32_t counts[16]);                 /* 0x00559FC0 */
    void (*post)(void *, int32_t message);                                      /* 0x004E0CF0 (m,0,0,0,0) */
    uint8_t (*hasTradeLimit)(void *, int32_t city, int32_t resource);         /* 0x00447790 AL */
    int32_t (*createWalker)(void *, uint8_t owner, int32_t type, int32_t x, int32_t y, int32_t direction); /* 0x004B4800 */
} TraderSpawnOperations;

typedef struct TraderSpawnContext {
    CityRecord *players;                    /* 0x00EA1870 */
    const uint32_t *currentPlayer;      /* 0x00EAAC28 */
    const int32_t *populationMarker;    /* 0x0078D728 */
    EmpireCityRecord *cities;            /* 0x0077DE00, entries 1..60 */
    const int32_t *tradeFees;           /* 0x0077646C, [route * 36 + resource] */
    const int32_t *dockCount;           /* 0x00705C1C */
    int32_t *dockWarningTimer;         /* 0x00E9519C */
    uint32_t *eventPopup;               /* 0x00E950DC */
    const int16_t *riverEntryX, *riverEntryY; /* 0x00784C8C/0x00784C8E */
    WalkerRecord *walkers;                    /* 0x00BCD5F8, stride 0x184 */
} TraderSpawnContext;

/* Complete typed C translation of Pharaoh.exe 0x00444C20: monthly trade
   visit counters and cooldowns, then for each open trading city (+5) with
   goods to exchange the first free trader slot (by trade fee weight) is
   filled after the city timer: a ship (type 20) from the river entry or a
   caravan (type 19 with two 21 donkeys) from the land entry. The first
   spawn ends the update; no docks repeats warning 0x13C every 384 calls. */
void TraderSpawnUpdate(const TraderSpawnContext *c,
    const TraderSpawnOperations *o);
