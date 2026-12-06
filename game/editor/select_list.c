#include "pharaoh/editor/select_list.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohEditorSelectButton) == 0x1c &&
    offsetof(PharaohEditorSelectButton, left_action) == 8 &&
    offsetof(PharaohEditorSelectButton, activated) == 0x10 &&
    offsetof(PharaohEditorSelectButton, parameter) == 0x14,
    "native editor select-list button layout");

/* Complete C translation of Pharaoh.exe 0x00403C00. */
void pharaoh_editor_select_list_open(PharaohEditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t text_base, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t target_kind,
    bool keep_items, PharaohEditorSelectCallback on_choose,
    bool in_editor, int32_t rows, int32_t heading,
    PharaohEditorSelectCallback select_action,
    PharaohEditorSelectCallback no_action)
{
    int32_t index;
    if (count > PHARAOH_EDITOR_SELECT_LIST_CAPACITY)
        count = PHARAOH_EDITOR_SELECT_LIST_CAPACITY;
    if (rows < 1) rows = 26;

    state->x = x;
    state->y = y;
    state->count = count;
    state->rows = rows;
    state->columns = (count - 1 + rows) / rows;
    state->language_group = group;
    state->text_base = text_base;
    state->target8 = target8;
    state->target16 = target16;
    state->target32 = target32;
    state->use = use;
    state->target_kind = target_kind;
    state->heading = (uint8_t)heading;
    state->on_choose = on_choose;

    if (!keep_items) {
        for (index = 0; index < count; ++index) state->items[index] = index;
    }
    state->previous_window = state->current_window;
    state->window_refresh_interval = 20;
    state->current_window = in_editor ? 0x48 : 0x0f;

    for (index = 0; index < count; ++index) {
        PharaohEditorSelectButton *button = &state->buttons[index];
        const int16_t column_x = (int16_t)((index / rows) * 200);
        const int16_t row_y = (int16_t)((index % rows) * 20);
        button->left = (int16_t)(column_x + 5);
        button->top = (int16_t)(row_y + 14);
        button->right = (int16_t)(column_x + 201);
        button->bottom = (int16_t)(row_y + 32);
        button->left_action = select_action;
        button->right_action = no_action;
        button->activated = 0;
        button->unknown_11 = 0;
        button->unknown_12 = 0;
        button->trigger = 3;
        button->parameter = index;
        button->parameter2 = 0;
        button->parameter3 = 0;
    }
}
