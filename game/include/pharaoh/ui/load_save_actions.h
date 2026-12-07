#ifndef PHARAOH_UI_LOAD_SAVE_ACTIONS_H
#define PHARAOH_UI_LOAD_SAVE_ACTIONS_H

#include "pharaoh/ui/file_selector.h"
#include "pharaoh/runtime/text_input_state.h"

typedef struct PharaohLoadSaveActionsState {
    uint8_t *current_screen; /* 0x00E38DDA */
    uint8_t *redraw_requested; /* 0x00E38DCA */
    /* Save 0, load 1, delete 2. */
    uint8_t *dialog_mode; /* 0x00D3B1C0 */
    uint32_t *return_screen; /* 0x00D3B1BC */
    /* Cleared only by the load entry 0x00402450. */
    uint32_t *load_latch; /* 0x006059E8 */
    const uint32_t *button_parameter; /* 0x00D3B198 */
    /* Native aligned 64-byte buffers, with character views for text input. */
    uint32_t *load_name; /* 0x00E37100 */
    uint32_t *alternate_name; /* 0x00E37078 */
    const char *default_name; /* 0x00E370BC */
    PharaohFileSelectorState *selector;
    /* Actual shared return_pressed(E20998), active field and cursor state.
       Fields2/4 must refer to the corresponding actual name buffers. */
    PharaohTextInputState *text_input;
} PharaohLoadSaveActionsState;

void pharaoh_load_save_enter_load(PharaohLoadSaveActionsState *state);
void pharaoh_load_save_enter_save(PharaohLoadSaveActionsState *state);
void pharaoh_load_save_enter_delete(PharaohLoadSaveActionsState *state);
void pharaoh_load_save_select_row(PharaohLoadSaveActionsState *state);

#endif
