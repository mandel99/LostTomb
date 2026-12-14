#pragma once

#include <stdint.h>

/* Native 0x40-byte list record (0x006FDD08): icons at +0x20 (x, y, extra)
   stride 12, icon count +0x38. */
typedef struct IconRowRecord {
    uint8_t reserved00[0x20];
    int32_t icons[2][3];  /* x, y, extra; the native count may run past +0x38 */
    int32_t iconCount;
    uint8_t reserved3c[4];
} IconRowRecord;

typedef struct IconRowPickState {
    const uint8_t *leftWentUp;          /* 0x00E38E04 */
    const int8_t *selectedRow;           /* 0x00E38EAB */
    const IconRowRecord *rows;     /* 0x006FDD08 */
    const int32_t *rowCount;             /* 0x006FF608 */
    const int32_t *mouseX, *mouseY;     /* 0x00E38E34/0x00E38E30 */
    const int32_t *originX, *originY;   /* 0x00E38DA8/0x00E38DA4 */
    uint8_t *picked;                      /* 0x007027A4, 1-based */
    uint8_t *redrawRequested;            /* 0x00E38DCA */
} IconRowPickState;

/* Complete typed C translation of Pharaoh.exe 0x00419090: a click on one of
   the selected row's 44x44 icons stores its 1-based index. The native fanfare
   request (0x0047D350 with "wavs\\Fanfare_Nu1/5.wav") is a no-op stub. An
   invalid row index makes the native read address 0x38; it picks nothing here. */
void IconRowPick(const IconRowPickState *s);
