#ifndef PHARAOH_EDITOR_OPTION_BUTTONS_H
#define PHARAOH_EDITOR_OPTION_BUTTONS_H

#include "pharaoh/editor/numeric_dialog.h"
#include "pharaoh/editor/popup_actions.h"

#include <stdint.h>

typedef struct PharaohEditorOptionState {
    uint16_t checkbox; /* 0x00784B60 */
    uint8_t byte_value; /* 0x00784CBE */
    int32_t dword_value; /* 0x00784C34 */
    int32_t selection_value; /* 0x00784C38 */
    uint8_t *toggle_flags; /* 0x00784C3C */
    int32_t *indexed_values; /* 0x00784C24 */
    int32_t button_parameter; /* 0x00D3B198 */
    int32_t exclusive_first; /* 0x00784C48 */
    int32_t exclusive_first_value; /* 0x00784C4C */
    int32_t exclusive_second; /* 0x00784C50 */
    int32_t exclusive_second_value; /* 0x00784C54 */
    int32_t enabled; /* 0x00784C58 */
    int32_t enabled_value; /* 0x00784C5C */
    uint8_t redraw_requested; /* 0x00E38DCA */
    PharaohEditorNumericDialog *numeric_dialog;
    void (*open_selection)(void *user_data,
        PharaohSelectionPopupRequest request); /* 0x00403C00 */
    void *user_data;
} PharaohEditorOptionState;

void pharaoh_editor_option_toggle_checkbox(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_byte(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_dword(PharaohEditorOptionState *state);
void pharaoh_editor_option_choose_value(PharaohEditorOptionState *state);
void pharaoh_editor_option_toggle_indexed(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_indexed(PharaohEditorOptionState *state);
void pharaoh_editor_option_toggle_first(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_first(PharaohEditorOptionState *state);
void pharaoh_editor_option_toggle_second(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_second(PharaohEditorOptionState *state);
void pharaoh_editor_option_toggle_enabled(PharaohEditorOptionState *state);
void pharaoh_editor_option_edit_enabled(PharaohEditorOptionState *state);

#endif
