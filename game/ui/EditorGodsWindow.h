#pragma once

#include <stdint.h>

/* Native 28-byte generic button record (0x005C6CD8 and 0x005C6DF0 rows). */
typedef struct EditorGodsButton {
    uint8_t bytes[0x1c];
} EditorGodsButton;

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct EditorGodsOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536820 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t fontId, uint16_t color, int32_t originX, int32_t originY); /* 0x004D62F0 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6250 */
    void (*border)(void *, int32_t style, const EditorGodsButton *button,
        int32_t selected, int32_t dx, int32_t dy);                     /* 0x004CD1A0 */
    void (*buttonText)(void *, int32_t group, int32_t entry,
        const EditorGodsButton *button, int32_t fontId, uint16_t color,
        int32_t paddingX, int32_t paddingY, int32_t originX, int32_t originY); /* 0x004D6380 */
} EditorGodsOperations;

typedef struct EditorGodsState {
    const int32_t *originX, *originY;                 /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *focus;                               /* 0x007056C8 */
    const int32_t *fontTitle, *fontNormal, *fontLabel; /* 0x00F56FB4/F8C/F9C */
    const int16_t *godsEnabled;                        /* 0x007848E2, 5 WORDs */
    const int16_t *godsKnown;                          /* 0x00784DB0, 5 WORDs */
    const EditorGodsButton *enabledButtons;     /* 0x005C6CD8 */
    const EditorGodsButton *knownButtons;       /* 0x005C6DF0 */
} EditorGodsState;

/* Complete typed C translation of Pharaoh.exe 0x00537260. */
void EditorGodsWindowDraw(const EditorGodsState *s,
    const EditorGodsOperations *o);
