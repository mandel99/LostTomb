#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Warship action helpers called from 0x004A7030. */
typedef struct WarshipHelpersLive {
    void *userData;
    uint32_t (*waterTileNextTo)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    void (*updateBoatSpeed)(void *,int32_t,int32_t); /* 0x004A5680 */
    int32_t (*orderRank)(void *,int32_t); /* 0x004069E0 */
    int32_t (*findBestDock)(void *,int32_t); /* 0x00406A30 */
    void (*assignDock)(void *,int32_t); /* 0x004A45D0 */
    void (*enqueue)(void *,int32_t,int32_t); /* 0x004A4340 */
    int32_t (*findEnemy)(void *,int32_t,int32_t); /* 0x004BCAE0 */
    int32_t (*fireProjectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    int32_t (*nearestEnemy)(void *,int32_t,int32_t); /* 0x004BCD60 */
    uint8_t (*targetDirection)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    uint8_t (*generalDirection)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CBA0 */
    int32_t *resultX; /* 0x00D3B4E4 */
    int32_t *resultY; /* 0x00D3B4E0 */
    const int32_t *walkerTypeStats; /* 0x007090D0, 56-byte entries */
    const uint8_t *routeBytes; /* 0x00C8AD38, 500 bytes per slot */
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} WarshipHelpersLive;
void WarshipWaitAtWharfLive(const WarshipHelpersLive *c,int32_t walkerId,int32_t *moving); /* 0x004A58E0 */
void WarshipReturnToDockLive(const WarshipHelpersLive *c,int32_t walkerId,int32_t *moving); /* 0x004A6B40 */
void WarshipFireAtEnemyLive(const WarshipHelpersLive *c,int32_t walkerId); /* 0x004A6BF0 */
void WarshipFaceEnemyLive(const WarshipHelpersLive *c,int32_t walkerId); /* 0x004A6CC0 */
uint32_t WalkerPeekRouteDirectionLive(const WarshipHelpersLive *c,int32_t walkerId); /* 0x004B3340 */
