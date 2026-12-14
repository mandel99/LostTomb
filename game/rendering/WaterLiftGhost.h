#pragma once

#include <stdint.h>

#include "rendering/EditorToolGhost.h"

typedef struct WaterLiftGhostOperations {
    void *userData;
    int32_t (*orientation)(void *, int32_t x, int32_t y, int32_t size, int32_t mode); /* 0x0047CC70 */
    uint8_t (*regionBlocked)(void *, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t mask); /* 0x004893C0 */
    int32_t (*liftImage)(void *, int32_t variant, int32_t mode);   /* 0x00487D30 */
} WaterLiftGhostOperations;

typedef struct WaterLiftGhostState {
    const EditorToolGhostContext *tool; /* projection, images, tool table, cursor */
    const int32_t *treasury;                    /* current player +0x0C */
    const int32_t *liftImageBase;             /* 0x00F56CCC */
    const int32_t *liftVariant;                /* 0x00BC96DC */
    uint8_t *regionBlocked;                    /* 0x00BCA32C */
} WaterLiftGhostState;

/* Complete typed C translation of Pharaoh.exe 0x0043DD70 (first argument
   unused): a size-2 water building preview; water lift images (base..base+11)
   take the lift image for the current variant. Blocked sites (or a treasury
   below -4999) draw four red tiles. */
void WaterLiftGhostDraw(const WaterLiftGhostState *s,
    const WaterLiftGhostOperations *o, int32_t unused, int32_t mode);
