#ifndef PHARAOH_UI_FAMILY_MENU_ACTIONS_H
#define PHARAOH_UI_FAMILY_MENU_ACTIONS_H

#include <stdint.h>

enum PharaohFamilyDialogAction {
    PHARAOH_FAMILY_DIALOG_DELETE_DYNASTY
};

typedef struct PharaohFamilyMenuState {
    uint8_t current_screen; /* 0x00E38DDA */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint32_t text_edit_state; /* 0x00E20998 */
    uint32_t selected_row; /* 0x00D3B198 */
    uint32_t highlighted_row; /* 0x006059FC */
    uint32_t input_window; /* 0x00E94DC0 */
    char family_name[32]; /* 0x00E38E74 */
    /* Selects the text the current text pointer then names. */
    void (*select_text)(void *user_data, int32_t group,
        int32_t index); /* 0x004CC110 */
    const char *const *current_text; /* 0x00E20768 */
    void (*prepare_text_editor)(void *user_data, int32_t mode); /* 0x004CC500 */
    void (*prepare_text_cursor)(void *user_data); /* 0x004CC3C0 */
    void (*prepare_text_selection)(void *user_data); /* 0x004CC3E0 */
    void (*show_dialog)(void *user_data, int32_t message,
        enum PharaohFamilyDialogAction action, int32_t style); /* 0x004264D0 */
    void *user_data;
} PharaohFamilyMenuState;

void pharaoh_family_open_name_choices(PharaohFamilyMenuState *state);
void pharaoh_family_close_name_choices(PharaohFamilyMenuState *state);
void pharaoh_family_choose_name(PharaohFamilyMenuState *state);
void pharaoh_family_begin_new(PharaohFamilyMenuState *state);
void pharaoh_family_request_delete(PharaohFamilyMenuState *state);

#endif
