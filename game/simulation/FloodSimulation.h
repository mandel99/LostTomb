#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/RandomGenerator.h"
#include "simulation/FloodSettings.h"

typedef struct BuildingRecord BuildingRecord;

typedef struct FloodList {
    int32_t count;
    union {
        uint8_t reserved[0x0c];
        struct {
            int32_t recedePasses, depth;
            struct FloodWorld *owner;
        };
    };
    union { int32_t head; struct FloodSortedLink *headLink; };
    union { int32_t tail; struct FloodSortedLink *tailLink; };
    union { int32_t cursor; struct FloodTile *cursorTile; };
} FloodList;

typedef struct FloodTile {
    FloodList *list;
    void *sortedLink;
    int32_t gridOffset;
    int32_t x;
    int32_t y;
    int32_t depth;
    uint8_t isFloodplain;
    uint8_t padding[3];
} FloodTile;
_Static_assert(offsetof(FloodTile, isFloodplain) == 0x18,
    "native flood tile floodplain BYTE");

/* Complete typed translation of native initializer 0x004BD310. */
void FloodSimulationInitializeScale(double *simulationScale);
void FloodListConstruct(FloodList *list);
void FloodManagerComputeNextFloodQuality(
    FloodplainSettings *settings,
    const RandomGeneratorContext *random);
int32_t FloodManagerGetFloodQuality(
    const FloodplainSettings *settings,
    const BuildingRecord *buildings,
    int32_t osirisComplexBuildingId,
    int16_t osirisComplexCount); /* 0x004BD590 */
/* The argument is the flood object 0x00D05720 season month field +0x32FB0
   (0x00D386D0), not the calendar month. */
int32_t FloodPreviousMonth(int32_t seasonMonth);
FloodTile *FloodTileInitialize(
    FloodTile *tile, int32_t gridOffset, int32_t x, int32_t y,
    int32_t depth, FloodList *list, uint8_t isFloodplain);
