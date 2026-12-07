#ifndef PHARAOH_EDITOR_MODAL_ACTIONS_H
#define PHARAOH_EDITOR_MODAL_ACTIONS_H

#include <stdint.h>

#include "pharaoh/editor/popup_actions.h"

typedef struct PharaohEditorModalState {
    uint32_t window_x; /* 0x00E38DA8 */
    uint32_t window_y; /* 0x00E38DA4 */
    int32_t first_number; /* 0x007848F8 */
    int32_t second_number; /* 0x00784C94 */
    int32_t third_number; /* 0x00784DDC */
    int16_t word_choice; /* 0x007848FC */
    uint8_t palette; /* 0x00784CB0 */
    uint8_t flag_bca30c; /* 0x00BCA30C */
    uint8_t option_enabled; /* 0x00784CBD */
    uint8_t redraw_requested; /* 0x00E38DCA */
    void (*open_number)(void *user_data, int32_t x, int32_t y,
        int32_t width, uint8_t *target8, int16_t *target16, int32_t *target32,
        int32_t mode); /* 0x00403790 */
    void (*open_selection)(void *user_data,
        const PharaohSelectionPopupRequest *request); /* 0x00403C00 */
    void (*refresh_486e70)(void *user_data); /* 0x00486E70 */
    void (*refresh_4dea50)(void *user_data); /* 0x004DEA50 */
    void *user_data;
} PharaohEditorModalState;

void pharaoh_editor_open_first_number(PharaohEditorModalState *state);
void pharaoh_editor_open_second_number(PharaohEditorModalState *state);
void pharaoh_editor_open_third_number(PharaohEditorModalState *state);
void pharaoh_editor_open_word_selection(PharaohEditorModalState *state);
void pharaoh_editor_cycle_palette(PharaohEditorModalState *state);
void pharaoh_editor_toggle_option(PharaohEditorModalState *state);
uint32_t pharaoh_editor_apply_palette(PharaohEditorModalState *state,
    uint8_t palette);

#endif
