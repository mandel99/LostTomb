#include "pharaoh/ui/empire_hit_testing.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/runtime/mouse_update.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/commerce/empire_queries.h"

#include <stddef.h>

enum { HIT_PADDING = 8, NEARBY_DISTANCE = 30, OBJECT_DISTANCE = 10000 };

_Static_assert(sizeof(PharaohEmpireHitObject) == 0x62 &&
    offsetof(PharaohEmpireHitObject, in_use) == 1 &&
    offsetof(PharaohEmpireHitObject, x) == 4 &&
    offsetof(PharaohEmpireHitObject, width) == 8 &&
    offsetof(PharaohEmpireHitObject, expanded_x) == 20,
    "native empire object hit-test layout");
_Static_assert(sizeof(PharaohEmpireEventMarker) == 20 &&
    offsetof(PharaohEmpireEventMarker, x) == 4,
    "native empire event-marker layout");

static int32_t add_coordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

static int32_t empire_tooltip_traded(
    const PharaohEmpireTradeTooltipView *view, int32_t object,
    int32_t resource, int32_t bought)
{
    uint32_t trades = bought != 0 ?
        pharaoh_empire_object_city_buys_resource(
            view->objects, object, (uint32_t)resource) :
        pharaoh_empire_object_city_sells_resource(
            view->objects, object, (uint32_t)resource);
    return trades != 0u && pharaoh_empire_city_has_trade_limit(
        view->cities, view->route_limits, view->selected_city, resource,
        view->ra_bonus, view->ra_penalty, view->ra_minor_penalty);
}

static int32_t empire_tooltip_row_resource(
    const PharaohEmpireTradeTooltipView *view, int32_t object,
    int32_t left, int32_t y, int32_t bought)
{
    int32_t resource;
    *view->text_width = 0;
    for (resource = 1; resource < 36; ++resource) {
        if (!empire_tooltip_traded(view, object, resource, bought)) continue;
        if (pharaoh_mouse_inside_rect(view->mouse_x, view->mouse_y,
            *view->text_width + left, y, 19, 17)) return resource;
        *view->text_width += 32;
    }
    return 0;
}

static int32_t empire_tooltip_column_resource(
    const PharaohEmpireTradeTooltipView *view, int32_t object,
    int32_t left, int32_t y, int32_t bought)
{
    int32_t resource;
    int32_t column = 0;
    int32_t count = 0;
    for (resource = 1; resource < 36; ++resource) {
        if (!empire_tooltip_traded(view, object, resource, bought)) continue;
        if (pharaoh_mouse_inside_rect(view->mouse_x, view->mouse_y,
            column * 135 + left, y, 26, 26)) return resource;
        ++column;
        if ((++count & 1) == 0) {
            column = 0;
            y += 20;
        }
    }
    return 0;
}

/* Complete mapped-callee C translation of Pharaoh.exe 0x004C9340. */
int32_t pharaoh_empire_trade_tooltip_resource(
    const PharaohEmpireTradeTooltipView *view, uint8_t *bought)
{
    const int32_t object = view->selected_object - 1;
    const PharaohEmpireCityRecord *city = &view->cities[view->selected_city];
    const int32_t base_x = (view->screen_width - 500) / 2;
    int32_t y;
    int32_t resource;
    if (city->kind != EmpireCityPharaohTrade && city->kind != EmpireCityEgyptianTrade && city->kind != EmpireCityForeignTrade) return 0;
    y = view->screen_height - 108;
    if (city->is_open == 0u) {
        resource = empire_tooltip_row_resource(
            view, object, base_x + 100, y + 28, 0);
        if (resource != ResourceNone) {
            *bought = 0;
            return resource;
        }
        resource = empire_tooltip_row_resource(
            view, object, base_x + 100, y + 50, 1);
        if (resource != ResourceNone) {
            *bought = 1;
            return resource;
        }
        return 0;
    }
    y += 15;
    resource = empire_tooltip_column_resource(view, object, base_x, y, 0);
    if (resource != ResourceNone) {
        *bought = 0;
        return resource;
    }
    resource = empire_tooltip_column_resource(
        view, object, base_x + 280, y, 1);
    if (resource != ResourceNone) {
        *bought = 1;
        return resource;
    }
    return 0;
}

