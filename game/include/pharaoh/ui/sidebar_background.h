#ifndef PHARAOH_UI_SIDEBAR_BACKGROUND_H
#define PHARAOH_UI_SIDEBAR_BACKGROUND_H
#include <stdint.h>

typedef struct PharaohSidebarBackgroundState {
    const int32_t *screen_width; /* 0x00E38DB0 */
    const int32_t *screen_height; /* 0x00E38DAC */
    const int32_t *hit_height; /* 0x00E38D98 */
    const int32_t *sidebar_x; /* 0x00F53F64 */
    const int32_t *collapsed_x; /* 0x00F53F60 */
    const int32_t *collapsed; /* 0x00F53F78 */
    const int32_t *editor_active; /* 0x00605A3C */
    const int32_t *game_image_base; /* 0x00F567E4 */
    const int32_t *editor_image_base; /* 0x00F55C64 */
    const int32_t *body_font; /* 0x00F56F8C */
    const int32_t *origin_x; /* 0x00E38DA8 */
    const int32_t *origin_y; /* 0x00E38DA4 */
    uint8_t *ui_redraw; /* 0x00E38DC9 */
} PharaohSidebarBackgroundState;

typedef struct PharaohSidebarBackgroundOperations {
    void *user_data;
    void (*draw_sprite)(void *,int32_t image,int32_t x,int32_t y); /* 0x0053E590 */
    void (*fill_bottom)(void *,int32_t x,int32_t y,int32_t width,int32_t height,int32_t color); /* 0x004CD9D0 */
    void (*fill_editor)(void *,int32_t x,int32_t y,int32_t width,int32_t height,int32_t color); /* 0x004CDA40 */
    void (*draw_buttons)(void *); /* 0x0051EC90 */
    void (*draw_0051ed30)(void *,int32_t force,int32_t x); /* 0x0051ED30 */
    void (*draw_0051edd0)(void *,int32_t force,int32_t x); /* 0x0051EDD0 */
    void (*draw_0051efb0)(void *,int32_t force); /* 0x0051EFB0 */
    void (*draw_0051f0a0)(void *,int32_t force); /* 0x0051F0A0 */
    void (*draw_0051f680)(void *,int32_t force); /* 0x0051F680 */
    void (*draw_city)(void *); /* 0x004DDDC0 */
    void (*draw_editor)(void *); /* 0x00533E70 */
    void (*draw_editor_buttons)(void *,int32_t x,int32_t y,int32_t count); /* 0x00425730; native also passes its button list */
    void (*draw_language)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t origin_x,int32_t origin_y); /* 0x004D62F0 */
    void *content_user_data; /* NULL retains user_data for the five bound content children. */
    void *topbar_user_data; /* NULL retains user_data for0x0051F0A0. */
} PharaohSidebarBackgroundOperations;

/* Complete controllers00537100/00537120/0051E990. All drawing endpoints
 * must be real providers; this API does not create an operational sidebar. */
void pharaoh_sidebar_draw_right_edge800(const PharaohSidebarBackgroundState *,const PharaohSidebarBackgroundOperations *);
void pharaoh_sidebar_draw_right_edge1024(const PharaohSidebarBackgroundState *,const PharaohSidebarBackgroundOperations *);
void pharaoh_sidebar_draw_background(const PharaohSidebarBackgroundState *,const PharaohSidebarBackgroundOperations *);
#endif
