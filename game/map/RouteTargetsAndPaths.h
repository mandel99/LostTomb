#pragma once
#include <stdint.h>
#include <stddef.h>
#include "map/AnimalRouting.h"
#include "map/TerrainQueries.h"
#include "core/MemoryFill.h"

typedef struct RoutePathBindings {
    const int32_t *distance; /* 0x00EED760 */
    const int32_t *origin; /* 0x00BCA2D8 */
    int32_t *source; /* 0x00EAE004 */
    const int32_t *neighbors; /* 0x005F80FC, eight signed offsets; table bound from image */
    uint8_t *reversePath; /* 0x00F533C8, 500 bytes */
    uint8_t (*routes)[500]; /* 0x00C8AD38, 1000 slots */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint32_t *randomState; /* 0x00D3B374 */
    const uint8_t *tileRandom; /* 0x00ACF85C */
} RoutePathBindings;

/* 0x00519E30 */
int32_t MapRouteFindRoad(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x0051B220 */
int32_t MapRouteFindCitizenFallback(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x005190A0 */
int32_t MapRouteFindLandFallback(const AnimalRoutingContext *c,int32_t x,int32_t y,const int32_t *targets,int32_t count);
/* 0x0051B400 */
int32_t MapRouteBuildLand(const RoutePathBindings *c,int32_t directions,int32_t slot,int32_t toX,int32_t toY,int32_t x,int32_t y);
/* 0x0051DC10 */
int32_t MapRouteBuildWater(const RoutePathBindings *c,int32_t slot,int32_t toX,int32_t toY,int32_t x,int32_t y,int32_t mode);
