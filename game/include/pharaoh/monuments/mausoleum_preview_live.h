#ifndef PHARAOH_MAUSOLEUM_PREVIEW_LIVE_H
#define PHARAOH_MAUSOLEUM_PREVIEW_LIVE_H
#include "pharaoh/monuments/mausoleum_projection.h"
#include "pharaoh/building/construction_site_checks.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/rendering/image_draw.h"
typedef struct PharaohMausoleumPreviewLive {
    const PharaohMonumentPlacementContext *placement;
    const PharaohMausoleumProjectionContext *projection;
    const PharaohCityViewState *view;
    const PharaohCityProjectionLookup *lookup;
    const PharaohCityMapBounds *bounds;
    PharaohImageDrawContext *drawing;
    const int32_t *cell,*x,*y,*orientation,*tile_width,*tile_height,*image;
    const int32_t *counts; /* 0x005CFCD4 */
    const int32_t (*positions)[2]; /* 0x005CFCF0 */
} PharaohMausoleumPreviewLive;
void pharaoh_mausoleum_preview_draw_live(const PharaohMausoleumPreviewLive *); /* 0x004DEBE0 */
#endif
