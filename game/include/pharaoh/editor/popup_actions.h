#ifndef PHARAOH_EDITOR_POPUP_ACTIONS_H
#define PHARAOH_EDITOR_POPUP_ACTIONS_H

#include <stdint.h>

#include "pharaoh/scenario/scenario_init_custom.h"

/* The native dialog opener 0x004264D0 receives the accept callback itself;
 * the values are those native callback addresses. */
enum PharaohEditorDialogAction {
    PHARAOH_EDITOR_DIALOG_ACKNOWLEDGE = 0x0051F780,
    PHARAOH_EDITOR_DIALOG_CONFIRM_CITY_PAYMENT = 0x004022D0
};

typedef struct PharaohSelectionPopupRequest {
    int32_t x;
    int32_t y;
    int32_t count;
    int32_t language_group;
    int32_t first_text;
    uint8_t *byte_destination;
    int16_t *word_destination;
    int32_t *dword_destination;
    int32_t post_action;
    int32_t storage_width;
    int32_t preserve_mapping;
    int32_t completion;
    int32_t alternate_mode;
    int32_t rows;
    int32_t disable_edges;
} PharaohSelectionPopupRequest;

#pragma pack(push, 1)
typedef struct PharaohEditorEmpireCity {
    uint8_t route_id;
    uint8_t state;
    uint8_t reserved_before_cost[72];
    int16_t cost;
    uint8_t reserved_after_cost[30];
} PharaohEditorEmpireCity;
#pragma pack(pop)

typedef struct PharaohEditorPopupState {
    PharaohEditorEmpireCity *cities; /* 0x0077DE04 */
    uint32_t selected_city; /* 0x00784F18 */
    uint32_t selected_player; /* 0x00EAAC28 */
    uint8_t family_exists; /* 0x00D3B439 */
    uint32_t alternate_mode; /* 0x00605A54 */
    uint32_t selection_active; /* 0x00605A58 */
    int16_t word_choice; /* 0x00784B62 */
    int32_t alternate_choice; /* 0x00784F08 */
    int32_t category_choice; /* 0x00784F0C */
    uint32_t popup_result; /* 0x0070570C */
    uint8_t redraw_requested; /* 0x00E38DCA */
    uint8_t current_window; /* 0x00E38DDA */
    uint8_t previous_window; /* 0x00605958, low byte */
    const PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const uint8_t *route_kinds;    /* 0x007770F0, BYTE per 0x144-byte route */
    void (*apply_finance)(void *user_data, int32_t player, int32_t amount); /* 0x004E9680 */
    void (*refresh_finance)(void *user_data); /* 0x00404350 */
    void (*refresh_city)(void *user_data); /* 0x004051A0 */
    void (*show_dialog)(void *user_data, int32_t message,
        enum PharaohEditorDialogAction action, int32_t style); /* 0x004264D0 */
    void (*open_selection)(void *user_data,
        PharaohSelectionPopupRequest request); /* 0x00403C00 */
    void *user_data;
} PharaohEditorPopupState;

void pharaoh_editor_confirm_city_payment(PharaohEditorPopupState *state);
void pharaoh_editor_request_city_payment(PharaohEditorPopupState *state);
void pharaoh_editor_open_word_choice(PharaohEditorPopupState *state);
void pharaoh_editor_open_alternate_choice(PharaohEditorPopupState *state);
void pharaoh_editor_open_category_choice(PharaohEditorPopupState *state);
void pharaoh_editor_open_alternate_choice_from_first(PharaohEditorPopupState *state); /* 0x004092B0 */
void pharaoh_editor_open_alternate_choice_from_second(PharaohEditorPopupState *state); /* 0x00409300 */

#endif
