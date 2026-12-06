#ifndef PHARAOH_RENDERING_WATER_LIFT_GHOST_H
#define PHARAOH_RENDERING_WATER_LIFT_GHOST_H

#include <stdint.h>

#include "pharaoh/rendering/editor_tool_ghost.h"

typedef struct PharaohWaterLiftGhostOperations {
    void *user_data;
    int32_t (*orientation)(void *, int32_t x, int32_t y, int32_t size, int32_t mode); /* 0x0047CC70 */
    uint8_t (*region_blocked)(void *, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t mask); /* 0x004893C0 */
    int32_t (*lift_image)(void *, int32_t variant, int32_t mode);   /* 0x00487D30 */
} PharaohWaterLiftGhostOperations;

typedef struct PharaohWaterLiftGhostState {
    const PharaohEditorToolGhostContext *tool; /* projection, images, tool table, cursor */
    const int32_t *treasury;                    /* current player +0x0C */
    const int32_t *lift_image_base;             /* 0x00F56CCC */
    const int32_t *lift_variant;                /* 0x00BC96DC */
    uint8_t *region_blocked;                    /* 0x00BCA32C */
} PharaohWaterLiftGhostState;

/* Complete typed C translation of Pharaoh.exe 0x0043DD70 (first argument
   unused): a size-2 water building preview; water lift images (base..base+11)
   take the lift image for the current variant. Blocked sites (or a treasury
   below -4999) draw four red tiles. */
void pharaoh_water_lift_ghost_draw(const PharaohWaterLiftGhostState *s,
    const PharaohWaterLiftGhostOperations *o, int32_t unused, int32_t mode);

#endif
