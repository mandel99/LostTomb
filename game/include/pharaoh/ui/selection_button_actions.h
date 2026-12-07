#ifndef PHARAOH_UI_SELECTION_BUTTON_ACTIONS_H
#define PHARAOH_UI_SELECTION_BUTTON_ACTIONS_H

#include <stdint.h>

typedef struct PharaohSelectionButtonState {
    uint32_t toggle; /* 0x00EADD44 */
    uint32_t selection_mode; /* 0x00EADCC0 */
    uint32_t selected_building; /* 0x00EADD6C */
    uint32_t button_parameter; /* 0x00D3B198 */
    uint32_t current_player; /* 0x00EAAC28 */
    int32_t primary_count; /* 0x00F53DD8 */
    int32_t secondary_count; /* 0x00F53E6C */
    const uint32_t *offsets; /* 0x00F53E70 */
    /* Storage id BYTE of building record 0, stride 0x108 bytes. */
    const uint8_t *building_storage_ids; /* 0x00799A99 */
    /* Resource mode bytes of storage record 0, stride 196 bytes. */
    uint8_t *storage_records; /* 0x007900C2 */
    /* Selected building DWORD of player record 0, stride 0x49D8 bytes. */
    uint32_t *player_selected_building; /* 0x00EA5EE4 */
    uint8_t redraw_requested; /* 0x00E38DCA */
} PharaohSelectionButtonState;

/* Concrete borrowed fields for the same four algorithms. resource_states is
 * the selected196-byte storage record's actual36-byte mode field; the caller
 * resolves storage_id from its real building view, not a copied owner array.
 * player_selected_building is the actual selected player's EA5EE4 DWORD.
 * Unused branch fields may be NULL; a reached branch requires its real field. */
typedef struct PharaohSelectionButtonBorrowedState {
    volatile uint32_t *toggle;                    /* 0x00EADD44 */
    volatile uint32_t *selection_mode;            /* 0x00EADCC0 */
    const volatile uint32_t *selected_building;   /* 0x00EADD6C */
    const volatile uint32_t *button_parameter;    /* 0x00D3B198 */
    const volatile int32_t *primary_count;        /* 0x00F53DD8 */
    const volatile int32_t *secondary_count;      /* 0x00F53E6C */
    const uint32_t *offsets;                      /* 0x00F53E70 */
    volatile uint8_t *resource_states;            /* 0x007900C2 + owner*196 */
    volatile uint32_t *player_selected_building;  /* 0x00EA5EE4 + player*0x49D8 */
    volatile uint8_t *redraw_requested;           /* 0x00E38DCA */
} PharaohSelectionButtonBorrowedState;

void pharaoh_selection_toggle_borrowed(const PharaohSelectionButtonBorrowedState *);
void pharaoh_selection_enable_mode_borrowed(const PharaohSelectionButtonBorrowedState *);
void pharaoh_selection_mark_primary_borrowed(const PharaohSelectionButtonBorrowedState *);
void pharaoh_selection_apply_borrowed(const PharaohSelectionButtonBorrowedState *);

void pharaoh_selection_toggle(PharaohSelectionButtonState *state);
void pharaoh_selection_enable_mode(PharaohSelectionButtonState *state);
void pharaoh_selection_mark_primary(PharaohSelectionButtonState *state);
void pharaoh_selection_apply(PharaohSelectionButtonState *state);

#endif
