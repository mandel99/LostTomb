#ifndef PHARAOH_UI_SIDEBAR_CONTENT_H
#define PHARAOH_UI_SIDEBAR_CONTENT_H
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/sidebar_background.h"

typedef struct PharaohSidebarContent {
    const int32_t *collapsed;                     /* 0x00F53F78 */
    const int32_t *sidebar_x;                     /* 0x00F53F64 */
    const int32_t *collapsed_x;                   /* 0x00F53F60 */
    const int32_t *category;                      /* 0x007056EC */
    const int32_t *category_image_base;           /* 0x00F567C4 */
    const int32_t *caption;                       /* 0x00E94E0C */
    const int32_t *body_font;                     /* 0x00F56F8C */
    const int32_t *origin_x;                      /* 0x00E38DA8 */
    const int32_t *origin_y;                      /* 0x00E38DA4 */
    int32_t *previous_caption;                    /* 0x00F53DB0 */
    const uint8_t *ui_redraw;                     /* 0x00E38DC9 */
    const int32_t *command_a;                     /* 0x00BC968C */
    const int32_t *command_b;                     /* 0x00BC9694 */
    PharaohImageButtonRecord *command_button;     /* 0x005C7520, enabled at 0x005C7538 */
    PharaohImageButtonRecord *expanded_controls;  /* 0x005C7300 */
    PharaohImageButtonRecord *expanded_buildings; /* 0x005C7370 */
    PharaohImageButtonRecord *expanded_extra;     /* 0x005C7980 */
    PharaohImageButtonRecord *collapsed_control;  /* 0x005C7348 */
    PharaohImageButtonRecord *collapsed_buildings; /* 0x005C75B0 */
    const int32_t *editor_active;                 /* 0x00605A3C */
    const int32_t *editor_dirty;                  /* 0x006059E4 */
    const uint32_t *map_dirty;                    /* 0x00E38DCC, camera-scroll request DWORD */
    int32_t *minimap_dirty;                       /* 0x00F53FD0 */
    void *user_data;
    void (*draw_buttons)(void *,int32_t x,int32_t y,PharaohImageButtonRecord *,int32_t count); /* 0x00425730 */
    void (*draw_sprite)(void *,int32_t image,int32_t x,int32_t y); /* 0x0053E590 */
    void (*draw_centered_language)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t width,int32_t font,int32_t color,int32_t origin_x,int32_t origin_y); /* 0x004D6250 */
    void (*draw_minimap)(void *,int32_t x,int32_t y,int32_t width,int32_t height); /* 0x0043E810 */
    void (*draw_line)(void *,int32_t x0,int32_t y0,int32_t x1,int32_t y1,int32_t color); /* 0x004CD510 */
    const uint8_t *window_id;                     /* 0x00E38DDA */
    const int32_t *message_count;                 /* 0x00E951EC */
    const int32_t *problem_count;                 /* 0x00E951D8 */
    const int32_t *scenario_mode;                 /* 0x00E38EBC */
    const int32_t *small_font;                    /* 0x00F56F84 */
    int32_t *previous_message_count;              /* 0x00F53DA0 */
    PharaohImageButtonRecord *message_button;     /* 0x005C7544, enabled at 0x005C755C */
    PharaohImageButtonRecord *problem_button;     /* 0x005C7568, enabled at 0x005C7580 */
    PharaohImageButtonRecord *scenario_button;    /* 0x005C758C, enabled at 0x005C75A4 */
    void (*draw_number_centered)(void *,int32_t value,int32_t prefix,int32_t x,
        int32_t y,int32_t width,int32_t font,int32_t color); /* 0x004CCE90; native empty prefix */
    void *minimap_user_data; /*NULL retains user_data*/
} PharaohSidebarContent;

void pharaoh_sidebar_draw_buttons(PharaohSidebarContent *);
void pharaoh_sidebar_draw_caption(PharaohSidebarContent *,int32_t force,int32_t x);
void pharaoh_sidebar_draw_category(PharaohSidebarContent *,int32_t force,int32_t x);
void pharaoh_sidebar_draw_minimap(PharaohSidebarContent *,int32_t force);
void pharaoh_sidebar_draw_message_count(PharaohSidebarContent *,int32_t force);
/* Binds five actual C children and their live state; other providers retain
 * their caller-owned callbacks and user_data. Must outlive background use. */
void pharaoh_sidebar_bind_content(PharaohSidebarBackgroundOperations *,PharaohSidebarContent *);
#endif
