#ifndef PHARAOH_RENDERING_CITY_RENDER_H
#define PHARAOH_RENDERING_CITY_RENDER_H

#include "pharaoh/runtime/city_view.h"

typedef struct PharaohCityRenderClip {
    int32_t left, right, top, bottom;
} PharaohCityRenderClip;

typedef struct PharaohCityRenderState {
    int32_t camera_x, camera_y, grid_origin;
    uint32_t last_animation_tick;
    uint32_t advance_animation;
    uint32_t highlight_countdown;
} PharaohCityRenderState;

/* Borrow actual scan/clip/animation owners in a live host. Standalone state
 * and clip records are used only without this view. */
typedef struct PharaohCityRenderLiveBindings {
    uint32_t *camera_x,*camera_y,*grid_origin; /*0x0070E478/474/484*/
    int32_t *clip_left,*clip_right,*clip_top,*clip_bottom; /*0x00D3B55C/558/554/550*/
    uint32_t *last_animation_tick,*advance_animation,*highlight_countdown; /*0x0070E3C0/C4,0x00775610*/
    struct PharaohCityGroundScan *scan; /*normalized view of live viewport scalars*/
} PharaohCityRenderLiveBindings;

enum PharaohCityRenderPass {
    PHARAOH_CITY_PASS_BASE, PHARAOH_CITY_PASS_OVERLAY_BASE,
    PHARAOH_CITY_PASS_TOP, PHARAOH_CITY_PASS_OVERLAY_TOP,
    PHARAOH_CITY_PASS_FOOTPRINT, PHARAOH_CITY_PASS_HIGH_WALKERS,
    PHARAOH_CITY_PASS_GRID_VALUES, PHARAOH_CITY_PASS_COUNT
};

typedef struct PharaohCityRenderOperations {
    void *user_data;
    void (*draw_base)(void *user_data);             /* 00430EF0 */
    void (*draw_overlay_base)(void *user_data);     /* 004316F0 */
    void (*draw_top)(void *user_data, int32_t mode); /* 00436B60 */
    void (*draw_overlay_top)(void *user_data);      /* 00439F10 */
    void (*draw_footprint)(void *user_data);        /* 0043B630 */
    void (*draw_high_walkers)(void *user_data, int32_t mode); /* 00439740 */
    void (*draw_grid_values)(void *user_data);      /* 0043E300 */
    /* Null entries retain the shared context. */
    void *pass_user_data[PHARAOH_CITY_PASS_COUNT];
} PharaohCityRenderOperations;

typedef struct PharaohCityRenderContext {
    PharaohCityRenderState *state;
    PharaohCityRenderClip *clip;
    const PharaohCityViewportGeometry *viewport;
    const PharaohCityViewState *view;
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    /* The saved camera the current-view entry renders from. */
    const int32_t *saved_camera_x; /* 0x00BCA2BC */
    const int32_t *saved_camera_y; /* 0x00BCA2C0 */
    const uint32_t *current_tick; /* 0x00E92E0C */
    const int32_t *overlay; /* 0x00E94E0C */
    const uint8_t *alternate_base; /* native 0x006DE515; keep its exact byte test */
    const int32_t *screen_width, *screen_height; /* 0x00E38DB0/E38DAC */
    const PharaohCityRenderOperations *operations;
    const PharaohCityRenderLiveBindings *live;
} PharaohCityRenderContext;

/* Complete native00430D30/004DDDC0 controllers. Rendering endpoints must be
 * supplied by their C owners; these entrypoints do not supply missing passes. */
void pharaoh_city_render(PharaohCityRenderContext *context,
    int32_t camera_x, int32_t camera_y, int32_t grid_origin);
void pharaoh_city_render_current_view(PharaohCityRenderContext *context);
/* Require every genuine pass reached by the current Native branch. */
int32_t pharaoh_city_render_bound_for_current_mode(const PharaohCityRenderContext *);
void pharaoh_city_render_sync_viewport(const PharaohCityRenderContext *);

#endif
