#ifndef PHARAOH_RENDERING_TEMPLE_ANNEX_DRAW_H
#define PHARAOH_RENDERING_TEMPLE_ANNEX_DRAW_H

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/rendering/image_draw.h"

typedef struct PharaohTempleAnnexPart {
    int32_t on_road;
    int32_t size;
    int32_t dy;
    int32_t dx;
} PharaohTempleAnnexPart;

typedef struct PharaohTempleAnnexDrawContext {
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const PharaohTempleAnnexPart *parts; /* 0x005DF810 */
    const int32_t *orientation_parts; /* 0x005DF78C, eight rows of four */
    const int32_t *god_image_groups; /* 0x005DF778 */
    const PharaohSpriteGroupRecord *groups; /* 0x00F55BB0 */
    PharaohImageDrawContext *draw;
    int32_t map_orientation; /* 0x00BCA2E0 */
    int32_t statue_image_first; /* 0x00F56AFC */
    uint16_t *tint; /* 0x0070E120 */
    void *user_data;
    int32_t (*god_with_status)(void *user_data,int32_t status); /* 0x004C53D0 */
    void (*project_tile)(void *user_data,int32_t x,int32_t y, /* 0x004F0BA0 */
        int32_t *pixel_x,int32_t *pixel_y);
} PharaohTempleAnnexDrawContext;

void pharaoh_temple_complex_draw_annex(
    PharaohTempleAnnexDrawContext *context,int32_t building_id); /*004C0160*/

#endif
