#pragma once

#include <stdint.h>

typedef struct NoticeScreenOperations {
    void *userData;
    void (*image)(void *, int32_t image, int32_t x, int32_t y);          /* 0x0053E590 */
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                          /* 0x00536820 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);                 /* 0x004CCB30 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);                 /* 0x004CCFD0 */
} NoticeScreenOperations;

typedef struct NoticeScreenState {
    const int32_t *originX, *originY;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *screenWidth, *screenHeight; /* 0x00E38DB0/0x00E38DAC */
    int32_t *panelX, *panelY;                  /* 0x00F53DB8/0x00F53DB4 */
    int32_t *backgroundX, *backgroundY;        /* 0x00D3B56C/0x00D3B568 */
    int32_t *backgroundWidth, *backgroundHeight; /* 0x00D3B574/0x00D3B570 */
    const int32_t *backgroundImage;             /* 0x00F55BFC */
    const int32_t *fontTitle, *fontNormal;     /* 0x00F56FB4/0x00F56F8C */
} NoticeScreenState;

/* Complete typed C translation of Pharaoh.exe 0x00417F10: a 1024x768
   background centred on the screen with a group 0x3E notice panel. */
void NoticeScreenDraw(const NoticeScreenState *s,
    const NoticeScreenOperations *o);
