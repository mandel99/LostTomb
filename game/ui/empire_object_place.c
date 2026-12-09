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

enum {
    EMPIRE_OBJECT_BYTES = 0x62,
    EMPIRE_PLACEMENT_BYTES = 0x144,
    EMPIRE_EDITOR_WINDOW = 0x15
};

static uint8_t *editor_object(const PharaohEmpireEditorButtons *b, int32_t index)
{
    return b->objects + (ptrdiff_t)index * EMPIRE_OBJECT_BYTES;
}

static uint16_t read_word(const uint8_t *p)
{
    uint16_t v; memcpy(&v, p, 2); return v;
}

static void write_word(uint8_t *p, uint16_t v)
{
    memcpy(p, &v, 2);
}

/* Complete C translation of native 0x004075A0: button 1 selects the
   previous object, 0 the next, clamped to the object count. */
void pharaoh_empire_editor_step_object(const PharaohEmpireEditorButtons *b)
{
    if (*b->current_window != EMPIRE_EDITOR_WINDOW) return;
    int32_t selected = *b->selected_object;
    if (*b->button_parameter == 1) *b->selected_object = --selected;
    else if (*b->button_parameter == 0) *b->selected_object = ++selected;
    if (selected < 0) *b->selected_object = selected = 0;
    if (selected >= *b->object_count)
        *b->selected_object = selected = *b->object_count - 1;
    const uint8_t *object = editor_object(b, selected);
    if (object[1] != 0) *b->selected_image = read_word(object + 0x0c);
    *b->redraw_requested = 1;
}

/* Complete C translation of native 0x00407370. Button 8 leaves the editor
   when the food kinds are valid; 3 deletes the selected object; 14 starts
   a new object; 15 marks the new object; 2 edits the selected object. */
void pharaoh_empire_editor_tool(const PharaohEmpireEditorButtons *b)
{
    const int32_t button = *b->button_parameter;
    if (button == 8) {
        if (!b->food_kinds_valid(b->user_data)) {
            b->open_popup(b->user_data, 0x7d, b->no_operation, 1);
            return;
        }
        b->city_return(b->user_data);
        return;
    }
    if (button == 2) {
        if (*b->object_count <= 0) return;
    } else if (button == 3) {
        b->remove_object(b->user_data, *b->selected_object);
        b->update_hit_index(b->user_data);
        b->init_cities(b->user_data);
        *b->button_parameter = 0;
        pharaoh_empire_editor_step_object(b);
        return;
    }
    *b->tool = button;
    if (button == 14) {
        const int32_t slot = b->free_slot(b->user_data);
        *b->new_object = slot;
        uint8_t *placement = b->placements +
            (ptrdiff_t)slot * EMPIRE_PLACEMENT_BYTES;
        placement[0x141] = 0;
        memset(placement + 0x134, 0, 4);
    } else if (button == 15) {
        *b->new_object = 1;
        *b->redraw_requested = 1;
        return;
    }
    if (*b->tool == 2) {
        const int32_t selected = *b->selected_object;
        uint8_t *object = editor_object(b, selected);
        if (object[1] != 0) {
            if (object[0] == 1) {
                const uint16_t image = b->city_image(b->user_data, selected);
                write_word(object + 0x0c, image);
                *b->redraw_requested = 1;
                *b->selected_image = image;
                return;
            }
            if (object[0] == 0) {
                const int32_t image = *b->image_base + read_word(object + 0x0e);
                if (image < *b->image_limit) {
                    *b->selected_image = image;
                    *b->redraw_requested = 1;
                    return;
                }
                *b->selected_image = *b->image_limit;
            } else {
                *b->selected_image = read_word(object + 0x0c);
            }
        }
    }
    *b->redraw_requested = 1;
}

/* Complete C translation of native 0x004074C0. */
void pharaoh_empire_editor_load(const PharaohEmpireEditorButtons *b)
{
    b->load_empire(b->user_data, 0);
    *b->redraw_requested = 1;
}

/* Complete C translation of native 0x004074E0: button 1 the previous
   image, 0 the next, 2 the first, 3 the middle and 4 the last; the range
   wraps. Editing an object stores the image and its offset. */
void pharaoh_empire_editor_step_image(const PharaohEmpireEditorButtons *b)
{
    const int32_t base = *b->image_base;
    const int32_t limit = *b->image_limit;
    int32_t image = *b->selected_image;
    switch (*b->button_parameter) {
    case 1: image -= 1; break;
    case 0: image += 1; break;
    case 2: image = base; break;
    case 3: image = base + (limit - base) / 2; break;
    case 4: image = limit; break;
    default: break;
    }
    *b->selected_image = image;
    if (image > limit) *b->selected_image = image = base;
    if (image < base) *b->selected_image = image = limit;
    if (*b->tool == 2) {
        uint8_t *object = editor_object(b, *b->selected_object);
        if (object[1] != 0) {
            write_word(object + 0x0c, (uint16_t)image);
            write_word(object + 0x0e, (uint16_t)(image - base));
        }
    }
    *b->redraw_requested = 1;
}
