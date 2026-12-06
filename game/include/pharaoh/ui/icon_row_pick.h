#ifndef PHARAOH_UI_ICON_ROW_PICK_H
#define PHARAOH_UI_ICON_ROW_PICK_H

#include <stdint.h>

/* Native 0x40-byte list record (0x006FDD08): icons at +0x20 (x, y, extra)
   stride 12, icon count +0x38. */
typedef struct PharaohIconRowRecord {
    uint8_t reserved_00[0x20];
    int32_t icons[2][3];  /* x, y, extra; the native count may run past +0x38 */
    int32_t icon_count;
    uint8_t reserved_3c[4];
} PharaohIconRowRecord;

typedef struct PharaohIconRowPickState {
    const uint8_t *left_went_up;          /* 0x00E38E04 */
    const int8_t *selected_row;           /* 0x00E38EAB */
    const PharaohIconRowRecord *rows;     /* 0x006FDD08 */
    const int32_t *row_count;             /* 0x006FF608 */
    const int32_t *mouse_x, *mouse_y;     /* 0x00E38E34/0x00E38E30 */
    const int32_t *origin_x, *origin_y;   /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *picked;                      /* 0x007027A4, 1-based */
    uint8_t *redraw_requested;            /* 0x00E38DCA */
} PharaohIconRowPickState;

/* Complete typed C translation of Pharaoh.exe 0x00419090: a click on one of
   the selected row's 44x44 icons stores its 1-based index. The native fanfare
   request (0x0047D350 with "wavs\\Fanfare_Nu1/5.wav") is a no-op stub. An
   invalid row index makes the native read address 0x38; it picks nothing here. */
void pharaoh_icon_row_pick(const PharaohIconRowPickState *s);

#endif
