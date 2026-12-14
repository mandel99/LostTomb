#pragma once

#include <stdint.h>

#include "building/TypeQueries.h"

/* Bind these to the canonical owners named in the comments. */
typedef struct EarthquakeTileOperations {
    void *userData;
    void (*destroyByFire)(void *, int32_t building, uint8_t origin);   /* 0x0046D100 */
    void (*destroyLinked)(void *, int32_t building, int32_t burn);      /* 0x004695D0 */
    void (*sound)(void *, int32_t effect);                               /* 0x0053B090 */
    void (*setFaultImage)(void *, int32_t x, int32_t y, int32_t value); /* 0x004798E0 */
    void (*refreshGardens)(void *);                                     /* 0x00476530 */
    void (*refreshRoads)(void *);                                       /* 0x0047B570 */
    void (*refreshPaved)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode); /* 0x00475720 */
    void (*routingCitizen)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t mode); /* 0x00516F90 */
    void (*routingNoncitizen)(void *, int32_t x0, int32_t y0, int32_t x1, int32_t y1);  /* 0x005173A0 */
    void (*routingWalls)(void *);                                       /* 0x005178E0 */
    void (*spawnDust)(void *, int32_t x, int32_t y, int32_t size, uint8_t collapse); /* 0x0048C0E0 */
} EarthquakeTileOperations;

typedef struct EarthquakeTileState {
    BuildingTypeRecord *buildings;
    const int16_t *buildingIds;           /* 0x00B4E6FC */
    uint32_t *terrain;                     /* 0x00AF598C */
    const int32_t *gridStart;             /* 0x00BCA2D8 */
    const int32_t *mapWidth, *mapHeight; /* 0x00BCA2D0/0x00BCA2D4 */
} EarthquakeTileState;

/* Complete typed C translation of Pharaoh.exe 0x0044BD50: an earthquake
   destroys the building on (x, y) (state 5), clears the terrain and opens a
   fault, then refreshes images and routing around it. */
void EarthquakeBreakTile(const EarthquakeTileState *s,
    const EarthquakeTileOperations *o, int32_t x, int32_t y);
