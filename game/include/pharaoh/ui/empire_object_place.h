#ifndef PHARAOH_UI_EMPIRE_OBJECT_PLACE_H
#define PHARAOH_UI_EMPIRE_OBJECT_PLACE_H

#include <stdint.h>

typedef struct PharaohEmpireObjectPlaceOperations {
    void *user_data;
    void (*show_warning)(void *, int32_t text, int32_t flags);   /* 0x004264D0 (0x22, empty 0x0051F780, 1) */
    void (*rebuild_routes)(void *);                              /* 0x004426C0 */
    void (*refresh_cities)(void *);                              /* 0x00444720 */
} PharaohEmpireObjectPlaceOperations;

typedef struct PharaohEmpireObjectPlaceContext {
    const uint8_t *mouse_left, *mouse_right, *mouse_middle; /* 0x00E38E00/0x00E38E04/0x00E38E03 */
    const int32_t *mouse_x, *mouse_y;          /* 0x00E38E34/0x00E38E30 */
    const int32_t *inset_x, *inset_top, *inset_bottom; /* 0x005D2A18/0x005D2A1C/0x005D2A20 */
    const int32_t *window_width, *window_height; /* 0x00E38D9C/0x00E38D98 */
    uint8_t *objects;                          /* 0x0077F748, stride 0x62 */
    const uint8_t *route_in_use;               /* 0x0077DE6A, 60 entries, stride 0x6A */
    const int32_t *placing_kind;               /* 0x00775920 */
    const int32_t *placing_image;              /* 0x00775924 */
    int32_t *warning_kind;                     /* 0x00775928 */
    const int32_t *ornament_base, *ornament_max; /* 0x00F56A0C/0x00F56A14 */
    int32_t *selected_object;                  /* 0x0077591C */
    const int32_t *image_count;                /* 0x0126517C */
    const uint8_t *image_records;              /* 0x010D6A00, 0x40 bytes: WORD +0x0C width, +0x0E height */
    const int32_t *editing_secondary;          /* 0x00784CB4 */
    const int32_t *scroll_x, *scroll_y;        /* 0x00775910/0x0077590C */
    int32_t *drag_state;                       /* 0x005D2A2C */
    uint8_t *redraw;                           /* 0x00E38DCA */
} PharaohEmpireObjectPlaceContext;

/* Complete typed C translation of Pharaoh.exe 0x00407620: places or moves
   the empire editor object `index` at the cursor inside the map view. A
   new city (kind 1) is refused with warning 4 when all 60 routes are used;
   ornaments (kind 0) store their clamped variant. Text labels (kind 2) are
   90x20. With `editing_secondary` the second position (+0x14/+0x16) moves
   and the first only unless `keep_primary`. */
void pharaoh_empire_object_place(const PharaohEmpireObjectPlaceContext *c,
    const PharaohEmpireObjectPlaceOperations *o, int32_t index, int32_t keep_primary);

/* The empire editor's tool, image and object buttons. Objects are the
   200 records of 0x0077F748 (kind 0 ornament, 1 city). */
typedef struct PharaohEmpireEditorButtons {
    int32_t *button_parameter;          /* 0x00D3B198 */
    const int32_t *object_count;        /* 0x00775918 */
    int32_t *selected_object;           /* 0x0077591C */
    int32_t *selected_image;            /* 0x00775924 */
    int32_t *tool;                      /* 0x00775928 */
    int32_t *new_object;                /* 0x005D2A30 */
    uint8_t *objects;                   /* 0x0077F748, 0x62 bytes each */
    uint8_t *placements;                /* 0x00776FB0, 0x144 bytes each */
    const int32_t *image_base;          /* 0x00F56A0C */
    const int32_t *image_limit;         /* 0x00F56A14 */
    const uint8_t *current_window;      /* 0x00E38DDA */
    uint8_t *redraw_requested;          /* 0x00E38DCA */
    const void *no_operation;           /* the empty popup callback, native 0051F780 */
    void *user_data;
    uint8_t (*food_kinds_valid)(void *);                                  /* 0x00409820 */
    void (*open_popup)(void *, int32_t key, const void *callback, int32_t mode); /* 0x004264D0 */
    void (*city_return)(void *);                                          /* 0x0040B590 */
    int32_t (*free_slot)(void *);                                         /* 0x00407340 */
    void (*remove_object)(void *, int32_t index);                         /* 0x00442540 */
    void (*update_hit_index)(void *);                                     /* 0x00442500 */
    void (*init_cities)(void *);                                          /* 0x00444720 */
    uint16_t (*city_image)(void *, int32_t index);                        /* 0x004425C0 */
    void (*load_empire)(void *, int32_t slot);                            /* 0x00444270 */
} PharaohEmpireEditorButtons;

void pharaoh_empire_editor_tool(const PharaohEmpireEditorButtons *b); /* 0x00407370 */
void pharaoh_empire_editor_load(const PharaohEmpireEditorButtons *b); /* 0x004074C0 */
void pharaoh_empire_editor_step_image(const PharaohEmpireEditorButtons *b); /* 0x004074E0 */
void pharaoh_empire_editor_step_object(const PharaohEmpireEditorButtons *b); /* 0x004075A0 */

#endif
