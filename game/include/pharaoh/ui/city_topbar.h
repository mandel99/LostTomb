#ifndef PHARAOH_UI_CITY_TOPBAR_H
#define PHARAOH_UI_CITY_TOPBAR_H
#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/ui/sidebar_background.h"
#include "pharaoh/ui/generic_button_focus.h"

typedef struct PharaohCityTopbar {
    const uint8_t *window_id;                    /* 0x00E38DDA */
    const int32_t *editor_active;                /* 0x00605A3C */
    const int32_t *screen_width;                 /* 0x00E38DB0 */
    const int32_t *current_player;               /* 0x00EAAC28 */
    const int32_t *month;                        /* 0x0078D7C0 */
    const int32_t *year;                         /* 0x0078D7BC */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *body_font;                    /* 0x00F56F8C */
    const int32_t *negative_font;                /* 0x00F56FA4 */
    const int32_t *heading_font;                 /* 0x00F56F9C */
    const int32_t *origin_x;                     /* 0x00E38DA8 */
    const int32_t *origin_y;                     /* 0x00E38DA4 */
    const char *scenario_name;                   /* 0x00E37078 */
    const char *space_text;                      /* 0x0057C048 " " */
    int32_t *previous_population;                /* 0x00F53DAC */
    int32_t *previous_treasury;                  /* 0x00F53DA8 */
    const int32_t *previous_month;               /* 0x00F53DA4 */
    int32_t *redraw_mode;                        /* 0x00F53F74 */
    int32_t *treasury_x;                         /* 0x00F53DC4 */
    int32_t *population_x;                       /* 0x00F53DC0 */
    int32_t *date_x;                             /* 0x00F53DBC */
    int32_t *text_advance;                       /* 0x00E20778 */
    int16_t *menu_button_x;                      /* 0x005C79C8 */
    PharaohMenuBarFocusRecord *game_menu;        /* 0x005C91F0 */
    PharaohMenuBarFocusRecord *editor_menu;      /* 0x005C9230 */
    void *user_data;
    void (*draw_text)(void *,const char *,int32_t x,int32_t y,int32_t font,int32_t color); /* 0x004CC770 */
    void (*draw_background)(void *,int32_t x,int32_t width); /* 0x00536670 */
    void (*draw_buttons)(void *,PharaohMenuBarFocusRecord *buttons,int32_t count); /* 0x00425330 */
    void (*draw_language)(void *,int32_t group,int32_t entry,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t origin_x,int32_t origin_y); /* 0x004D62F0 */
    void (*draw_number)(void *,int32_t value,int32_t prefix,const char *suffix,int32_t x,int32_t y,
        int32_t font,int32_t color,int32_t origin_x,int32_t origin_y); /* 0x004D6860 */
    void (*draw_year)(void *,int32_t mode,int32_t year,int32_t x,int32_t y,int32_t font,int32_t color); /* 0x004CCCB0 */
    void (*draw_menu_button)(void *); /* 0x00425900 */
} PharaohCityTopbar;

void pharaoh_city_draw_topbar(PharaohCityTopbar *,int32_t force);
void pharaoh_sidebar_bind_topbar(PharaohSidebarBackgroundOperations *,PharaohCityTopbar *);
#endif
