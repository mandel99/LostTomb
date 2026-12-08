#ifndef PHARAOH_UI_TITLE_MENU_BACKGROUND_H
#define PHARAOH_UI_TITLE_MENU_BACKGROUND_H

#include <stdint.h>
#include "pharaoh/runtime/startup_asset_loading.h"

typedef struct PharaohTitleMenuBackgroundContext {
    PharaohStartupAssetState *asset_state;
    const PharaohStartupAssetOperations *operations;
    uint32_t screen_width;  /* 0x00E38DAC */
    uint32_t screen_height; /* 0x00E38DB0 */
    uint32_t background_image; /* 0x00F55C24 */
    int32_t image_x; /* 0x00E38DA8 */
    int32_t image_y; /* 0x00E38DA4 */
} PharaohTitleMenuBackgroundContext;

typedef struct PharaohTitleMenuRedrawState {
    PharaohTitleMenuBackgroundContext *background;
    uint8_t *redraw_requested;
} PharaohTitleMenuRedrawState;

/* Native entry 0x00520AB0, used by the screen dispatcher for window 0. */
void pharaoh_title_menu_background_draw(
    const PharaohTitleMenuBackgroundContext *context,
    int32_t skip_surface_clear);

/* The window-0 branch extracted from native redraw dispatcher 0x004D71C0.
   The caller resolves the native screen-selection override before entry. */
int32_t pharaoh_title_menu_redraw_window_zero(
    PharaohTitleMenuRedrawState *state, int32_t force_redraw);

#endif
