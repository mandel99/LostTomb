#pragma once

#include <stdint.h>

#include "ui/GenericButtonFocus.h"

/* Native drawing entry points used by the windows of 0x004D-0x0055, with the
   native argument lists. Bind each to the canonical clean owner named in the
   comment (the host supplies the owner contexts through userData). */
typedef struct WindowDrawOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                        /* 0x00536820 */
    void (*label)(void *, int32_t id, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t force, int32_t type, int32_t originX, int32_t originY); /* 0x004D6480 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font, uint16_t color, int32_t originX, int32_t originY); /* 0x004D62F0 */
    void (*number)(void *, int32_t value, char prefix, const char *suffix, int32_t x,
        int32_t y, int32_t font, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6860 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t width,
        int32_t height, int32_t flags, int32_t originX, int32_t originY); /* 0x004D63D0 */
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks, int32_t originX, int32_t originY);   /* 0x004D65B0 */
    void (*sprite)(void *, int32_t image, int32_t x, int32_t y);       /* 0x0053E590 */
    void (*fillRect)(void *, int32_t x, int32_t y, int32_t width, int32_t height,
        uint16_t color);                                               /* 0x004CD9D0 */
    void (*line)(void *, int32_t x1, int32_t y1, int32_t x2, int32_t y2,
        uint16_t color);                                               /* 0x004CD510 */
    void (*rect)(void *, int32_t x, int32_t y, int32_t width, int32_t height,
        int32_t color);                                                /* 0x004CD680 */
    void (*greyRect)(void *, int32_t x, int32_t y, int32_t width, int32_t height,
        int32_t mode);                                                 /* 0x004CF090 */
    void (*textRect)(void *, int32_t group, int32_t index, const int16_t *rect,
        int32_t font, int32_t color, int32_t dx, int32_t dy, int32_t originX,
        int32_t originY);                                             /* 0x004D6200 */
    void (*centeredRect)(void *, int32_t group, int32_t entry, const int16_t *rect,
        int32_t font, uint16_t color, int32_t paddingX, int32_t paddingY,
        int32_t originX, int32_t originY);                           /* 0x004D6380 */
    void (*borderRect)(void *, int32_t style, const int16_t *rect, int32_t selected,
        int32_t dx, int32_t dy);                                       /* 0x004CD1A0 */
    void (*imageButtons)(void *, int32_t x, int32_t y, ImageButtonRecord *buttons,
        int32_t count);                                                /* 0x00425730 */
    void (*textCursorReset)(void *);                                 /* 0x004CC540 */
    void (*string)(void *, const uint8_t *text, int32_t x, int32_t y, int32_t font,
        uint16_t color);                                               /* 0x004CC770 */
    void (*clearDisplay)(void *);                                     /* 0x004CF1C0 */
    void (*resetClip)(void *);                                        /* 0x005370D0 */
} WindowDrawOperations;

/* Shared window globals. fonts[] is the font id table at 0x00F56F8C
   (index = (address - 0x00F56F8C) / 4). */
typedef struct WindowGlobals {
    int32_t *originX;                /* 0x00E38DA8 */
    int32_t *originY;                /* 0x00E38DA4 */
    int32_t *screenWidth;            /* 0x00E38DB0 */
    int32_t *screenHeight;           /* 0x00E38DAC */
    int32_t *focus;                   /* 0x007056C8 */
    int32_t *panelX;                 /* 0x00F53F0C */
    int32_t *panelY;                 /* 0x00F53F08 */
    int32_t *panelWidth;             /* 0x00F53F04 */
    int32_t *panelHeight;            /* 0x00F53F00 */
    int32_t *openTicks;              /* 0x00F53F48 */
    int32_t *textWidth;              /* 0x00E20778 */
    const int32_t *fonts;             /* 0x00F56F8C */
    uint8_t *redrawRequest;          /* 0x00E38DCA (BYTE) */
} WindowGlobals;

enum {
    FontNormal = 0,      /* 0x00F56F8C */
    FontAlternate = 2,         /* 0x00F56F94 */
    FontHeading = 4,     /* 0x00F56F9C */
    FontHighlight = 6,   /* 0x00F56FA4 */
    FontFac = 8,         /* 0x00F56FAC */
    FontTitle = 10       /* 0x00F56FB4 */
};
