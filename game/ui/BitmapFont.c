#include "ui/BitmapFont.h"

#include "runtime/TextLoading.h"
#include "runtime/TextInputState.h"
#include "runtime/StatusLogFormat.h"

#include <string.h>

/* Pinned EXE raw-byte map at 005E047C; printable entries start at 005E049C.
   This is copied data, not an address used by the restored process. */
/* 0x005E047C; the last 32 bytes are the native data that follows the map
   (0x005E057C), which 0x004CCA60 reads for character indexes 224..255. */
static const uint8_t nativeGlyphMap[288] = {
    0xb1, 0x01, 0x59, 0x01, 0x70, 0xb9, 0x4c, 0x00, 0x80, 0xf7, 0x51, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x73, 0x61, 0x76, 0x65, 0x5c, 0x00, 0x00, 0x00,
    0x00, 0x3f, 0x40, 0x00, 0x00, 0x41, 0x00, 0x4a, 0x43, 0x44, 0x42, 0x46, 0x4e, 0x45, 0x4f, 0x4d,
    0x3e, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x48, 0x49, 0x00, 0x47, 0x00, 0x4b,
    0x00, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29,
    0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x00, 0x63, 0x00, 0x00, 0x50,
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x65, 0x61, 0x56, 0x54, 0x51, 0x53, 0x01, 0x67, 0x81, 0x55, 0x57, 0x59, 0x6e, 0x5d, 0x69, 0x1b,
    0x6a, 0x67, 0x6d, 0x60, 0x5d, 0x5f, 0x64, 0x63, 0x19, 0x7b, 0x6b, 0x00, 0x6f, 0x00, 0x00, 0x00,
    0x52, 0x7f, 0x5e, 0x62, 0x66, 0x6c, 0x01, 0x0f, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x82, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
    0x72, 0x70, 0x71, 0x71, 0x69, 0x83, 0x6d, 0x65, 0x74, 0x6a, 0x73, 0x73, 0x77, 0x75, 0x76, 0x76,
    0x00, 0x6c, 0x7a, 0x78, 0x79, 0x79, 0x7b, 0x00, 0x84, 0x7e, 0x7c, 0x7d, 0x6b, 0x33, 0x00, 0x68,
    0x53, 0x52, 0x54, 0x51, 0x51, 0x85, 0x67, 0x65, 0x57, 0x56, 0x58, 0x55, 0x5b, 0x5a, 0x5c, 0x59,
    0x00, 0x66, 0x5f, 0x5e, 0x60, 0x60, 0x5d, 0x00, 0x86, 0x63, 0x62, 0x64, 0x61, 0x19, 0x00, 0x19,
    0x35, 0x35, 0x35, 0x00, 0x35, 0x35, 0x36, 0x00, 0x35, 0x36, 0x35, 0x00, 0x36, 0x35, 0x35, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0xe8, 0x03, 0x00, 0x00,
};

void BitmapTextDrawStateBind(BitmapTextDrawState *state,
    BitmapTextDrawGlobals *globals)
{
    state->cursorX = &globals->cursorX;
    state->cursorY = &globals->cursorY;
    state->encodedCharacterIndex = &globals->encodedCharacterIndex;
    state->hashMode = &globals->hashMode;
    state->characterIndex = &globals->characterIndex;
    state->anchorCaptured = &globals->anchorCaptured;
    state->anchorAdvance = &globals->anchorAdvance;
    state->anchorX = &globals->anchorX;
    state->anchorY = &globals->anchorY;
    state->previousSpace = &globals->previousSpace;
    state->duplicateSpace = &globals->duplicateSpace;
    state->outline = &globals->outline;
    state->verticalShadow = &globals->verticalShadow;
    state->diagonalShadow = &globals->diagonalShadow;
    state->currentGlyph = &globals->currentGlyph;
    state->color = &globals->color;
    state->resetFlag = &globals->resetFlag;
    state->fontIdLargeA = &globals->fontIdLargeA;
    state->fontIdLargeB = &globals->fontIdLargeB;
    state->fontIdSmall = &globals->fontIdSmall;
    state->baseline = &globals->baseline;
}