static int32_t trade_price_tooltip_resource(
    const PharaohEmpireTradeTooltipView *view, int32_t object,
    const PharaohGenericButton *rows, int32_t bought)
{
    int32_t resource;
    int32_t row = 0;
    for (resource = 1; resource < 36; ++resource) {
        uint32_t trades = bought != 0 ?
            pharaoh_empire_object_city_buys_resource(
                view->objects, object, (uint32_t)resource) :
            pharaoh_empire_object_city_sells_resource(
                view->objects, object, (uint32_t)resource);
        if (trades == 0u) continue;
        if (pharaoh_mouse_inside_rect(view->mouse_x, view->mouse_y,
            rows[row].bounds.left + 223,
            rows[row].bounds.top + view->screen_height - 114,
            26, 26)) return resource;
        ++row;
    }
    return 0;
}

/* Complete mapped-callee C translation of Pharaoh.exe 0x004C95D0. */
int32_t pharaoh_editor_trade_prices_tooltip_resource(
    const PharaohEmpireTradeTooltipView *view,
    const PharaohGenericButton our_city_sold_rows[8],
    const PharaohGenericButton trade_rows[16], uint8_t *bought)
{
    const int32_t object = view->selected_object;
    const uint8_t type = view->objects[object].city_type;
    int32_t resource;
    if (type != 1u && type != 3u && type != 5u) {
        if (type == 0u) {
            resource = trade_price_tooltip_resource(
                view, object, our_city_sold_rows, 0);
            if (resource != ResourceNone) {
                *bought = 1;
                return resource;
            }
        }
        return 0;
    }
    resource = trade_price_tooltip_resource(view, object, trade_rows, 0);
    if (resource != ResourceNone) {
        *bought = 0;
        return resource;
    }
    resource = trade_price_tooltip_resource(view, object, trade_rows + 8, 1);
    if (resource != ResourceNone) {
        *bought = 1;
        return resource;
    }
    return 0;
}

static int32_t subtract_coordinate(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left - (uint32_t)right);
}

static int32_t axis_distance(int32_t point, int32_t center)
{
    return point >= center ? subtract_coordinate(point, center) :
        subtract_coordinate(center, point);
}

static int32_t record_distance(const PharaohEmpireHitTestView *view,
    int32_t x, int32_t y, int32_t center_x, int32_t center_y)
{
    const int32_t dx = axis_distance(x, center_x);
    const int32_t dy = axis_distance(y, center_y);
    *view->distance_x = dx;
    *view->distance_y = dy;
    return dx >= dy ? dx : dy;
}

static int32_t find_object(const PharaohEmpireHitTestView *view,
    int32_t x, int32_t y, int32_t best_distance,
    volatile int32_t *object_id)
{
    int32_t index;
    *object_id = 0;
    for (index = 0; index < PHARAOH_EMPIRE_OBJECT_COUNT; ++index) {
        const volatile PharaohEmpireHitObject *object = &view->objects[index];
        int32_t left;
        int32_t top;
        int32_t distance;
        if (object->in_use == 0u) break;
        if (*view->expanded_layout != 0) {
            left = object->expanded_x;
            top = object->expanded_y;
        } else {
            left = object->x;
            top = object->y;
        }
        if (x < subtract_coordinate(left, HIT_PADDING) ||
            x >= add_coordinate(add_coordinate(left, object->width), HIT_PADDING) ||
            y < subtract_coordinate(top, HIT_PADDING) ||
            y >= add_coordinate(add_coordinate(top, object->height), HIT_PADDING))
            continue;
        distance = record_distance(view, x, y,
            add_coordinate(left, object->width / 2),
            add_coordinate(top, object->height / 2));
        if (distance < best_distance) {
            best_distance = distance;
            *object_id = index + 1;
        }
    }
    return best_distance;
}

