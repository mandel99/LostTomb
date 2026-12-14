#pragma once

#include <stdint.h>

/* Bind these to the canonical owners named in the comments. */
typedef struct CheatWindowOperations {
    void *userData;
    void (*panel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);         /* 0x00536820 */
    void (*innerPanel)(void *, int32_t x, int32_t y, int32_t w, int32_t h);   /* 0x00536A30 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t w, int32_t h,
        uint32_t focused);                                                    /* 0x00536C30 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y, int32_t fontId,
        uint16_t color);                                                      /* 0x004CCBB0 */
    void (*cursorReset)(void *);                                             /* 0x004CC540 */
    void (*rawText)(void *, const char *text, int32_t x, int32_t y, int32_t fontId,
        uint16_t color);                                                      /* 0x004CC770 */
    void (*cursor)(void *, int32_t x, int32_t y, int32_t color);              /* 0x00537140 */
    void (*inputActivate)(void *, int32_t field);                            /* 0x004CC500 */
    int32_t (*buttonsFocus)(void *, int32_t x, int32_t y);                   /* 0x00426450, buttons 0x0057C560 */
    int32_t (*buttonsMouse)(void *, int32_t x, int32_t y);                   /* 0x004261D0, buttons 0x0057C560 */
    void (*warning)(void *, int32_t message);                                 /* 0x004E2970 (m, 0, 0) */
    void (*submit)(void *);                                                   /* 0x0041D3F0 */
} CheatWindowOperations;

typedef struct CheatWindowState {
    const int32_t *originX, *originY;     /* 0x00E38DA8/0x00E38DA4 */
    int32_t *focus;                         /* 0x007027E4 */
    uint8_t *cheatsEnabled;                /* 0x007027E0 */
    const char *text;                       /* 0x007027EC */
    const int32_t *enterPressed;           /* 0x00E20998 */
    const int32_t *fontNormal, *fontInput; /* 0x00F56F8C/0x00F56F9C */
} CheatWindowState;

/* Complete typed C translations of Pharaoh.exe entries. */
void CheatWindowDraw(const CheatWindowState *s,
    const CheatWindowOperations *o);                                   /* 0x0041D210 */
void CheatWindowHandleInput(const CheatWindowState *s,
    const CheatWindowOperations *o);                                   /* 0x0041D310 */
void CheatWindowDisable(const CheatWindowState *s,
    const CheatWindowOperations *o);                                   /* 0x0041D3A0 */