const uint8_t *BitmapNativeGlyphMap(void)
{
    return nativeGlyphMap;
}

/* Printable startup-label metrics. The full native owner below also exposes
   the live glyph write, control-byte map and image0 fallback. */
int32_t BitmapTextWidth(const BitmapFont *font,
    const uint8_t *text)
{
    int32_t width = 0;
    for (uint32_t i = 0; i < 10000 && text[i] != 0; ++i) {
        const uint8_t c = text[i];
        if (c == ' ') width += font->measureSpace;
        else if (c >= 32 && nativeGlyphMap[c] != 0) {
            const uint32_t image = font->firstImage + nativeGlyphMap[c] - 1u;
            if (image < font->imageCount)
                width += font->images[image].width + font->measureGap;
        }
    }
    return width;
}

/* Complete native004CBF30 over extracted font metrics and shared glyph state.
   Native font selection supplies space10/gap1 for groups640/641, space4/gap1
   for634, otherwise space6/gap0. The map is indexed by raw character bytes. */
__declspec(noinline) int32_t BitmapTextWidthNative(const BitmapFont *font,
    const uint8_t *text,const uint8_t glyphMap[256],uint32_t *currentGlyph)
{
    uint32_t width=0;
    for (uint32_t i=0;i<10000 && text[i];++i) {
        const uint8_t c=text[i];
        if (c==' ') width+=(uint32_t)font->measureSpace;
        else {
            const uint32_t glyph=glyphMap[c];*currentGlyph=glyph;
            if (glyph) {
                int32_t image=(int32_t)(font->firstImage+glyph-1u);
                if (image>=(int32_t)font->imageCount) image=0;
                width+=(uint32_t)(int32_t)font->images[image].width+
                    (uint32_t)font->measureGap;
            }
        }
    }
    return (int32_t)width;
}

/* Startup metrics adapter for004CC6C0. Full glyph bookkeeping is in the native owner below. The selected text
 * remains current, matching the native write to 0x00E20768. */
int32_t BitmapTextEntryWidth(const BitmapFont *font,
    TextSelection *selection, int32_t group, int32_t entry)
{
    TextSelect(selection, group, entry);
    return BitmapTextWidth(font,
        (const uint8_t *)selection->current);
}

/* Native004CC6C0 inlines004CC110 then calls004CBF30. */
int32_t BitmapTextEntryWidthNative(const BitmapFont *font,
    TextSelection *selection,int32_t group,int32_t entry,
    const uint8_t glyphMap[256],uint32_t *currentGlyph)
{
    TextSelect(selection,group,entry);
    return BitmapTextWidthNative(font,
        (const uint8_t *)selection->current,glyphMap,currentGlyph);
}

int32_t BitmapTextDrawAdvance(const BitmapFont *font,
    const uint8_t *text)
{
    int32_t width = 0;
    for (uint32_t i = 0; i < 10000 && text[i] != 0; ++i) {
        uint8_t c = text[i];
        if (c == '#' || c == '_') c = ' ';
        if (c < 32) continue;
        const uint8_t glyph = nativeGlyphMap[c];
        if (glyph == 0) {
            width += font->drawSpace;
        } else {
            const uint32_t image = font->firstImage + glyph - 1u;
            if (image < font->imageCount) {
                width += font->images[image].width + font->drawGap;
            }
        }
    }
    return width;
}

/* Complete typed C translation of Pharaoh.exe 0x004CCA60. The native glyph
   table is indexed by (source byte - 32); invalid metric indices use image 0,
   while the original computed image ID is still passed to the draw operation. */
