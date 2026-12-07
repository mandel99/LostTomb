#ifndef PHARAOH_RENDERING_GRANARY_DRAW_H
#define PHARAOH_RENDERING_GRANARY_DRAW_H

#include "pharaoh/building/type_queries.h"

typedef struct PharaohGranaryDrawContext {
    const PharaohBuildingTypeRecord *buildings;   /* 0x007999D8 */
    const uint8_t *edge_flags;                    /* 0x00B67D1C */
    const int32_t *food_count;                    /* 0x00F53DD8 */
    const int32_t *food_list;                     /* 0x00F53DDC */
    const int32_t *food_pile_image;               /* 0x00F5648C */
    void *user_data;
    void (*determine_available_foods)(void *user_data); /* 0x005596D0 */
    void (*draw_image)(void *user_data, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
} PharaohGranaryDrawContext;

void pharaoh_granary_draw_stores(const PharaohGranaryDrawContext *context,
    int32_t building_id, uint32_t tile, int32_t x, int32_t y); /* 0x00442280 */

#endif
