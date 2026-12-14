#include "runtime/TextInputState.h"

#include "core/MemoryStrings.h"

/* Native entrypoints that other entrypoints call stay out of line. */
void TextInputBindDrawing(TextInputState *state,
    TextInputGlobals *globals)
{
    state->textBuffers = globals->textBuffers;
    state->maxLengths = globals->maxLengths;
    state->widths = globals->widths;
    state->restrictPunctuation = globals->restrictPunctuation;
    state->fontIds = globals->fontIds;
    state->cursorPositions = globals->cursorPositions;
    state->textLengths = globals->textLengths;
    state->activeField = &globals->activeField;
    state->insertMode = &globals->insertMode;
    state->returnPressed = &globals->returnPressed;
    state->captureLimitState = &globals->captureLimitState;
    state->drawing.cursorSlot = state->activeField;
    state->drawing.cursorLimits = state->cursorPositions;
}

/* Complete C translation of Pharaoh.exe 0x004CC560. Its stack order is
   (field, buffer, maxLength, width, restrictPunctuation, font): the
   cells are 0x00E2079C, 0x00E208F0, 0x00E20850, 0x00E2083C and 0x00E20940,
   and it clears 0x00E208A0, 0x00E207EC, 0x00E20994 and 0x00E20794. */
void TextInputFieldInitialize(TextInputState *state,
    int32_t fieldId, char *textBuffer, int32_t maxLength, int32_t width,
    uint8_t restrictPunctuation, uint32_t fontId)
{
    state->textBuffers[fieldId] = textBuffer;
    state->maxLengths[fieldId] = maxLength;
    state->widths[fieldId] = width;
    state->restrictPunctuation[fieldId] = restrictPunctuation;
    state->fontIds[fieldId] = fontId;
    state->textLengths[fieldId] = 0;
    state->cursorPositions[fieldId] = 0;
    *state->captureLimitState = 0;
    *state->drawing.anchorY = 0;
}

/* Complete C translations of Pharaoh.exe 0x004CC320, 0x004CC360,
   0x004CC370, 0x004CC3C0, 0x004CC3E0 and 0x004CC540. */
void KeyboardReturn(TextInputState *state)
{
    *state->returnPressed = 1;
}

void KeyboardInsert(TextInputState *state)
{
    *state->insertMode ^= 1u;
}

void KeyboardLeft(TextInputState *state)
{
    int32_t *position = &state->cursorPositions[*state->activeField];
    if (*position > 0) --*position;
}

__declspec(noinline) void KeyboardHome(TextInputState *state)
{
    state->cursorPositions[*state->activeField] = 0;
}

__declspec(noinline) void KeyboardEnd(TextInputState *state)
{
    state->cursorPositions[*state->activeField] =
        state->textLengths[*state->activeField];
}

void TextCursorReset(TextInputState *state)
{
    *state->drawing.anchorCaptured = 0;
    *state->drawing.characterIndex = 0;
    *state->drawing.anchorAdvance = 0;
    *state->drawing.cursorX = 0;
    *state->drawing.cursorY = 0;
}

/* Complete C translation of Pharaoh.exe 0x004CBF10. */
__declspec(noinline) void TextInsertGap(char *start, char *cursor)
{
    cursor[1] = 0;
    while (start < cursor) {
        *cursor = cursor[-1];
        --cursor;
    }
}

