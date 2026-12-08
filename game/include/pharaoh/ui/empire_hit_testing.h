#ifndef PHARAOH_UI_EMPIRE_HIT_TESTING_H
#define PHARAOH_UI_EMPIRE_HIT_TESTING_H

#include <stdint.h>
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/ui/generic_button_input.h"

typedef struct PharaohEmpireHitObject {
    uint8_t type;
    uint8_t in_use;
    uint8_t animation_frame;
    uint8_t reserved_03;
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
    uint8_t reserved_0c[8];
    int16_t expanded_x;
    int16_t expanded_y;
    uint8_t reserved_18[0x62 - 0x18];
} PharaohEmpireHitObject;

typedef struct PharaohEmpireEventMarker {
    int32_t event_id;
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} PharaohEmpireEventMarker;

typedef struct PharaohEmpireHitTestView {
    const volatile uint8_t *right_went_down;
    const volatile int32_t *mouse_x;
    const volatile int32_t *mouse_y;
    const volatile int32_t *window_width;
    const volatile int32_t *window_height;
    const volatile int32_t *horizontal_inset;
    const volatile int32_t *top_inset;
    const volatile int32_t *bottom_inset;
    const volatile int32_t *scroll_x;
    const volatile int32_t *scroll_y;
    const volatile int32_t *expanded_layout;
    const volatile PharaohEmpireHitObject *objects;
    const volatile PharaohEmpireEventMarker *markers;
    const volatile int32_t *marker_count;
    volatile int32_t *distance_x;
    volatile int32_t *distance_y;
    volatile uint8_t *redraw_requested;
} PharaohEmpireHitTestView;

typedef struct PharaohEmpireTradeTooltipView {
    /* Empire map: objects 0x0077F748, selected object 0x00784F14.
       The editor price tooltip uses the editor selection 0x0077591C. */
    const PharaohEmpireObjectRecord *objects; /* 0x0077F748 */
    const PharaohEmpireCityRecord *cities; /* 0x0077DE00 */
    const PharaohEmpireTradeAmounts *route_limits;
    int32_t selected_object; /* 0x00784F14 */
    int32_t selected_city; /* 0x00784F18 */
    int32_t screen_width; /* 0x00E38DB0 */
    int32_t screen_height; /* 0x00E38DAC */
    int32_t mouse_x; /* 0x00E38E34 */
    int32_t mouse_y; /* 0x00E38E30 */
    int16_t ra_bonus;
    int16_t ra_penalty;
    int16_t ra_minor_penalty;
    int32_t *text_width; /* 0x00E20778 */
} PharaohEmpireTradeTooltipView;

int32_t pharaoh_empire_pick_object_on_right_press(
    const PharaohEmpireHitTestView *view);
void pharaoh_empire_find_nearest_target(const PharaohEmpireHitTestView *view,
    volatile int32_t *object_id, volatile int32_t *event_marker_index);
int32_t pharaoh_empire_trade_tooltip_resource(
    const PharaohEmpireTradeTooltipView *view, uint8_t *bought);
int32_t pharaoh_editor_trade_prices_tooltip_resource(
    const PharaohEmpireTradeTooltipView *view,
    const PharaohGenericButton our_city_sold_rows[8], /* 0x005C3EC0 */
    const PharaohGenericButton trade_rows[16], uint8_t *bought); /* 0x005C4048 */

/* Complete typed C translations of Pharaoh.exe entries. */
uint8_t pharaoh_empire_object_resource_sold_and_bought(
    const PharaohEmpireTradeTooltipView *view, int32_t object, int32_t resource); /* 0x0052DAC0 */
void pharaoh_empire_hit_object_remove(PharaohEmpireHitObject objects[200],
    int32_t index);                                                              /* 0x00442540 */

#endif
