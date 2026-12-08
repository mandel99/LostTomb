#ifndef PHARAOH_EDITOR_MONUMENT_BUTTONS_H
#define PHARAOH_EDITOR_MONUMENT_BUTTONS_H

#include "pharaoh/monuments/definitions.h"

#include <stdint.h>

enum PharaohEditorListTargetWidth {
    PHARAOH_EDITOR_TARGET_INT8 = 1,
    PHARAOH_EDITOR_TARGET_INT16 = 2
};

/* The native 16-byte monument definition rows at 0x005D19C8. */
typedef PharaohMonumentDefinition PharaohEditorMonumentDefinition;

typedef struct PharaohEditorMonumentState {
    int32_t display_mode;                              /* 0x00E38E68 */
    int32_t button_parameter;                          /* 0x00D3B198 */
    int16_t *monument_definition_ids;                  /* 0x00784DE0 */
    uint8_t *animation_set;                            /* 0x00784CBC */
    int32_t definition_count;                          /* 38 from 0x00426B30 */
    const PharaohEditorMonumentDefinition *definitions; /* 0x005D19C8 */
    int32_t *provisions_needed;                        /* 0x00784DE8 */
    int32_t *select_items;                             /* 0x006057F4 */
    uint8_t *current_screen;                           /* 0x00E38DDA */
    uint8_t *redraw_requested;                         /* 0x00E38DCA */
} PharaohEditorMonumentState;

typedef struct PharaohEditorMonumentOperations {
    void *user_data;
    /* 0x0040C8B0 */
    int32_t (*goods_available)(void *user_data, int32_t definition_id);
    /* 0x0040CB40, which takes the definition row by value */
    int32_t (*definition_allowed)(void *user_data, int32_t era,
        const PharaohEditorMonumentDefinition *definition);
    /* 0x00403C00 */
    void (*open_list)(void *user_data, int32_t x, int32_t y,
        int32_t count, int32_t language_group, void *target,
        enum PharaohEditorListTargetWidth target_width,
        int32_t items_prepared, int32_t in_editor, int32_t rows);
    /* 0x00442870 */
    int32_t (*resource_available)(void *user_data, int32_t resource);
    /* 0x0040CC40 */
    int32_t (*provision_kind_count)(void *user_data, int32_t monument);
    /* 0x004264D0 */
    void (*show_popup)(void *user_data, int32_t message);
    /* 0x00403790 */
    void (*open_numeric_input)(void *user_data, int32_t x, int32_t y,
        int32_t digits, int32_t *target);
} PharaohEditorMonumentOperations;

/* Complete typed translations of native callback entries 0x0040C8A0,
   0x0040C920 and 0x0040CBE0. Their old typed LostTomb owner was recovered
   from the retired instruction-level callback cohort. */
void pharaoh_editor_open_monuments(PharaohEditorMonumentState *state);
void pharaoh_editor_select_monument(PharaohEditorMonumentState *state,
    const PharaohEditorMonumentOperations *operations);
void pharaoh_editor_set_monument_era(PharaohEditorMonumentState *state,
    const PharaohEditorMonumentOperations *operations);

/* Complete typed translation of native callback entry 0x0040CC80. */
void pharaoh_editor_edit_burial_provision(
    PharaohEditorMonumentState *state,
    const PharaohEditorMonumentOperations *operations);

#endif
