#pragma once

#include <stdint.h>
#include "building/ModelTypes.h"
#include "building/BuildingRecord.h"
#include "walker/WalkerRecord.h"

/* Native state for the monument guild walker spawners 0x004612C0,
   0x00461490, 0x004615D0 and 0x00461720. Callees owned elsewhere are
   host-bound operations. */
typedef struct GuildSpawnContext {
    BuildingRecord *buildings;            /* 0x007999D8, stride 0x108 */
    WalkerRecord *walkers;              /* 0x00BCD5F8, stride 0x184 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const int32_t *roadX;         /* 0x00D3B4E4 */
    const int32_t *roadY;         /* 0x00D3B4E0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    void *user;
    int32_t (*hasRoadAccess)(void *user, int32_t x, int32_t y, int32_t size); /* 0x00480180 */
    void (*spawnFloodplainWalker)(void *user, int32_t buildingId);           /* 0x00467220 */
    int32_t (*createWalker)(void *user, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction);                                                      /* 0x004B4800 */
    void (*setPatrolTarget)(void *user, int32_t walkerId);                   /* 0x004B1DF0 */
    void (*detachSlotLink)(void *user, int32_t walkerId);                    /* 0x004B3250 */
    int32_t (*findMonumentJob)(void *user, int32_t x, int32_t y, int32_t walkerId); /* 0x004BC140 */
    int32_t (*findPaintTask)(void *user, int32_t x, int32_t y, int32_t walkerId);   /* 0x004BC2E0 */
    int32_t (*findLampTask)(void *user, int32_t x, int32_t y, int32_t walkerId);    /* 0x004BC3B0 */
} GuildSpawnContext;

/* 0x004612C0: walker type 0x4F, needs 400 stock at +0x54 and a monument job. */
void GuildSpawnMonumentWorker(GuildSpawnContext *c, int32_t buildingId);
/* 0x00461490: walker type 0x51. */
void GuildSpawnStonemason(GuildSpawnContext *c, int32_t buildingId);
/* 0x004615D0: walker type 0x50, also clears the stored loads. */
void GuildSpawnBricklayer(GuildSpawnContext *c, int32_t buildingId);
/* 0x00461720: artisan walker type 0x6C with paint/lamp tasks. */
void GuildSpawnArtisan(GuildSpawnContext *c, int32_t buildingId);
