#ifndef PHARAOH_EDITOR_SELECT_LIST_H
#define PHARAOH_EDITOR_SELECT_LIST_H

#include <stdbool.h>
#include <stdint.h>

enum { PHARAOH_EDITOR_SELECT_LIST_CAPACITY = 78 };

typedef void PharaohEditorSelectAction(void);

typedef struct PharaohEditorSelectButton {
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
    PharaohEditorSelectAction *left_action;
    PharaohEditorSelectAction *right_action;
    uint8_t activated;
    uint8_t unknown_11;
    uint8_t unknown_12;
    uint8_t trigger;
    int32_t parameter;
    int16_t parameter2;
    int16_t parameter3;
} PharaohEditorSelectButton;

/* The native list globals; the actions are the fixed code addresses
   0x00403950 (choose) and 0x0051F780 (no right-click action). */
typedef struct PharaohEditorSelectListState {
    int32_t *x;                                 /* 0x00605954 */
    int32_t *y;                                 /* 0x0060594C */
    int32_t *count;                             /* 0x00605948 */
    int32_t *rows;                              /* 0x00605950 */
    int32_t *columns;                           /* 0x006057EC */
    int32_t *language_group;                    /* 0x00605944 */
    int32_t *text_base;                         /* 0x00605940 */
    uint8_t **target8;                          /* 0x00605930 */
    int16_t **target16;                         /* 0x00605934 */
    int32_t **target32;                         /* 0x00605938 */
    int32_t *use;                               /* 0x0060593C */
    int32_t *target_kind;                       /* 0x0060592C */
    uint8_t *heading;                           /* 0x006057F0 */
    PharaohEditorSelectAction **on_choose;     /* 0x00605A50 */
    int32_t *items;                             /* 0x006057F4, 78 entries */
    PharaohEditorSelectButton *buttons;         /* 0x00704DC8, 78 entries */
    uint32_t *previous_window;                  /* 0x00605958 */
    uint8_t *current_window;                    /* 0x00E38DDA */
    uint32_t *window_refresh_interval;          /* 0x00E38DDC */
    PharaohEditorSelectAction *select_action;
    PharaohEditorSelectAction *no_action;
} PharaohEditorSelectListState;

/* Complete C translation of Pharaoh.exe 0x00403C00; the native reads
   keep_items and in_editor as bytes. */
void pharaoh_editor_select_list_open(const PharaohEditorSelectListState *state,
    int32_t x, int32_t y, int32_t count, int32_t group,
    int32_t text_base, uint8_t *target8, int16_t *target16,
    int32_t *target32, int32_t use, int32_t target_kind,
    uint8_t keep_items, PharaohEditorSelectAction *on_choose,
    uint8_t in_editor, int32_t rows, int32_t heading);

#endif
