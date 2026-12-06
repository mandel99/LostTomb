#ifndef PHARAOH_MAP_DESIRABILITY_REBUILD_H
#define PHARAOH_MAP_DESIRABILITY_REBUILD_H

#include <stdint.h>

#include "pharaoh/map/desirability_rings.h"

typedef struct PharaohDesirabilityRebuildContext {
    const PharaohDesirabilityRingContext *rings;
    const uint8_t *buildings;        /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building; /* 0x0078D790 */
    const uint8_t *models;           /* 0x00705EA4, stride 40 */
    const uint32_t *terrain;         /* 0x00AF598C */
    uint8_t *footprint;              /* 0x00B285CC */
    const int32_t *grid_row_skip;    /* 0x00BCA2DC */
} PharaohDesirabilityRebuildContext;

/* 0x00481830: add a value that falls by step_size every step rings over range
   (clamped to 6) rings around a size footprint. */
void pharaoh_map_desirability_add_building(const PharaohDesirabilityRingContext *c,
    int32_t x, int32_t y, int32_t size, int32_t value, int32_t step, int32_t step_size,
    int32_t range);
/* 0x0046A0C0: clear the 0xCB10-byte grid and add every active building. */
void pharaoh_map_desirability_rebuild_buildings(const PharaohDesirabilityRebuildContext *c);
/* 0x0046A140: add terrain contributions (models 0x26, 10, 0x27 and the
   0x1000 terrain value -2/1/1/2); clears stale footprint bit 0x80. */
void pharaoh_map_desirability_add_terrain(const PharaohDesirabilityRebuildContext *c);

/* 0x00481540: weighted share (0..100, truncated) of ring tiles whose terrain
   matches mask; ring r weighs 100/r. rings == 0 divides 0 by 0 natively. */
int32_t pharaoh_map_ring_terrain_score(const PharaohDesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings, uint32_t mask);
/* 0x00481690: pharaoh_map_ring_terrain_score with mask 0x800. */
int32_t pharaoh_map_ring_terrain_score_800(const PharaohDesirabilityRingContext *c,
    const uint32_t *terrain, int32_t x, int32_t y, int32_t rings);

#endif
