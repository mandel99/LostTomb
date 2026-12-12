#ifndef PHARAOH_RENDERING_MONUMENT_SPOT_DRAW_H
#define PHARAOH_RENDERING_MONUMENT_SPOT_DRAW_H

#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohMonumentSpotDrawOperations {
    void *user_data;
    /* 0x0053E590 receiver 0x00F55BB0 */
    void (*draw_image)(void *user_data,int32_t image,int32_t x,int32_t y);
} PharaohMonumentSpotDrawOperations;

typedef struct PharaohMonumentSpotGroupDrawContext {
    const PharaohMonumentSpotDrawContext *draw; /* C view of the scripts */
    const PharaohMonumentWorkSpotBinding *sphinx;     /* 0x005C2748 */
    const PharaohMonumentWorkSpotBinding *sun_temple; /* 0x00596080 */
    const PharaohMonumentWorkSpotBinding *library;    /* 0x0059EDE8 */
    const PharaohMonumentWorkSpotBinding *abu_simbel; /* 0x005A8140 */
    const PharaohMonumentWorkSpotBinding *caesareum;  /* 0x005AD210 */
    const PharaohMonumentWorkSpotBinding *lighthouse; /* 0x005B0058 */
    /* Three bindings per royal tomb spot table, in table order. */
    const PharaohMonumentWorkSpotBinding *royal_tomb; /* 0x005BE508 */
    const PharaohBuildingTypeRecord *buildings;       /* 0x007999D8 */
    int32_t (*royal_tomb_spot_table)(void *user_data,int32_t chamber_kind);
    const PharaohMonumentSpotDrawOperations *operations;
    int32_t *library_position_variant;                /* 0x00704DC0 */
} PharaohMonumentSpotGroupDrawContext;

void pharaoh_sphinx_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*0041FFF0*/
void pharaoh_sun_temple_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420050*/
void pharaoh_library_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*004206F0*/
void pharaoh_abu_simbel_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420A30*/
void pharaoh_caesareum_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00420D60*/
void pharaoh_lighthouse_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y); /*00421060*/
void pharaoh_royal_tomb_draw_work_spots(
    PharaohMonumentSpotGroupDrawContext *,int32_t x,int32_t y,
    int32_t building_id); /*00421920*/

#endif
