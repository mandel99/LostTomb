#ifndef PHARAOH_RENDERING_OBELISK_DRAW_H
#define PHARAOH_RENDERING_OBELISK_DRAW_H

#include "pharaoh/rendering/monument_spot_draw.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohObeliskDrawContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohMonumentSpotDrawContext *spot_draw;
    const PharaohMonumentWorkSpotBinding *small_spots; /* 0x00586B08 */
    const PharaohMonumentWorkSpotBinding *large_spots; /* 0x0058FE48 */
    const PharaohMonumentSpotDrawOperations *operations;
    int32_t ground_image_first; /* value of 0x00F56D74 */
} PharaohObeliskDrawContext;

void pharaoh_obelisk_draw_overlay(const PharaohObeliskDrawContext *context,
    int32_t building_id, int32_t x, int32_t y); /* 0x004E5E90 */

#endif
