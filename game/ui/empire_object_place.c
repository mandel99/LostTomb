/* Empire editor object placement. */
#include "pharaoh/ui/empire_object_place.h"

#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/assets/sprite_libraries.h"

#include <stddef.h>
#include <string.h>

_Static_assert(offsetof(PharaohEmpireObjectRecord, image_id) == 0x0c &&
    offsetof(PharaohEmpireObjectRecord, secondary_x) == 0x14 &&
    offsetof(PharaohEmpireObjectRecord, city_type) == 0x18 &&
    sizeof(PharaohEmpireCityRecord) == 0x6a &&
    offsetof(PharaohEmpireRouteRecord, path_length) == 0x134 &&
    offsetof(PharaohEmpireRouteRecord, point_count) == 0x141 &&
    sizeof(PharaohEmpireRouteRecord) == 0x144,
    "empire editor records keep the native layout");

/* The native addresses the sprite image records (0x010D69F8) through the
   +8 cell of record 0: 0x010D6A0C/0x010D6A0E are the width and height. */
static const PharaohSpriteImageRecord *image_record(const uint8_t *image_records, int32_t record)
{
    return (const PharaohSpriteImageRecord *)(const void *)
        (image_records - offsetof(PharaohSpriteImageRecord, isometric_top_bytes)) + record;
}

void pharaoh_empire_object_place(const PharaohEmpireObjectPlaceContext *c,
    const PharaohEmpireObjectPlaceOperations *o, int32_t index, int32_t keep_primary)
{
    PharaohEmpireObjectRecord *r = (PharaohEmpireObjectRecord *)(void *)c->objects + index;
    /* route_in_use is the in_use byte of city 1 (0x0077DE00 + 0x6A) */
    const PharaohEmpireCityRecord *cities =
        (const PharaohEmpireCityRecord *)(const void *)c->route_in_use - 1;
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
    if (r->in_use == 0) {
        r->kind = (uint8_t)*c->placing_kind;
        r->image_id = (uint16_t)*c->placing_image;
        if (*c->placing_kind == 1) {
            int32_t used = 1;
            for (int32_t i = 0; i < 60; ++i) {
                if (cities[1 + i].in_use != 0) {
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
            r->image_offset = (uint16_t)variant;
        }
    }
    *c->selected_object = index;
    r->in_use = *c->mouse_right != 0 ? 2 : 1;
    image = r->image_id; /* native zero-extends the WORD */
    record = image < *c->image_count ? image : 0;
    w = image_record(c->image_records, record)->width;
    h = image_record(c->image_records, record)->height;
    if (r->kind == EmpireRouteSea) {
        w = 90;
        h = 20;
    }
    x = x - w / 2 - *c->inset_x + *c->scroll_x;
    y = y - h / 2 - *c->inset_top + *c->scroll_y;
    if (*c->editing_secondary != 0) {
        r->secondary_x = (int16_t)x;
        r->secondary_y = (int16_t)y;
        if (keep_primary == 0) {
            r->x = (int16_t)x;
            r->y = (int16_t)y;
        }
    } else {
        r->x = (int16_t)x;
        r->y = (int16_t)y;
    }
    r->image_width = (uint16_t)w;
    r->image_height = (uint16_t)h;
    if (rebuild) {
        r->city_type = 3;
        o->rebuild_routes(o->user_data);
        o->refresh_cities(o->user_data);
    }
    *c->drag_state = 0;
    *c->redraw = 1;
}

enum {
    EMPIRE_EDITOR_WINDOW = 0x15
};

static PharaohEmpireObjectRecord *editor_object(const PharaohEmpireEditorButtons *b, int32_t index)
{
    return (PharaohEmpireObjectRecord *)(void *)b->objects + index;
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
    const PharaohEmpireObjectRecord *object = editor_object(b, selected);
    if (object->in_use != 0) *b->selected_image = object->image_id;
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
        PharaohEmpireRouteRecord *placement =
            (PharaohEmpireRouteRecord *)(void *)b->placements + slot;
        placement->point_count = 0;
        placement->path_length = 0;
    } else if (button == 15) {
        *b->new_object = 1;
        *b->redraw_requested = 1;
        return;
    }
    if (*b->tool == 2) {
        const int32_t selected = *b->selected_object;
        PharaohEmpireObjectRecord *object = editor_object(b, selected);
        if (object->in_use != 0) {
            if (object->kind == EmpireObjectCity) {
                const uint16_t image = b->city_image(b->user_data, selected);
                object->image_id = image;
                *b->redraw_requested = 1;
                *b->selected_image = image;
                return;
            }
            if (object->kind == 0) {
                const int32_t image = *b->image_base + object->image_offset;
                if (image < *b->image_limit) {
                    *b->selected_image = image;
                    *b->redraw_requested = 1;
                    return;
                }
                *b->selected_image = *b->image_limit;
            } else {
                *b->selected_image = object->image_id;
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
        PharaohEmpireObjectRecord *object = editor_object(b, *b->selected_object);
        if (object->in_use != 0) {
            object->image_id = (uint16_t)image;
            object->image_offset = (uint16_t)(image - base);
        }
    }
    *b->redraw_requested = 1;
}
