#pragma once

#include <stdint.h>

typedef struct FastForwardNoteOperations {
    void *userData;
    void (*drawPanel)(void *userData, int32_t x, int32_t y,
        int32_t widthBlocks, int32_t heightBlocks);        /* 0x00536820 */
    void (*drawWrappedLocalizedText)(void *userData, int32_t textGroup,
        int32_t textEntry, int32_t x, int32_t y, int32_t width,
        int32_t fontId, int32_t flags);                     /* 0x004CCB30 */
} FastForwardNoteOperations;

typedef struct FastForwardNoteContext {
    int32_t uiOriginX;          /* 0x00E38DA8 */
    int32_t uiOriginY;          /* 0x00E38DA4 */
    int32_t firstLineFontId;   /* 0x00F56FB4 */
    int32_t secondLineFontId;  /* 0x00F56F94 */
    const FastForwardNoteOperations *operations;
} FastForwardNoteContext;

/* Original Pharaoh.exe entry 0x00414C40. */
void FastForwardNoteDraw(
    const FastForwardNoteContext *context);
