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

/* The cells of the list's choose action 0x00403950. */
struct PharaohEmpireObjectRecord;
typedef struct PharaohEditorSelectChooseState {
    const uint8_t *heading;                     /* 0x006057F0 */
    const int32_t *button_parameter;            /* 0x00D3B198 */
    const int32_t *rows;                        /* 0x00605950 */
    int32_t *has_footer;                        /* 0x00605A58 */
    const int32_t *target_kind;                 /* 0x0060592C */
    uint8_t *current_window;                    /* 0x00E38DDA */
    const int32_t *selected_object;             /* 0x0077591C */
    struct PharaohEmpireObjectRecord *objects;  /* 0x0077F748 */
    const int32_t *items;                       /* 0x006057F4, 78 entries */
    uint8_t *const *target8;                    /* 0x00605930 */
    int16_t *const *target16;                   /* 0x00605934 */
    int32_t *const *target32;                   /* 0x00605938 */
    const int32_t *text_base;                   /* 0x00605940 */
    const int32_t *use;                         /* 0x0060593C */
    const int32_t *new_map_size;                /* 0x00605A18 */
    const int32_t *editor_flag;                 /* 0x00605A3C */
    const uint32_t *previous_window;            /* 0x00605958 */
    uint32_t *window_refresh_interval;          /* 0x00E38DDC */
    uint8_t *redraw;                            /* 0x00E38DCA */
    PharaohEditorSelectAction **on_choose;      /* 0x00605A50 */
} PharaohEditorSelectChooseState;
typedef struct PharaohEditorSelectChooseOperations {
    void *user_data;
    int32_t (*count_food_kinds)(void *user_data);                   /* 0x00443710 */
    uint8_t (*resource_available)(void *user_data, int32_t resource); /* 0x00442870 AL */
    void (*warning)(void *user_data, int32_t text);                 /* 0x005344C0 */
    void (*map_reset)(void *user_data, int32_t size);               /* 0x004DE430 */
    void (*record_pool_clear)(void *user_data);                     /* 0x00444B10 */
    void (*walkers_reset)(void *user_data);                         /* 0x004BB090 */
} PharaohEditorSelectChooseOperations;
/* Complete C translation of Pharaoh.exe 0x00403950, the list buttons'
   choose action: stores the chosen item through the target of its kind
   (the empire editor's food rows keep at most four food kinds and meat
   needs straw), resets the map for the New map list and returns to the
   previous window. */
void pharaoh_editor_select_list_choose(const PharaohEditorSelectChooseState *state,
    const PharaohEditorSelectChooseOperations *ops);

#endif
