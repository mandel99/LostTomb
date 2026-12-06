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

#endif
