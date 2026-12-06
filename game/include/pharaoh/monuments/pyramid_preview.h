#ifndef PHARAOH_MONUMENTS_PYRAMID_PREVIEW_H
#define PHARAOH_MONUMENTS_PYRAMID_PREVIEW_H
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/map/terrain_queries.h"

typedef struct PharaohPyramidPreviewContext {
    PharaohMapSurfaceContext *surface;
    const int32_t *tool;                          /* 0x005E6970 */
    const uint32_t *piece_counts;                 /* 0x0056F7D8 */
    const uint32_t *style_five_piece_counts;      /* 0x0056F7EC */
    const int32_t *piece_offsets;                 /* 0x0056FE30 144 entries */
    const int32_t (*style_five_piece_xy)[2];      /* 0x0056FD10 36 pairs */
    const int32_t *sample_offsets;                /* 0x005CFE10 four orientations x36 */
    const uint32_t *strip_counts;                 /* 0x00570094 */
    const uint32_t *style_five_strip_counts;      /* 0x005700A8 */
    const int32_t *strip_offsets;                 /* 0x005700B4 */
    const int32_t *style_five_strip_offsets;      /* 0x005700C8 */
    const int32_t *radius_by_tool;                /* 0x005F5D1C */
    uint32_t *selected_tile;                      /* 0x00BCA2C4 */
    uint32_t *anchor_tile;                        /* 0x00BCA300 */
    int32_t *anchor_x;                            /* 0x00BCA304 */
    int32_t *anchor_y;                            /* 0x00BCA308 */
} PharaohPyramidPreviewContext;

/* Complete004ECEC0, logical AL result. Every known native consumer tests AL
   or NEG AL; incidental EAX high bits are not exposed as a C result.
   Surface fields alias actual style5E4EF4, orientationBCA2E0, count5CFCDC,
   map originBCA2D8, complex offsets5F5D08 and placementEAAE84. */
uint8_t pharaoh_pyramid_preview_is_allowed(const PharaohPyramidPreviewContext *,
    uint32_t center,int32_t tool,uint32_t *failure_flags);
/* Complete callback004ED2D0 and parent004ED330. The ring bridge calls this
   actual C predicate, then publishes the chosen anchor; no placeholder. */
uint8_t pharaoh_pyramid_preview_try_tile(const PharaohPyramidPreviewContext *,
    uint32_t tile);
void pharaoh_pyramid_preview_find_place(const PharaohPyramidPreviewContext *);
#endif
