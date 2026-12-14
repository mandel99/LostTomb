#pragma once

#include <stdint.h>

#include "rendering/EditorToolGhost.h"

typedef struct WaterGhost3State {
    const EditorToolGhostContext *tool; /* projection, images, cursor, tint */
    const int32_t *treasury;                    /* current player +0x0C */
    const int32_t *variant;                     /* 0x00BC96DC */
    void *userData;
    int32_t (*orientation)(void *, int32_t x, int32_t y, int32_t mode); /* 0x0047D060 */
} WaterGhost3State;

/* Complete typed C translation of Pharaoh.exe 0x0043DF10: size-3 water
   building preview from image group `imageGroup` plus the variant (0..3);
   invalid sites draw nine red tiles 0x005CFCF0. */
void WaterBuildingGhost3Draw(const WaterGhost3State *s, int32_t imageGroup);
