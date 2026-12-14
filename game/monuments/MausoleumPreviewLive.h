#pragma once
#include "monuments/MausoleumProjection.h"
#include "building/ConstructionSiteChecks.h"
#include "runtime/CityView.h"
#include "rendering/ImageDraw.h"
typedef struct MausoleumPreviewLive {
    const MonumentPlacementContext *placement;
    const MausoleumProjectionContext *projection;
    const CityViewState *view;
    const CityProjectionLookup *lookup;
    const CityMapBounds *bounds;
    ImageDrawContext *drawing;
    const int32_t *cell,*x,*y,*orientation,*tileWidth,*tileHeight,*image; /* 0x00BCA300, 0x00BCA304, 0x00BCA308, 0x00BCA2E0, 0x0070E45C, 0x0070E44C, 0x00F56BE4 */
    const int32_t *counts; /* 0x005CFCD4 */
    const int32_t (*positions)[2]; /* 0x005CFCF0 */
} MausoleumPreviewLive;
void MausoleumPreviewDrawLive(const MausoleumPreviewLive *); /* 0x004DEBE0 */
