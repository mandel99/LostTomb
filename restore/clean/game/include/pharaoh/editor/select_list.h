#ifndef PHARAOH_EDITOR_SELECT_LIST_H
#define PHARAOH_EDITOR_SELECT_LIST_H

#include <stdbool.h>
#include <stdint.h>

enum { PHARAOH_EDITOR_SELECT_LIST_CAPACITY = 78 };

typedef void (*PharaohEditorSelectCallback)(void);

typedef struct PharaohEditorSelectButton {
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
    PharaohEditorSelectCallback left_action;
    PharaohEditorSelectCallback right_action;
    uint8_t activated;
    uint8_t unknown_11;
    uint8_t unknown_12;
    uint8_t trigger;
    int32_t parameter;
    int16_t parameter2;
    int16_t parameter3;
} PharaohEditorSelectButton;

typedef struct PharaohEditorSelectListState {
    int32_t x;
    int32_t y;
    int32_t count;
    int32_t rows;
    int32_t columns;
    int32_t language_group;
    int32_t text_base;
    uint8_t *target8;
    int16_t *target16;
    int32_t *target32;
    int32_t use;
    int32_t target_kind;
    uint8_t heading;
    PharaohEditorSelectCallback on_choose;
    int32_t items[PHARAOH_EDITOR_SELECT_LIST_CAPACITY];
    PharaohEditorSelectButton buttons[PHARAOH_EDITOR_SELECT_LIST_CAPACITY];
    uint32_t previous_window;
    uint16_t current_window;
    uint16_t window_refresh_interval;
} PharaohEditorSelectListState;

void pharaoh_editor_select_list_open(PharaohEditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t text_base, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t target_kind,
    bool keep_items, PharaohEditorSelectCallback on_choose,
    bool in_editor, int32_t rows, int32_t heading,
    PharaohEditorSelectCallback select_action,
    PharaohEditorSelectCallback no_action);

#endif
