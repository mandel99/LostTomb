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
    const int32_t *cell,*x,*y,*orientation,*tile_width,*tile_height,*image; /* 0x00BCA300, 0x00BCA304, 0x00BCA308, 0x00BCA2E0, 0x0070E45C, 0x0070E44C, 0x00F56BE4 */
    const int32_t *counts; /* 0x005CFCD4 */
    const int32_t (*positions)[2]; /* 0x005CFCF0 */
} PharaohMausoleumPreviewLive;
void pharaoh_mausoleum_preview_draw_live(const PharaohMausoleumPreviewLive *); /* 0x004DEBE0 */
#endif
