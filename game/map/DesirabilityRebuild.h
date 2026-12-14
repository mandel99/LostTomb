#pragma once

#include <stdint.h>

#include "building/ModelTypes.h"
#include "map/DesirabilityRings.h"
#include "building/BuildingRecord.h"

typedef struct DesirabilityRebuildContext {
    const DesirabilityRingContext *rings;
    const BuildingRecord *buildings;        /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding; /* 0x0078D790 */
    const BuildingModelRecord *models; /* 0x00705EA4 */
    const uint32_t *terrain;         /* 0x00AF598C */
    uint8_t *footprint;              /* 0x00B285CC */
    const int32_t *gridRowSkip;    /* 0x00BCA2DC */
} DesirabilityRebuildContext;

/* 0x00481830: add a value that falls by stepSize every step rings over range
   (clamped to 6) rings around a size footprint. */
void MapDesirabilityAddBuilding(const DesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t value, int32_t step, int32_t stepSize,
    int32_t range);
/* 0x0046A0C0: clear the 0xCB10-byte grid and add every active building. */
void MapDesirabilityRebuildBuildings(const DesirabilityRebuildContext *c);
/* 0x0046A140: add terrain contributions (models 0x26, 10, 0x27 and the
   0x1000 terrain value -2/1/1/2); clears stale footprint bit 0x80. */
void MapDesirabilityAddTerrain(const DesirabilityRebuildContext *c);

/* 0x00481540: weighted share (0..100, truncated) of ring tiles whose terrain
   matches mask; ring r weighs 100/r. rings == 0 divides 0 by 0 natively. */
int32_t MapRingTerrainScore(const DesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings, uint32_t mask);
/* 0x00481690: MapRingTerrainScore with mask 0x800. */
int32_t MapRingMeadowScore(const DesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings);