/* Complete C translation of Pharaoh.exe 0x00407870. */
int32_t pharaoh_empire_pick_object_on_right_press(
    const PharaohEmpireHitTestView *view)
{
    int32_t object_id;
    int32_t mouse_x;
    int32_t mouse_y;
    int32_t inset_x;
    int32_t inset_y;
    if (*view->right_went_down == 0u) return 0;
    mouse_x = *view->mouse_x;
    inset_x = *view->horizontal_inset;
    if (mouse_x < inset_x || mouse_x >=
        subtract_coordinate(*view->window_width,
            add_coordinate(inset_x, inset_x))) return 0;
    mouse_y = *view->mouse_y;
    inset_y = *view->top_inset;
    if (mouse_y < inset_y || mouse_y >= subtract_coordinate(
        subtract_coordinate(*view->window_height, *view->bottom_inset),
        inset_y)) return 0;
    (void)find_object(view,
        add_coordinate(subtract_coordinate(*view->scroll_x, inset_x), mouse_x),
        add_coordinate(subtract_coordinate(*view->scroll_y, inset_y), mouse_y),
        OBJECT_DISTANCE, &object_id);
    *view->redraw_requested = 1;
    return object_id;
}

/* Complete C translation of Pharaoh.exe 0x00407A10. */
void pharaoh_empire_find_nearest_target(const PharaohEmpireHitTestView *view,
    volatile int32_t *object_id, volatile int32_t *event_marker_index)
{
    int32_t best_distance = find_object(view,
        add_coordinate(subtract_coordinate(*view->mouse_x,
            *view->horizontal_inset), *view->scroll_x),
        add_coordinate(subtract_coordinate(*view->mouse_y,
            *view->top_inset), *view->scroll_y),
        NEARBY_DISTANCE, object_id);
    int32_t index;
    *event_marker_index = -1;
    for (index = 0; index < *view->marker_count; ++index) {
        const volatile PharaohEmpireEventMarker *marker = &view->markers[index];
        const int32_t distance = record_distance(view,
            *view->mouse_x, *view->mouse_y,
            add_coordinate(marker->x, marker->width / 2),
            add_coordinate(marker->y, marker->height / 2));
        if (distance < best_distance) {
            best_distance = distance;
            *object_id = 0;
            *event_marker_index = index;
        }
    }
}

/* 0x0052DAC0: the object both sells and buys `resource` and the selected city
   (0x00784F18) has a trade limit for it. */
uint8_t pharaoh_empire_object_resource_sold_and_bought(
    const PharaohEmpireTradeTooltipView *view, int32_t object, int32_t resource)
{
    return pharaoh_empire_object_city_sells_resource(view->objects, object, (uint32_t)resource) != 0 &&
        pharaoh_empire_object_city_buys_resource(view->objects, object, (uint32_t)resource) != 0 &&
        pharaoh_empire_city_has_trade_limit(view->cities, view->route_limits, view->selected_city,
            resource, view->ra_bonus, view->ra_penalty, view->ra_minor_penalty);
}

/* 0x00442540: clear an in-use object and shift the following in-use objects of
   the 200-entry table (0x0077F748) down by one. */
void pharaoh_empire_hit_object_remove(PharaohEmpireHitObject objects[200], int32_t index)
{
    if (objects[index].in_use == 0) {
        return;
    }
    pharaoh_memory_fill_bytes((uint32_t *)(void *)&objects[index], sizeof objects[index], 0);
    for (int32_t i = index + 1; i - 1 < 199; ++i) {
        if (objects[i].in_use == 0) {
            return;
        }
        pharaoh_memory_copy_forward_words8(&objects[i], &objects[i - 1], (int)sizeof objects[i]);
        pharaoh_memory_fill_bytes((uint32_t *)(void *)&objects[i], sizeof objects[i], 0);
    }
}
