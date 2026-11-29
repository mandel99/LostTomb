#ifndef PHARAOH_UI_EMPIRE_WINDOW_DRAW_H
#define PHARAOH_UI_EMPIRE_WINDOW_DRAW_H

#include <stdint.h>

#include "pharaoh/ui/empire_hit_testing.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct PharaohEmpireWindowOperations {
    void *user_data;
    void (*image)(void *, int32_t image, int32_t x, int32_t y);         /* 0x0053E590 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6250 */
    void (*city_trade)(void *);                                        /* 0x0052DB10 */
    void (*route_info)(void *);                                        /* 0x0052E610 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6160 */
} PharaohEmpireWindowOperations;

/* Native city route view (0x0077DE00, stride 0x6A): BYTE +3 is the name id. */
typedef struct PharaohEmpireCityNameView {
    uint8_t reserved_00[3];
    uint8_t name_id;
    uint8_t reserved_04[0x6a - 4];
} PharaohEmpireCityNameView;

typedef struct PharaohEmpireWindowState {
    const int32_t *origin_x, *origin_y;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *screen_width, *screen_height; /* 0x00E38DB0/0x00E38DAC */
    const int32_t *border_image_base;            /* 0x00F5697C */
    const int32_t *font_title;                   /* 0x00F56FB4 */
    const uint32_t *editor_active;               /* 0x00605A3C */
    const int32_t *selected_object;              /* 0x00784F14, 1-based */
    const int32_t *selected_city;                /* 0x00784F18 */
    const uint8_t *editor_names;                 /* 0x00E39088 */
    const PharaohEmpireHitObject *objects;       /* 0x0077F748 */
    const PharaohEmpireCityNameView *cities;     /* 0x0077DE00 */
    const int32_t *font_normal;                  /* 0x00F56F8C */
    const int32_t *selected_route;               /* 0x005D2E88 */
    const uint8_t *window_id;                    /* 0x00E38DDA */
    const PharaohEmpireEventMarker *markers;     /* 0x00F535D0 */
    const uint8_t *events;                       /* 0x00785D74, stride 0x7C */
    const int32_t *event_count;                  /* 0x00785D70 */
} PharaohEmpireWindowState;

/* Complete typed C translations of the empire window draw entries. */
void pharaoh_empire_window_draw_border(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o);                           /* 0x0052D630 */
void pharaoh_empire_window_draw_city_name(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o);                           /* 0x0052D940 */
void pharaoh_empire_window_draw_info_panel(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o);                           /* 0x0052DA40 */
void pharaoh_empire_window_draw_route_info(const PharaohEmpireWindowState *s,
    const PharaohEmpireWindowOperations *o);                           /* 0x0052E610 */

#endif
