#pragma once
#include "walker/Create.h"
#include "building/TypeQueries.h"

typedef struct WalkerRoadTurnContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8, stride 184 */
    const int32_t *gridBase; /* 0x00BCA2D8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *directions; /* 0x005F80FC */
} WalkerRoadTurnContext;
void WalkerChooseRoadTurn(const WalkerRoadTurnContext *,int32_t); /* 004B21D0 */

typedef struct WalkerFireDispatchContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *burningCount; /* 0x0078D804 */
    const int16_t *burningIds; /* 0x0078DD90 */
    /* Distinct from the burning count above. */
    const int32_t *burningListCount; /* 0x0078D7FC */
    /* Alias of search->bestUnassignedDistance. */
    const int32_t *dispatchCount; /* 0x0078D7F8 */
    FireSearchState *search;
    int16_t *slotWalkers; /* 0x00D04E58 */
} WalkerFireDispatchContext;
int32_t WalkerDispatchToFire(const WalkerFireDispatchContext *,int32_t); /* 0048E5E0 */

typedef struct FloodWalkerSpawnContext {
    const int32_t *suppressed;      /* 0x00605A3C */
    const int16_t *spawnX;         /* 0x00784B74, 8 entries */
    const int16_t *spawnY;         /* 0x00784B84, 8 entries */
    int32_t *poolIndex;            /* 0x00D3B1C4 */
    uint32_t *pool;                 /* 0x00D3B1C8, 100 DWORDs */
    uint32_t *iv1;                  /* 0x00D3B384 */
    uint32_t *iv2;                  /* 0x00D3B380 */
    uint32_t *random1_15;           /* 0x00D3B370 */
    uint32_t *random1_7;            /* 0x00D3B374 */
    uint32_t *random1_3;            /* 0x00D3B378 */
    uint32_t *random2_15;           /* 0x00D3B364 */
    uint32_t *random2_7;            /* 0x00D3B368 */
    uint32_t *random2_3;            /* 0x00D3B36C */
    WalkerCreateContext *create;
    CrtRandom *crtRandom; /* 0x00604950 */
    WalkerQueryRecord *walkers;
} FloodWalkerSpawnContext;
void FloodSpawnWalkers(const FloodWalkerSpawnContext *); /* 004BBC10 */