__declspec(noinline) int32_t BitmapFontDrawGlyph(const BitmapFont *font,
    uint8_t characterIndex, int32_t x, int32_t y, uint16_t color,
    uint32_t *currentGlyph)
{
    uint32_t glyph;
    uint32_t image;
    uint32_t metricImage;
    int32_t accent;

    glyph = nativeGlyphMap[(uint32_t)characterIndex + 32u];
    *currentGlyph = glyph;
    if (glyph == 0) return 0;

    image = font->firstImage + glyph - 1u;
    metricImage = image;
    if ((int32_t)metricImage >= (int32_t)font->imageCount) metricImage = 0;

    accent = (int32_t)font->images[metricImage].height - font->baseline;
    if (accent < 0 || characterIndex < 0x60 ||
        characterIndex == 199 || characterIndex == 231) {
        accent = 0;
    }
    font->drawGlyph(font->userData, image, x, y - 3 - accent, color);
    return font->images[metricImage].width;
}

/* Native entrypoints stay out of line, as the separate native functions.
   Complete typed translation of Pharaoh.exe 0x004CC770. Mutable globals are
   carried explicitly so startup labels and interactive text share the native
   algorithm without hidden process-wide state. */
__declspec(noinline) void BitmapTextDrawNative(const BitmapFont *font,
    BitmapTextDrawState *state, const uint8_t *text,
    int32_t x, int32_t y, int32_t fontId, uint16_t color)
{
    BitmapFont drawFont = *font;
    int32_t space, spacing = 0;
    uint8_t character;

    if ((uint32_t)fontId == *state->fontIdLargeA) {
        space = 8; *state->baseline = 23;
    } else if ((uint32_t)fontId == *state->fontIdLargeB) {
        space = 8; *state->baseline = 24;
    } else if ((uint32_t)fontId == *state->fontIdSmall) {
        space = 4; spacing = 1; *state->baseline = 9;
    } else {
        space = 6; *state->baseline = 11;
    }
    drawFont.drawSpace = space;
    drawFont.drawGap = spacing;
    drawFont.baseline = *state->baseline;
    *state->color = color;
    character = *text;
    for (;;) {
        const uint8_t previous = character;
        uint8_t drawCharacter = character;
        int32_t advance = 0;
        if (character == 0) {
            if (!*state->anchorCaptured) {
                *state->anchorAdvance = 4;
                *state->anchorCaptured = 1;
                *state->anchorX = *state->cursorX;
                *state->anchorY = *state->cursorY;
            }
            *state->hashMode = 0;
            *state->cursorX += space;
            *state->encodedCharacterIndex = 0;
            *state->duplicateSpace = 0;
            *state->resetFlag = 0;
            return;
        }
        if (character == '#') {
            drawCharacter = *state->hashMode == 1 ?
                TextNextCharacter(state->encodedText00e34338,
                    state->encodedCharacterIndex) : (uint8_t)' ';
        }
        if (drawCharacter == '_') drawCharacter = ' ';
        if (drawCharacter > 31) {
            const uint8_t glyph = (uint8_t)(drawCharacter - 32);
            advance = space;
            if (nativeGlyphMap[(uint32_t)glyph + 32u] != 0) {
                if (!*state->outline && *state->verticalShadow) {
                    *state->color = 0;
                    (void)BitmapFontDrawGlyph(&drawFont, glyph,
                        x, y - 1, *state->color, state->currentGlyph);
                    *state->color = 0;
                    (void)BitmapFontDrawGlyph(&drawFont, glyph,
                        x, y + 1, *state->color, state->currentGlyph);
                } else if (!*state->outline && *state->diagonalShadow) {
                    *state->color = 0;
                    (void)BitmapFontDrawGlyph(&drawFont, glyph,
                        x + 1, y + 1, *state->color, state->currentGlyph);
                    *state->color = color;
                    advance = BitmapFontDrawGlyph(&drawFont,
                        glyph, x - 1, y, *state->color, state->currentGlyph) + spacing;
                    goto positioned;
                }
                *state->color = color;
                advance = BitmapFontDrawGlyph(&drawFont, glyph,
                    x, y, *state->color, state->currentGlyph) + spacing;
            }
positioned:
            if (*state->characterIndex ==
                    (uint32_t)state->cursorLimits[*state->cursorSlot] &&
                !*state->anchorCaptured) {
                *state->anchorX = *state->cursorX;
                *state->anchorY = *state->cursorY;
                *state->anchorCaptured = 1;
                *state->anchorAdvance = advance;
            }
            x += advance;
            *state->cursorX += advance;
        }
        if (*state->encodedCharacterIndex == 0) {
            ++text;
            character = *text;
        } else {
            character = TextNextCharacter(state->encodedText00e34338,
                state->encodedCharacterIndex);
        }
        ++*state->characterIndex;
        if (!*state->duplicateSpace && *state->previousSpace &&
            previous == character && (character == ' ' || character == '_')) {
            *state->cursorX -= advance;
            x -= advance;
        }
    }
}

