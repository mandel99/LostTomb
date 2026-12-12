#include "pharaoh/editor/select_list.h"
#include "pharaoh/commerce/resource_ids.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohEditorSelectButton) == 0x1c &&
    offsetof(PharaohEditorSelectButton, left_action) == 8 &&
    offsetof(PharaohEditorSelectButton, activated) == 0x10 &&
    offsetof(PharaohEditorSelectButton, parameter) == 0x14,
    "native editor select-list button layout");

/* Complete C translation of Pharaoh.exe 0x00403C00. */
void pharaoh_editor_select_list_open(const PharaohEditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t text_base, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t target_kind,
    uint8_t keep_items, PharaohEditorSelectAction *on_choose,
    uint8_t in_editor, int32_t rows, int32_t heading)
{
    int32_t index;
    if (count > PHARAOH_EDITOR_SELECT_LIST_CAPACITY)
        count = PHARAOH_EDITOR_SELECT_LIST_CAPACITY;
    if (rows < 1) rows = 26;

    *state->x = x;
    *state->y = y;
    *state->target32 = target32;
    *state->target8 = target8;
    *state->target16 = target16;
    *state->language_group = group;
    *state->target_kind = target_kind;
    *state->use = use;
    *state->text_base = text_base;
    *state->heading = (uint8_t)heading;
    *state->on_choose = on_choose;
    *state->count = count;
    *state->rows = rows;
    *state->columns = (count + rows - 1) / rows;

    if (keep_items == 0) {
        for (index = 0; index < count; ++index) state->items[index] = index;
    }
    *state->window_refresh_interval = 20;
    *state->previous_window = *state->current_window;
    *state->current_window = in_editor != 0 ? 0x48 : 0x0f;

    for (index = 0; index < count; ++index) {
        PharaohEditorSelectButton *button = &state->buttons[index];
        const int32_t column_x = (index / rows) * 200;
        const int32_t row_y = (index % rows) * 20;
        button->left = (int16_t)(column_x + 5);
        button->top = (int16_t)(row_y + 14);
        button->right = (int16_t)(column_x + 201);
        button->bottom = (int16_t)(row_y + 32);
        button->left_action = state->select_action;
        button->right_action = state->no_action;
        button->activated = 0;
        button->unknown_11 = 0;
        button->unknown_12 = 0;
        button->trigger = 3;
        button->parameter = index;
        button->parameter2 = 0;
        button->parameter3 = 0;
    }
}

/* ---- 0x00403950 ------------------------------------------------------ */
#include "pharaoh/commerce/empire_queries.h"

enum {
    SelectTargetByte = 1, SelectTargetWord = 2, SelectTargetText = 4,
    SelectUseNewMap = 2, LargestMapSize = 5,
    EmpireEditorWarningWindow = 0x47, /* right click returns to 0x15 */
    EmpireEditorFoodList = 0x48,      /* the list drawn as 0x0F */
    FoodResourceLast = 8, FoodKindLimit = 4,
    WarningFoodKinds = 0x45, WarningMeatNeedsStraw = 0x46,
    SoldSlotsScanned = 14, OtherCitySlotsScanned = 8,
    ChooseRefreshInterval = 20
};

static void choose_warning(const PharaohEditorSelectChooseState *s,
    const PharaohEditorSelectChooseOperations *o, int32_t text)
{
    *s->current_window = EmpireEditorWarningWindow;
    o->warning(o->user_data, text);
}

/* The record's resource slots from its first, as the native scans them
   (fourteen for a selling city, eight for the others). */
static uint8_t chosen_slot_before(const PharaohEmpireObjectRecord *record,
    const uint8_t *target, int32_t slots)
{
    uint8_t before = 0;
    for (int32_t i = 0; i < slots; ++i)
        if (target == &record->sold_resources[i]) before = record->sold_resources[i];
    return before;
}

/* Returns 0 when a warning replaced the choice. */
static int32_t choose_food(const PharaohEditorSelectChooseState *s,
    const PharaohEditorSelectChooseOperations *o)
{
    const PharaohEmpireObjectRecord *const record = &s->objects[*s->selected_object];
    uint8_t *const target = *s->target8;
    const int32_t value = s->items[*s->button_parameter];
    if (value <= 0 || value > FoodResourceLast) {
        *target = (uint8_t)s->items[*s->button_parameter];
        return 1;
    }
    if (record->city_type != EmpireCityOurs) {
        const uint8_t before = chosen_slot_before(record, target, OtherCitySlotsScanned);
        *target = 0;
        const int32_t kinds = o->count_food_kinds(o->user_data);
        if (kinds > FoodKindLimit || (kinds == FoodKindLimit &&
                o->resource_available(o->user_data, s->items[*s->button_parameter]) == 0)) {
            **s->target8 = before;
            choose_warning(s, o, WarningFoodKinds);
            return 0;
        }
        **s->target8 = (uint8_t)s->items[*s->button_parameter];
        return 1;
    }
    const uint8_t before = chosen_slot_before(record, target, SoldSlotsScanned);
    *target = 0;
    if (o->count_food_kinds(o->user_data) == FoodKindLimit &&
            o->resource_available(o->user_data, s->items[*s->button_parameter]) == 0) {
        **s->target8 = before;
        choose_warning(s, o, WarningFoodKinds);
        return 0;
    }
    if (s->items[*s->button_parameter] == ResourceMeat &&
            o->resource_available(o->user_data, ResourceStraw) == 0) {
        choose_warning(s, o, WarningMeatNeedsStraw);
        return 0;
    }
    **s->target8 = (uint8_t)s->items[*s->button_parameter];
    return 1;
}

void pharaoh_editor_select_list_choose(const PharaohEditorSelectChooseState *s,
    const PharaohEditorSelectChooseOperations *o)
{
    const int32_t parameter = *s->button_parameter;
    if (*s->heading != 0 && (parameter == 0 || parameter == *s->rows)) return;
    if (*s->has_footer != 0) *s->has_footer = 0;
    const int32_t kind = *s->target_kind;
    if (kind == SelectTargetByte) {
        if (*s->current_window == EmpireEditorFoodList) {
            if (choose_food(s, o) == 0) return;
        } else {
            **s->target8 = (uint8_t)s->items[parameter];
        }
    } else if (kind == SelectTargetWord) {
        **s->target16 = (int16_t)s->items[parameter];
    } else if (kind == SelectTargetText) {
        **s->target32 = s->items[parameter] + *s->text_base;
    }
    if (*s->use == SelectUseNewMap && *s->new_map_size <= LargestMapSize) {
        o->map_reset(o->user_data, *s->new_map_size);
        if (*s->editor_flag == 1) {
            o->record_pool_clear(o->user_data);
            o->walkers_reset(o->user_data);
        }
    }
    *s->current_window = (uint8_t)*s->previous_window;
    *s->window_refresh_interval = ChooseRefreshInterval;
    *s->redraw = 1;
    if (*s->on_choose != NULL) {
        (*s->on_choose)();
        *s->on_choose = NULL;
    }
}
