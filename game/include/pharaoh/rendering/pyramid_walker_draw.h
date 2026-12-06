#ifndef PHARAOH_RENDERING_PYRAMID_WALKER_DRAW_H
#define PHARAOH_RENDERING_PYRAMID_WALKER_DRAW_H

#include "pharaoh/monuments/stages.h"
#include "pharaoh/runtime/city_view.h"

typedef struct PharaohPyramidWalkerDrawContext {
    const PharaohWalkerQueryRecord *walkers;
    const PharaohBuildingTypeRecord *buildings;
    const PharaohCityViewState *view;
    const PharaohCityProjectionLookup *projection; /* 0x0070E40C */
    const PharaohCityMapBounds *bounds;           /* 0x00BCA2E8 */
    const PharaohMonumentCoordinateTables *tables; /* C tables for 004F08C0 */
    const uint32_t *pyramid_style;                /* 0x005E4EF4 */
    const uint32_t *anchor_orientation;           /* 0x00E94E04 */
} PharaohPyramidWalkerDrawContext;

void pharaoh_pyramid_walker_pixel_offset(PharaohPyramidWalkerDrawContext *,
    int32_t walker_id,int32_t *x,int32_t *y); /*004F0D30*/

#endif
