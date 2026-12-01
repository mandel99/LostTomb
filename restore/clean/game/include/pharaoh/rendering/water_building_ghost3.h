#ifndef PHARAOH_RENDERING_WATER_BUILDING_GHOST3_H
#define PHARAOH_RENDERING_WATER_BUILDING_GHOST3_H

#include <stdint.h>

#include "pharaoh/rendering/editor_tool_ghost.h"

typedef struct PharaohWaterGhost3State {
    const PharaohEditorToolGhostContext *tool; /* projection, images, cursor, tint */
    const int32_t *treasury;                    /* current player +0x0C */
    const int32_t *variant;                     /* 0x00BC96DC */
    void *user_data;
    int32_t (*orientation)(void *, int32_t x, int32_t y, int32_t mode); /* 0x0047D060 */
} PharaohWaterGhost3State;

/* Complete typed C translation of Pharaoh.exe 0x0043DF10: size-3 water
   building preview from image group `image_group` plus the variant (0..3);
   invalid sites draw nine red tiles 0x005CFCF0. */
void pharaoh_water_building_ghost3_draw(const PharaohWaterGhost3State *s, int32_t image_group);

#endif
