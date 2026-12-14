#pragma once

#include <stdint.h>

#include "editor/Validation.h"
#include "map/NativeLeafQueries.h"

enum { AnimalRoutingQueueLength = 0xcb10 };

/* Shared routing scratch of the noncitizen/animal and weighted searches. */
typedef struct AnimalRoutingContext {
    int32_t *distance;          /* 0x00EED760, 0xCB10 DWORDs */
    int32_t *queue;             /* 0x00F203A0, 0xCB10 DWORDs (ring) */
    int32_t *source;            /* 0x00EAE004 */
    int32_t *queueTail;        /* 0x00EAE008 */
    int32_t *queueHead;        /* 0x00EAE00C */
    int32_t *searchCount;      /* 0x00EADFD4 */
    int32_t *weightedCount;    /* 0x00EADFD8 */
    const int8_t *landRoutes;  /* 0x00EE0C50, signed route-cost bytes */
    const int8_t *citizenRoutes; /* 0x00EC7630 */
    const int16_t *buildingGrid; /* 0x00B4E6FC */
    const int32_t *gridOrigin; /* 0x00BCA2D8 */
    const WaterTargetContext *fighting; /* 0x0051AFA0/0x0051AFF0 */
    /* Ring search 0x004EB4C0. */
    const int32_t *mapWidth;   /* 0x00BCA2D0 */
    const int32_t *mapHeight;  /* 0x00BCA2D4 */
    int32_t *cursor;            /* 0x00BC9768 */
    const uint8_t *blocked;     /* 0x00AC2D4C */
    const uint32_t *terrain;    /* mapTerrainGrid */
    const EditorTerrainKindContext *terrainKind;
} AnimalRoutingContext;

/* 0x005181C0: breadth-first land reachability from (x, y) to (destX,
 * destY); EAX is 0/1. */
uint32_t MapRoutingAnimalCanTravel(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t destX, int32_t destY);
/* 0x0051A420: citizen-grid distance fill. buildingId == 0 selects the
 * weighted cheapest-first search bounded by maxSteps; EAX is 0/1. */
uint32_t MapRoutingWeightedDistances(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t destX, int32_t destY, int32_t buildingId, int32_t maxSteps);
/* 0x004EB4C0: shrinking square rings around (x, y) for a free tile of the
 * requested terrain kind that is reachable from (x, y). */
uint32_t MapFindReachableAnimalTile(
    const AnimalRoutingContext *c, int32_t x, int32_t y,
    int32_t radius, int32_t *outX, int32_t *outY, int8_t terrainMode);