/* Complete typed C translation of native 0x004CCBB0. Its inline catalog
   traversal is the already mapped 0x004CC110 selector. */
__declspec(noinline) void BitmapTextDrawSelectionNative(
    const BitmapFont *font, BitmapTextDrawState *state,
    TextSelection *selection, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t fontId, uint16_t color)
{
    TextSelect(selection, group, entry);
    BitmapTextDrawNative(font, state,
        (const uint8_t *)selection->current, x, y, fontId, color);
    *state->resetFlag = 0;
}

/* Complete typed C translation of native 0x004CCE00. The 256-byte scratch
   buffer and formatter are the same explicit storage/owner used by 0x004CC5C0. */
__declspec(noinline) void BitmapTextDrawNumberNative(
    const BitmapFont *font, BitmapTextDrawState *state,
    char scratchText[256], int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t fontId,
    uint16_t color)
{
    int32_t index = 0;
    (void)StatusLogIntegerToText(scratchText, value, 1, 0);

    char current = scratchText[0];
    if (prefix != 0) {
        scratchText[0] = prefix;
        current = prefix;
    }
    while (current != 0) {
        current = scratchText[index + 1];
        ++index;
    }
    current = *suffix;
    while (current != 0) {
        scratchText[index] = current;
        ++index;
        ++suffix;
        current = *suffix;
    }
    scratchText[index] = 0;
    BitmapTextDrawNative(font, state,
        (const uint8_t *)scratchText, x, y, fontId, color);
    *state->resetFlag = 0;
}

/* Complete native004CCCB0. NEG of INT_MIN and coordinate arithmetic wrap32. */
__declspec(noinline) void BitmapTextDrawYearNative(const BitmapFont *font,
    BitmapTextDrawState *state, TextSelection *selection,
    char scratchText[256], int32_t mode, int32_t year,
    int32_t x, int32_t y, int32_t fontId, uint16_t color)
{
    *state->cursorX = 0;
    if (year < 0) {
        BitmapTextDrawNumberNative(font,state,scratchText,
            (int32_t)(0u-(uint32_t)year),' '," ",x,y,fontId,color);
        if (mode == 1) *state->cursorX=(int32_t)((uint32_t)*state->cursorX-8u);
        else if (mode == 2) *state->cursorX=(int32_t)((uint32_t)*state->cursorX-11u);
        BitmapTextDrawSelectionNative(font,state,selection,20,0,
            (int32_t)((uint32_t)*state->cursorX+(uint32_t)x),y,fontId,color);
    } else {
        BitmapTextDrawSelectionNative(font,state,selection,20,1,
            x,y,fontId,color);
        BitmapTextDrawNumberNative(font,state,scratchText,year,' '," ",
            (int32_t)((uint32_t)*state->cursorX+(uint32_t)x),y,fontId,color);
    }
}

/* Complete native004CCE90, reusing the existing native formatter algorithm. */
__declspec(noinline) void BitmapTextDrawNumberCenteredNative(
    const BitmapTextCenteredNativeContext *context,
    char scratchText[256], int32_t value, char prefix, const char *suffix,
    int32_t x, int32_t y, int32_t width, int32_t fontId, uint16_t color)
{
    int32_t index = 0;
    (void)StatusLogIntegerToText(scratchText, value, 1, 0);

    char current = scratchText[0];
    if (prefix != 0) {
        scratchText[0] = prefix;
        current = prefix;
    }
    while (current != 0) {
        current = scratchText[index + 1];
        ++index;
    }
    current = *suffix;
    while (current != 0) {
        scratchText[index] = current;
        ++index;
        ++suffix;
        current = *suffix;
    }
    scratchText[index] = 0;
    BitmapTextDrawCenteredNative(context,
        (const uint8_t *)scratchText,x,y,width,fontId,color);
    *context->drawState->resetFlag=0;
}

