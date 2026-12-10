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
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *tile_height,*tile_width; /* 0x0070E44C, 0x0070E45C */
    const int32_t *anchor,*origin,*anchor_x,*anchor_y; /* 0x00BCA300, 0x00BCA2D8, 0x00BCA304, 0x00BCA308 */
    const int32_t *map_x,*map_y; /* 0x00BCA2E8, 0x00BCA2EC */
    int32_t *scratch_cell; /* 0x00BC9768 */
    const uint32_t *terrain; /* 0x00AF598C; adjacent native cells valid */
    const int32_t (*cell_offsets)[2]; /* 0x005CC8C0 */
    const int32_t (*pixel_offsets)[2]; /* 0x005CFCF0 */
    const int32_t *base_indices,*special_indices; /* 0x005E44D0, 0x00603258; preceding seven entries accessible */
    const int32_t *mask_image; /* 0x00F56BE4 */
    uint8_t (*accept)(void *object,uint32_t terrain,int32_t part); /* vtable+10; AL */
} PharaohPlacementPreviewLive;
void pharaoh_monument_preview_parts_live(const PharaohPlacementPreviewLive *,void *object,
    const PharaohProjectionRecord *parts,int32_t count); /* 004E5490 */
/* Base monument preview, vtable slot 3 of 0x0056F690 and 0x00570198: the
   single part stored at object+0x0C. */
void pharaoh_monument_base_preview_live(const PharaohPlacementPreviewLive *,void *object); /* 004E5300 */
void pharaoh_monument_preview_special_parts_live(const PharaohPlacementPreviewLive *,void *object,
    const int32_t *special_part, const PharaohProjectionRecord *parts,int32_t count); /* 00545FC0; special_part aliases object+50 */

typedef struct PharaohPyramidPreviewPartLive { int32_t x,y,index,reserved; } PharaohPyramidPreviewPartLive;
_Static_assert(sizeof(PharaohPyramidPreviewPartLive)==16,"native preview part stride");
typedef struct PharaohPyramidDrawPreviewLive {
    const PharaohPlacementPreviewLive *placement;
    const PharaohPyramidPreviewContext *preview;
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *style,*tool; /* 0x005E4EF4, 0x005E6970 */
    const int32_t *double_width,*double_height; /* 0x0070E458, 0x0070E448 */
    const int32_t *sample_count; /* 0x005CFCDC */
    const PharaohPyramidPreviewPartLive *parts,*mastaba_parts; /* 0x005E6974, 0x005F1D74 */
    const int32_t *complex_offsets; /* 0x005F5D08 */
} PharaohPyramidDrawPreviewLive;
void pharaoh_pyramid_draw_preview_live(const PharaohPyramidDrawPreviewLive *); /* 004EDBB0 */
typedef struct PharaohTempleUpgradePreviewLive {
    const PharaohPlacementPreviewLive *placement;
    const uint8_t *players; /* 0x00EA1870, stride 49D8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int16_t *building_ids,*walker_ids; /* 0x00B4E6FC, 0x00B350DC */
    const int32_t *image_ids; /* 0x00B7482C */
    const int32_t *base_image_a,*base_image_b,*upgrade_image; /* 0x00F56D8C, 0x00F56D84, 0x00F56DAC */
    const int32_t *sample_count,*sample_offsets; /* 0x005CFCE0, 0x005CFE10 */
    uint16_t *tint; /* 0x0070E120; aliases draw->tint */
    const PharaohUpperSpriteDrawContext *upper;
} PharaohTempleUpgradePreviewLive;
void pharaoh_temple_upgrade_draw_preview_live(const PharaohTempleUpgradePreviewLive *,int32_t tool); /* 004C2F50 */
#endif
