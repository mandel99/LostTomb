#pragma once

#include "assets/SpriteLibraries.h"

#include <stdint.h>

enum { RichTextLinkLimit = 50 };

typedef struct RichTextLink {
    int32_t left;
    int32_t right;
    int32_t top;
    int32_t bottom;
    int32_t id;
} RichTextLink;

typedef struct RichTextOperations {
    void *userData;
    void (*drawSprite)(void *userData, uint32_t image, int32_t x,
        int32_t y); /* 0x0053E590 */
    void (*drawGlyph)(void *userData, uint32_t image, int32_t x,
        int32_t y, uint16_t color); /* 0x0053E590 */
} RichTextOperations;

typedef struct RichTextState {
    const SpriteImageRecordContext *images; /* 0x010D69F8 */
    uint32_t imageCount;              /* 0x0126517C */
    uint32_t normalFont;              /* 0x00D3B168 */
    uint32_t linkFont;                /* 0x00D3B164 */
    uint32_t largeFont;               /* 0x00F56F84 */
    uint32_t inlineImageFirst;       /* 0x00F55C04 */
    int32_t textWidthBlocks;         /* 0x00D3B14C */
    int32_t scrollPosition;           /* 0x00D3B130 */
    int32_t viewportLines;            /* 0x00D3B13C */
    int32_t lineCount;                /* 0x00D3B138 */
    int32_t consumedBytes;            /* 0x00E20760 */
    int32_t currentLineWidth;        /* 0x00E20778 */
    int32_t maximumLineWidth;        /* 0x00E2076C */
    int32_t currentYAdvance;         /* 0x00E20774 */
    uint16_t color;                    /* 0x00D3B51C */
    int32_t colorVariant;             /* 0x00E92DFC */
    RichTextLink links[RichTextLinkLimit]; /* 0x00D3A6F8 */
    int32_t linkCount;                /* 0x00D3A6F0, the next record */
    int32_t totalLinkCount;          /* 0x00D3A6EC, capped at 50 */
    uint32_t currentGlyph;            /* 0x00D3B5C0, live across sprite calls */
    uint32_t drawMode;                /* 0x00E20780 */
    uint8_t drawActive;               /* 0x00E20799 */
    /* The live bytes after the eight DWORD powers 0x005E05AC (shared with
       fileReadPart.mediaPrefixedPath). */
    const uint8_t *decimalTail;       /* 0x005E05AC */
    uint8_t lineBuffer[200]; /* standalone normalized owner */
    uint8_t *borrowedLineBuffer;     /* 0x00E3439C when host-bound */
} RichTextState;

typedef struct RichTextScrollbarState {
    int32_t mouseX;
    int32_t mouseY;
    uint8_t mouseLeftDown;
    int32_t panelX;
    int32_t panelY;
    int32_t panelWidthBlocks;
    int32_t panelHeightBlocks;
    int32_t scrollMaximum;
    int32_t scrollPosition;
    int32_t dragPosition;
    uint8_t dragging;
    uint8_t redrawRequested;
} RichTextScrollbarState;

/* Complete typed translations of native 0x004CC070, 0x004C8040,
   0x004C7FD0, 0x004CC020, 0x004C8480, 0x004C8680, 0x004C8590 and
   0x004C8070. */
/* Exact native004CC070: tail is the live byte storage immediately after the
 * eight DWORD powers (native005E05AC, shared media-prefixed filename).
 * Callers must provide enough readable tail bytes for the digit count. */
int32_t ParseDecimalWithTail(const uint8_t *text,const uint8_t *tail);
/* Convenience for at most eight digits, excluding an optional leading minus. */
int32_t ParseDecimal(const uint8_t *text);
void RichTextResetLinks(RichTextState *state);
void RichTextAddLink(RichTextState *state, int32_t id,
    int32_t left, int32_t right, int32_t y);
int32_t RichTextCharacterWidth(RichTextState *state,
    uint8_t character, uint32_t font);
/* Draw callbacks are required when calculate is zero. The callback shares
 * currentGlyph, color and metric fields with its renderer; they stay live.
 * Native numeric link markers require their following delimiter/text. */
int32_t RichTextDrawGlyph(RichTextState *state,
    const RichTextOperations *operations,uint32_t font,uint8_t glyph,
    int32_t x,int32_t y,int32_t calculate,int32_t flags);
void RichTextDrawLine(RichTextState *state,
    const RichTextOperations *operations,const uint8_t *text,
    int32_t x,int32_t y,int32_t calculate,int32_t flags);
int32_t RichTextWordWidth(RichTextState *state,
    const uint8_t *text);
void RichTextDraw(RichTextState *state,
    const RichTextOperations *operations, const uint8_t *text,
    int32_t x, int32_t y, int32_t width, int32_t calculate,
    int32_t flags);

/* Complete typed translation of native 0x004C7DB0. */
int32_t RichTextHandleScrollbar(
    RichTextScrollbarState *scrollbar,
    RichTextState *richText);