void BitmapTextDrawAt(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, uint16_t color)
{
    for (uint32_t i = 0; i < 10000 && text[i] != 0; ++i) {
        uint8_t c = text[i];
        /* Startup labels use native hash mode zero, where # and _ are spaces. */
        if (c == '#' || c == '_') c = ' ';
        if (c < 32) continue;
        const uint8_t glyph = nativeGlyphMap[c];
        if (glyph == 0) { x += font->drawSpace; continue; }
        uint32_t unusedCurrentGlyph;
        uint32_t *const currentGlyph = font->currentGlyph != NULL ?
            font->currentGlyph : &unusedCurrentGlyph;
        const int32_t width = BitmapFontDrawGlyph(font,
            (uint8_t)(c - 32), x, y, color, currentGlyph);
        x += width + font->drawGap;
    }
}

void BitmapTextDrawCentered(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width, uint16_t color)
{
    const int32_t measured = BitmapTextWidth(font, text);
    if (width > measured) x += (width - measured) / 2;
    BitmapTextDrawAt(font, text, x, y, color);
}

__declspec(noinline) void BitmapTextDrawCenteredNative(
    const BitmapTextCenteredNativeContext *context,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color)
{
    int32_t offset = (width - BitmapTextWidthNative(
        context->font, text, context->glyphMap,
        context->drawState->currentGlyph)) / 2;
    if (offset < 0) offset = 0;
    *context->centerOffset00e20770 = offset;
    BitmapTextDrawNative(context->font, context->drawState,
        text, x + offset, y, fontId, color);
}

__declspec(noinline) void BitmapTextDrawCatalogCenteredNative(
    const BitmapTextCatalogCenteredNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color)
{
    TextSelect(context->selection, group, entry);
    *context->currentText00e20768 = context->selection->current;
    BitmapTextDrawCenteredNative(context->drawing,
        (const uint8_t *)*context->currentText00e20768, x, y, width,
        fontId, color);
    *context->resetFlag00d3b504 = 0;
}

__declspec(noinline) void BitmapTextDrawCatalogWrappedNative(
    const BitmapTextCatalogWrappedNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color)
{
    TextSelect(context->selection, group, entry);
    *context->currentText00e20768 = context->selection->current;
    BitmapTextDrawWrappedNative(context->drawing,
        (const uint8_t *)*context->currentText00e20768,
        x, y, width, fontId, color);
}

__declspec(noinline) int32_t BitmapWrappedWordWidthNative(RichTextState *metrics,
    const uint8_t *text, uint32_t fontId)
{
    int32_t width = 0;
    int32_t hasGlyph = 0;
    metrics->consumedBytes = 0;
    for (int32_t count = 0; count < 1999; ++count) {
        const uint8_t character = *text++;
        if (character == 0) return width;
        if (character == ' ') {
            if (hasGlyph) return width;
            width += 4;
        } else if (character == '$') {
            if (hasGlyph) return width;
        } else if (character > 31) {
            width += RichTextCharacterWidth(metrics,
                character, fontId);
            hasGlyph = 1;
        }
        ++metrics->consumedBytes;
    }
    return width;
}

/* Native D3B5C0 is shared by the rich-text measuring record and bitmap
 * drawing. Bridge only this scalar around the real whole word scanner. */
static int32_t WrappedWordWidthBoundNative(
    const BitmapWrappedNativeContext *c,const uint8_t *text,
    int32_t fontId)
{
    uint32_t *const glyph=c->font->currentGlyph!=NULL?
        c->font->currentGlyph:c->drawState->currentGlyph;
    if(glyph!=NULL)c->wordMetrics->currentGlyph=*glyph;
    const int32_t width=BitmapWrappedWordWidthNative(
        c->wordMetrics,text,(uint32_t)fontId);
    if(glyph!=NULL)*glyph=c->wordMetrics->currentGlyph;
    return width;
}

