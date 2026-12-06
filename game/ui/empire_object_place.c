/* Empire editor object placement. */
#include "pharaoh/ui/empire_object_place.h"

#include <stddef.h>
#include <string.h>

static void put16(uint8_t *p, size_t o, int32_t v)
{
    const int16_t w = (int16_t)v;
    memcpy(p + o, &w, sizeof w);
}

static int16_t get16(const uint8_t *p, size_t o)
{
    int16_t v;
    memcpy(&v, p + o, sizeof v);
    return v;
}

void pharaoh_empire_object_place(const PharaohEmpireObjectPlaceContext *c,
    const PharaohEmpireObjectPlaceOperations *o, int32_t index, int32_t keep_primary)
{
    uint8_t *r = c->objects + (size_t)index * 0x62u;
    int32_t x = *c->mouse_x, y = *c->mouse_y, w, h, image, record;
    int rebuild = 0;

    if (*c->mouse_left == 0 && *c->mouse_right == 0 && *c->mouse_middle == 0) {
        return;
    }
    if (x < *c->inset_x || x >= *c->window_width - *c->inset_x * 2) {
        return;
    }
    if (y < *c->inset_top || y >= *c->window_height - *c->inset_bottom - *c->inset_top) {
        return;
    }
    if (r[1] == 0) {
        r[0] = (uint8_t)*c->placing_kind;
        put16(r, 0x0c, *c->placing_image);
        if (*c->placing_kind == 1) {
            int32_t used = 1;
            for (int32_t i = 0; i < 60; ++i) {
                if (c->route_in_use[(size_t)i * 0x6au] != 0) {
                    ++used;
                }
            }
            if (used > 0x3c) {
                *c->warning_kind = 4;
                o->show_warning(o->user_data, 0x22, 1);
                return;
            }
            rebuild = 1;
        } else if (*c->placing_kind == 0) {
            int32_t variant = *c->placing_image - *c->ornament_base;
            if (variant >= *c->ornament_max) {
                variant = *c->ornament_max;
            }
            put16(r, 0x0e, variant);
        }
    }
    *c->selected_object = index;
    r[1] = *c->mouse_right != 0 ? 2 : 1;
    image = (uint16_t)get16(r, 0x0c); /* native zero-extends the WORD */
    record = image < *c->image_count ? image : 0;
    w = get16(c->image_records + (size_t)record * 0x40u, 0x0c);
    h = get16(c->image_records + (size_t)record * 0x40u, 0x0e);
    if (r[0] == 2) {
        w = 90;
        h = 20;
    }
    x = x - w / 2 - *c->inset_x + *c->scroll_x;
    y = y - h / 2 - *c->inset_top + *c->scroll_y;
    if (*c->editing_secondary != 0) {
        put16(r, 0x14, x);
        put16(r, 0x16, y);
        if (keep_primary == 0) {
            put16(r, 0x04, x);
            put16(r, 0x06, y);
        }
    } else {
        put16(r, 0x04, x);
        put16(r, 0x06, y);
    }
    put16(r, 0x08, w);
    put16(r, 0x0a, h);
    if (rebuild) {
        r[0x18] = 3;
        o->rebuild_routes(o->user_data);
        o->refresh_cities(o->user_data);
    }
    *c->drag_state = 0;
    *c->redraw = 1;
}
