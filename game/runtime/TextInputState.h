#pragma once

#include <stdint.h>

#include "ui/BitmapFont.h"

enum { TextInputFieldSlots = 20 };

/* The native text-input globals: one parallel array per field property,
   indexed by field id. Each member points at the actual global. */
typedef struct TextInputState {
    char **textBuffers;               /* 0x00E2079C */
    int32_t *maxLengths;              /* 0x00E208F0 */
    int32_t *widths;                   /* 0x00E20850 */
    uint8_t *restrictPunctuation;     /* 0x00E2083C */
    uint32_t *fontIds;                /* 0x00E20940 */
    int32_t *cursorPositions;         /* 0x00E207EC */
    int32_t *textLengths;             /* 0x00E208A0 */
    int32_t *activeField;             /* 0x00E20990 */
    uint8_t *insertMode;              /* 0x00E2079B */
    int32_t *returnPressed;           /* 0x00E20998 */
    int32_t *captureLimitState;      /* 0x00E20994 */
    BitmapTextDrawState drawing; /* actual shared cursor/anchor globals */
    /* adapter: the font object of a native font id */
    const BitmapFont *(*resolveFont)(void *userData, uint32_t fontId);
    void *fontUserData;
} TextInputState;

/* C storage of the globals above, for hosts without the native image. */
typedef struct TextInputGlobals {
    char *textBuffers[TextInputFieldSlots];
    int32_t maxLengths[TextInputFieldSlots];
    int32_t widths[TextInputFieldSlots];
    uint8_t restrictPunctuation[TextInputFieldSlots];
    uint32_t fontIds[TextInputFieldSlots];
    int32_t cursorPositions[TextInputFieldSlots];
    int32_t textLengths[TextInputFieldSlots];
    int32_t activeField;
    uint8_t insertMode;
    int32_t returnPressed, captureLimitState;
} TextInputGlobals;

/* Point state at globals and bind the renderer to the actual cursor
   positions and active slot. */
void TextInputBindDrawing(TextInputState *state,
    TextInputGlobals *globals);

void TextInputFieldInitialize(TextInputState *state,
    int32_t fieldId, char *textBuffer, int32_t maxLength, int32_t width,
    uint8_t restrictPunctuation, uint32_t fontId);
void KeyboardReturn(TextInputState *state);
void KeyboardInsert(TextInputState *state);
void KeyboardLeft(TextInputState *state);
void KeyboardHome(TextInputState *state);
void KeyboardEnd(TextInputState *state);
void TextCursorReset(TextInputState *state);
void TextInsertGap(char *start, char *cursor);
void KeyboardRight(TextInputState *state);
uint8_t TextNextCharacter(const char *text, int32_t *index);
void TextInputActivate(
    TextInputState *state, int32_t fieldId);
void TextInputUpdateCursor(TextInputState *state);
void TextInputInsert(
    TextInputState *state, uint8_t character);
void KeyboardCharacter(
    TextInputState *state, uint8_t character);
void KeyboardBackspace(TextInputState *state);
void KeyboardDelete(TextInputState *state);
void KeyboardDeleteThunk(TextInputState *state);
