#ifndef PHARAOH_RENDERING_ABU_SIMBEL_DRAW_H
#define PHARAOH_RENDERING_ABU_SIMBEL_DRAW_H

#include <stdint.h>
#include "pharaoh/building/type_queries.h"

/* Part images are the first images of sprite groups 826 and 827. */
typedef struct PharaohAbuSimbelDrawContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    int32_t map_orientation;                    /* 0x00BCA2E0 */
    int32_t part_a_image_first;                 /* 0x00F57584 */
    int32_t part_b_image_first;                 /* 0x00F5758C */
    void *user_data;
    void (*draw_image)(void *user_data, int32_t image,
        int32_t x, int32_t y);                  /* 0x0053E590 */
} PharaohAbuSimbelDrawContext;

void pharaoh_abu_simbel_draw_built_parts(
    const PharaohAbuSimbelDrawContext *context,
    int32_t building_id, int32_t x, int32_t y); /* 0x00401F70 */

#endif
