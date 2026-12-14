#pragma once

#include <stdint.h>

#include "ui/ImageButtonInput.h"

/* Bind these to the canonical drawing/input owners named in the comments. */
typedef struct PopupMessageOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t widthBlocks,
        int32_t heightBlocks);                                         /* 0x00536820 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);                /* 0x004CCB30 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color);                /* 0x004CCFD0 */
    int32_t (*textWidth)(void *, int32_t group, int32_t entry, int32_t fontId); /* 0x004CC6C0 */
    void (*buttonsDraw)(void *, int32_t x, int32_t y, ImageButtonRecord *buttons,
        int32_t count);                                                  /* 0x00425730 */
    int32_t (*buttonsMouse)(void *, int32_t x, int32_t y, ImageButtonRecord *buttons,
        int32_t count);                                                  /* 0x00425990 */
} PopupMessageOperations;

typedef void (*PopupCloseCallback)(void);

typedef struct PopupMessageState {
    const int32_t *x, *y;                 /* 0x00705718/0x00705714 */
    const int32_t *textId;               /* 0x00705710 */
    const int32_t *buttonCount;          /* 0x00705708 */
    PopupCloseCallback *onClose;  /* 0x00705704 */
    const uint8_t *returnWindow;         /* 0x0070570C */
    ImageButtonRecord *buttons;    /* 0x005C8168 */
    const int32_t *fontTitle, *fontNormal; /* 0x00F56FB4/0x00F56F8C */
    const uint8_t *rightWentDown;       /* 0x00E38DF8 */
    uint8_t *mouseHandled;               /* 0x00E38DC9 */
    uint8_t *redrawRequested;            /* 0x00E38DCA */
    uint8_t *currentWindow;              /* 0x00E38DDA */
} PopupMessageState;

/* Complete typed C translations of Pharaoh.exe entries. */
void PopupMessageDrawBackground(const PopupMessageState *s,
    const PopupMessageOperations *o);                             /* 0x00425570 */
void PopupMessageDrawForeground(const PopupMessageState *s,
    const PopupMessageOperations *o);                             /* 0x00425640 */
void PopupMessageHandleInput(const PopupMessageState *s,
    const PopupMessageOperations *o);                             /* 0x00426530 */
