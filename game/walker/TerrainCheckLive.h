#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include <stdint.h>
typedef struct TerrainCheckLive {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *directionOffsets; /* 0x005F80FC */
    const int16_t *buildingIds; /* 0x00B4E6FC */
    const uint32_t *terrain; /* 0x00AF598C */
    const int8_t *boatRoutes; /* 0x00ED4140 */
    const int8_t *militaryRoutes; /* 0x00EC7630 */
    const int8_t *restrictedRoutes; /* 0x00EBAB20 */
    const int8_t *landRoutes; /* 0x00EE0C50 */
    const uint8_t *tick; /* 0x0078D7CC */
    const int32_t *mapOrigin; /* 0x00BCA2D8 */
    const int32_t *mode; /* 0x00BCD5E8 */
    void *user;
    void (*heat)(void *,int32_t,int32_t); /* 0x004690F0 */
    void (*nearest)(void *,int32_t *,int32_t *); /* 0x004AD880 */
    void (*detachTile)(void *,int32_t); /* 0x004B5420 */
    void (*attachTile)(void *,int32_t); /* 0x004B52F0 */
    void (*detachSlot)(void *,int32_t); /* 0x004B3250 */
    int32_t (*findFerry)(void *,int32_t,int32_t); /* 0x004B3470 */
    /* The queues start at 0x00EAAF68, 224 bytes apart. */
    int32_t (*queueFull)(void *,uint8_t); /* 0x004F6650 */
    void (*queuePush)(void *,uint8_t,int32_t *); /* 0x004F65B0 */
    void (*routeStep)(void *,int32_t); /* 0x004B33D0 */
    void (*moveNext)(void *,int32_t); /* 0x004B3C60 */
} TerrainCheckLive;
void WalkerCheckNextTerrainLive(const TerrainCheckLive *context,int32_t id); /* 004B3530 */
