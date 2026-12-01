#ifndef PHARAOH_PLACEMENT_PREVIEW_LIVE_H
#define PHARAOH_PLACEMENT_PREVIEW_LIVE_H
#include "pharaoh/core/record_geometry.h"
#include "pharaoh/runtime/city_view.h"
#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/monuments/pyramid_preview.h"
#include "pharaoh/monuments/pyramid_tile_query.h"
#include "pharaoh/rendering/upper_sprite_draw.h"

typedef struct PharaohPlacementPreviewLive {
    const PharaohCityViewState *view;
    const PharaohCityProjectionLookup *projection;
    const PharaohMapGridGeometry *geometry;
    PharaohImageDrawContext *draw;
    const int32_t *orientation; /* BCA2E0 */
    const int32_t *tile_height,*tile_width; /* 70E44C,70E45C */
    const int32_t *anchor,*origin,*anchor_x,*anchor_y; /* BCA300, BCA2D8, BCA304/308 */
    const int32_t *map_x,*map_y; /* BCA2E8/EC */
    int32_t *scratch_cell; /* BC9768 */
    const uint32_t *terrain; /* AF598C; adjacent native cells valid */
    const int32_t (*cell_offsets)[2]; /* 5CC8C0 */
    const int32_t (*pixel_offsets)[2]; /* 5CFCF0 */
    const int32_t *base_indices,*special_indices; /* 5E44D0,603258; preceding seven entries accessible */
    const int32_t *mask_image; /* F56BE4 */
    uint8_t (*accept)(void *object,uint32_t terrain,int32_t part); /* vtable+10; AL */
} PharaohPlacementPreviewLive;
void pharaoh_monument_preview_parts_live(const PharaohPlacementPreviewLive *,void *object,
    const PharaohProjectionRecord *,int32_t count); /* 004E5490 */
void pharaoh_monument_preview_special_parts_live(const PharaohPlacementPreviewLive *,void *object,
    const int32_t *special_part, const PharaohProjectionRecord *,int32_t count); /* 00545FC0; special_part aliases object+50 */

typedef struct PharaohPyramidPreviewPartLive { int32_t x,y,index,reserved; } PharaohPyramidPreviewPartLive;
_Static_assert(sizeof(PharaohPyramidPreviewPartLive)==16,"native preview part stride");
typedef struct PharaohPyramidDrawPreviewLive {
    const PharaohPlacementPreviewLive *placement;
    const PharaohPyramidPreviewContext *preview;
    const uint8_t *players; /* EA1870 stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    const int32_t *style,*tool; /* 5E4EF4,5E6970 */
    const int32_t *double_width,*double_height; /* 70E458,70E448 */
    const int32_t *sample_count; /* 5CFCDC */
    const PharaohPyramidPreviewPartLive *parts,*mastaba_parts; /* 5E6974,5F1D74 */
    const int32_t *complex_offsets; /* 5F5D08 */
} PharaohPyramidDrawPreviewLive;
void pharaoh_pyramid_draw_preview_live(const PharaohPyramidDrawPreviewLive *); /* 004EDBB0 */
typedef struct PharaohTempleUpgradePreviewLive {
    const PharaohPlacementPreviewLive *placement;
    const uint8_t *players; /* EA1870, stride 49D8 */
    const int32_t *current_player; /* EAAC28 */
    const PharaohBuildingTypeRecord *buildings; /* 7999D8 */
    const int16_t *building_ids,*walker_ids; /* B4E6FC,B350DC */
    const int32_t *image_ids; /* B7482C */
    const int32_t *base_image_a,*base_image_b,*upgrade_image; /* F56D8C,F56D84,F56DAC */
    const int32_t *sample_count,*sample_offsets; /* 5CFCE0,5CFE10 */
    uint16_t *tint; /* 70E120; aliases draw->tint */
    const PharaohUpperSpriteDrawContext *upper;
} PharaohTempleUpgradePreviewLive;
void pharaoh_temple_upgrade_draw_preview_live(const PharaohTempleUpgradePreviewLive *,int32_t tool); /* 004C2F50 */
#endif