__declspec(noinline) void BitmapTextDrawWrappedNative(
    const BitmapWrappedNativeContext *context, const uint8_t *text,
    int32_t x, int32_t y, int32_t width, int32_t fontId, uint16_t color)
{
    BitmapTextDrawState *const state = context->drawState;
    int32_t hasMore = 1;
    for (int32_t line = 1; line < 100; ++line) {
        int32_t lineWidth = 0;
        int32_t lineBytes = 0;
        memset(context->lineBuffer00e3439c, 0, 200);
        if (hasMore) {
            for (;;) {
                if (lineWidth >= width) break;
                lineWidth += WrappedWordWidthBoundNative(context,text,fontId);
                if (lineWidth >= width) {
                    if (lineWidth == 0) hasMore = 0;
                    break;
                }
                for (int32_t byte = context->wordMetrics->consumedBytes;
                        byte > 0; --byte) {
                    context->lineBuffer00e3439c[lineBytes++] = *text++;
                }
                if (*text == 0) {
                    hasMore = 0;
                    break;
                }
            }
        }
        *state->hashMode = 1;
        *state->cursorX = 0;
        *state->duplicateSpace = 1;
        BitmapTextDrawNative(context->font, state,
            context->lineBuffer00e3439c, x, y, fontId, color);
        /* E20778 is the same live cursor in both normalized APIs. */
        context->wordMetrics->currentLineWidth=*state->cursorX;
        uint32_t *const glyph=context->font->currentGlyph!=NULL?
            context->font->currentGlyph:state->currentGlyph;
        if(glyph!=NULL)context->wordMetrics->currentGlyph=*glyph;
        if (*context->maximumWidth00e2076c < *state->cursorX) {
            *context->maximumWidth00e2076c = *state->cursorX;
        }
        y += 5 + *state->baseline;
        *state->cursorY += 5 + *state->baseline;
        if (!hasMore) return;
    }
}

int32_t BitmapWrappedWordWidth(const BitmapFont *font,
    const uint8_t *text, int32_t *byteCount)
{
    int32_t width = 0;
    int32_t count = 0;
    int32_t hasGlyph = 0;

    while (count < 1999) {
        const uint8_t c = text[count];
        if (c == 0) break;
        if (c == ' ') {
            if (hasGlyph != 0) break;
            width += 4;
        } else if (c != '$' && c >= 32) {
            const uint8_t glyph = nativeGlyphMap[c];
            if (glyph != 0) {
                const uint32_t image = font->firstImage + glyph - 1u;
                if (image < font->imageCount) {
                    width += font->images[image].width + 1;
                }
            }
            hasGlyph = 1;
        }
        ++count;
    }
    *byteCount = count;
    return width;
}

void BitmapTextDrawWrapped(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    uint16_t color)
{
    const uint8_t *cursor = text;
    int32_t hasMore = 1;

    for (int32_t lineIndex = 0; lineIndex < 100; ++lineIndex) {
        uint8_t line[200] = { 0 };
        int32_t lineBytes = 0;
        int32_t lineWidth = 0;

        if (hasMore != 0) {
            do {
                int32_t wordBytes;
                int32_t wordWidth;
                if (lineWidth >= width) break;
                wordWidth = BitmapWrappedWordWidth(font,
                    cursor, &wordBytes);
                lineWidth += wordWidth;
                if (lineWidth >= width) break;
                if (wordBytes > 0) {
                    int32_t copyBytes = wordBytes;
                    if (copyBytes > (int32_t)sizeof(line) - 1 - lineBytes) {
                        copyBytes = (int32_t)sizeof(line) - 1 - lineBytes;
                    }
                    memcpy(line + lineBytes, cursor, (size_t)copyBytes);
                    lineBytes += copyBytes;
                    cursor += wordBytes;
                }
                if (*cursor == 0) {
                    hasMore = 0;
                    break;
                }
            } while (lineWidth != 0);
        }
        BitmapTextDrawAt(font, line, x, y, color);
        y += font->baseline + 5;
        if (hasMore == 0) return;
    }
}