/* Complete C translation of Pharaoh.exe 0x004CC390. */
void KeyboardRight(TextInputState *state)
{
    int32_t *position = &state->cursorPositions[*state->activeField];
    if (*position < state->textLengths[*state->activeField]) ++*position;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004CCB00. */
__declspec(noinline) uint8_t TextNextCharacter(const char *text, int32_t *index)
{
    const uint8_t value = (uint8_t)text[*index];
    if (value == 0) {
        *index = 0;
        return 0x20;
    }
    ++*index;
    return value;
}

/* Complete C translation of Pharaoh.exe 0x004CC500. */
__declspec(noinline) void TextInputActivate(
    TextInputState *state, int32_t fieldId)
{
    int32_t index = 0;
    int32_t *length = &state->textLengths[fieldId];
    *state->activeField = fieldId;
    *length = 0;
    if (state->maxLengths[fieldId] >= 0) {
        do {
            if (state->textBuffers[fieldId][index] == 0) return;
            ++index;
            ++*length;
        } while (index <= state->maxLengths[fieldId]);
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004CC1B0. */
__declspec(noinline) void TextInputUpdateCursor(TextInputState *state)
{
    const int32_t fieldId = *state->activeField;
    int32_t *cursor;
    int32_t measuredWidth;

    *state->captureLimitState = 0;
    if (fieldId <= 0) return;

    const BitmapFont *const font = state->resolveFont(
        state->fontUserData, state->fontIds[fieldId]);
    measuredWidth = BitmapTextWidthNative(font,
        (const uint8_t *)state->textBuffers[fieldId],
        BitmapNativeGlyphMap(), font->currentGlyph);
    cursor = &state->cursorPositions[fieldId];
    if (state->textLengths[fieldId] + 1 <= *cursor) {
        *cursor = state->textLengths[fieldId] + 1;
        *state->captureLimitState = 1;
    }
    if (state->maxLengths[fieldId] <= *cursor) {
        *cursor = state->maxLengths[fieldId];
        *state->captureLimitState = 2;
    }
    if (state->widths[fieldId] <= measuredWidth)
        *state->captureLimitState = 2;
    if (*cursor < 0) *cursor = 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x004CC400. */
__declspec(noinline) void TextInputInsert(
    TextInputState *state, uint8_t character)
{
    const int32_t fieldId = *state->activeField;
    char *text;
    int32_t cursor;

    if (fieldId <= 0) return;
    TextInputUpdateCursor(state);
    if (*state->captureLimitState == 2) return;

    text = state->textBuffers[fieldId];
    cursor = state->cursorPositions[fieldId];
    if (*state->insertMode == 0) {
        text[cursor] = (char)character;
        state->cursorPositions[fieldId] = cursor + 1;
        text[cursor + 1] = 0;
    } else if (state->textLengths[fieldId] < state->maxLengths[fieldId]) {
        TextInsertGap(text + cursor,
            text + state->textLengths[fieldId] + 1);
        text[cursor] = (char)character;
        state->cursorPositions[fieldId] = cursor + 1;
    }
}

/* Complete two-callee C translation of Pharaoh.exe 0x004CC250. */
void KeyboardCharacter(
    TextInputState *state, uint8_t character)
{
    uint8_t accepted = 0;
    const uint8_t restricted =
        state->restrictPunctuation[*state->activeField];

    if (character == ' ' || character == '-') accepted = 1;
    else if (character == ',' || character == '.' ||
             character == '?' || character == '!') accepted = !restricted;
    else if ((character >= '0' && character <= '9') ||
             (character >= 'a' && character <= 'z') ||
             (character >= 'A' && character <= 'Z') ||
             (character >= 0x80 && character <= 0x9a) ||
             (character >= 0xa0 && character <= 0xa7) ||
             character == 0xe1) accepted = 1;

    if (accepted) TextInputInsert(state, character);
    TextInputUpdateCursor(state);
}

/* Complete two-callee C translation of Pharaoh.exe 0x004CC4C0. */
__declspec(noinline) void KeyboardDelete(TextInputState *state)
{
    const int32_t fieldId = *state->activeField;
    if (fieldId > 0) {
        char *const text = state->textBuffers[fieldId];
        TextTruncateAtPointer(
            (unsigned char *)(text + state->cursorPositions[fieldId]),
            (unsigned char *)(text + state->textLengths[fieldId]));
        TextInputUpdateCursor(state);
    }
}

/* Native 0x004CC350 is a direct thunk to 0x004CC4C0. */
void KeyboardDeleteThunk(TextInputState *state)
{
    KeyboardDelete(state);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004CC330. */
void KeyboardBackspace(TextInputState *state)
{
    int32_t *const cursor = &state->cursorPositions[*state->activeField];
    if (*cursor > 0) {
        --*cursor;
        KeyboardDelete(state);
    }
}
