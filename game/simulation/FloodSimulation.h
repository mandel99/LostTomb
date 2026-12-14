#pragma once

#include <stdint.h>

#include "runtime/RandomGenerator.h"
#include "simulation/FloodSettings.h"

typedef struct BuildingTypeRecord BuildingTypeRecord;

typedef struct FloodList {
    int32_t count;
    union {
        uint8_t reserved04[0x0c];
        struct { uint32_t native04; uint8_t reserved08[8]; };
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

/* Complete typed translation of native initializer 0x004BD310. */
void FloodSimulationInitializeScale(double *simulationScale);
void FloodListConstruct(FloodList *list);
void FloodManagerComputeNextFloodQuality(
    FloodplainSettings *settings,
    const RandomGeneratorContext *random);
int32_t FloodManagerGetFloodQuality(
    const FloodplainSettings *settings,
    const BuildingTypeRecord *buildings,
    int32_t osirisComplexBuildingId,
    int16_t osirisComplexCount); /* 0x004BD590 */
/* The month is the flood object 0x00D05720 field +0x32FB0 (0x00D386D0). */
int32_t FloodPreviousMonth(int32_t currentMonth);
FloodTile *FloodTileInitialize(
    FloodTile *tile, int32_t gridOffset, int32_t x, int32_t y,
    int32_t depth, FloodList *list, uint8_t isFloodplain);
