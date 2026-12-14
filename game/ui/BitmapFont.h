#pragma once
#include "assets/SpriteLibraries.h"
#include "ui/RichText.h"

typedef struct TextSelection TextSelection;

typedef struct BitmapFont {
    const SpriteImageRecordContext *images;
    uint32_t firstImage, imageCount;
    int32_t measureSpace, drawSpace, measureGap, drawGap, baseline;
    void *userData;
    uint32_t *currentGlyph;
    void (*drawGlyph)(void *, uint32_t image, int32_t x, int32_t y, uint16_t color);
} BitmapFont;

/* The shared native text drawing globals. Each member points at the actual
   global; the host binds them to BitmapTextDrawGlobals storage. */
typedef struct BitmapTextDrawState {
    int32_t *cursorX;                 /* 0x00E20778 */
    int32_t *cursorY;                 /* 0x00E20774 */
    int32_t *encodedCharacterIndex;  /* 0x00E2077C */
    const char *encodedText00e34338; /* 0x00E34338 */
    uint32_t *hashMode;               /* 0x00E20780 */
    uint32_t *characterIndex;         /* 0x00E20784 */
    uint32_t *anchorCaptured;         /* 0x00E20788 */
    int32_t *anchorAdvance;           /* 0x00E2078C */
    int32_t *anchorX;                 /* 0x00E20790 */
    int32_t *anchorY;                 /* 0x00E20794 */
    uint8_t *previousSpace;           /* 0x00E20798 */
    uint8_t *duplicateSpace;          /* 0x00E20799 */
    const int32_t *cursorSlot; /* 0x00E20990; text-input active field */
    const int32_t *cursorLimits;      /* 0x00E207EC; cursor positions */
    uint32_t *outline;                 /* 0x00D3B510 */
    uint32_t *verticalShadow;         /* 0x00D3B518 */
    uint32_t *diagonalShadow;         /* 0x00D3B514 */
    uint32_t *currentGlyph;           /* 0x00D3B5C0 */
    uint16_t *color;                   /* 0x00D3B51C */
    uint32_t *resetFlag;              /* 0x00D3B504 */
    const uint32_t *fontIdLargeA;   /* 0x00F56FB4 */
    const uint32_t *fontIdLargeB;   /* 0x00F56FBC */
    const uint32_t *fontIdSmall;     /* 0x00F56F84 */
    int32_t *baseline;                 /* 0x00D3B500 */
} BitmapTextDrawState;

/* C storage of the globals above, for hosts without the native image. */
typedef struct BitmapTextDrawGlobals {
    int32_t cursorX, cursorY, encodedCharacterIndex;
    uint32_t hashMode, characterIndex, anchorCaptured;
    int32_t anchorAdvance, anchorX, anchorY;
    uint8_t previousSpace, duplicateSpace;
    uint32_t outline, verticalShadow, diagonalShadow, currentGlyph;
    uint16_t color;
    uint32_t resetFlag;
    uint32_t fontIdLargeA, fontIdLargeB, fontIdSmall;
    int32_t baseline;
} BitmapTextDrawGlobals;

/* Point every scalar member of state at globals; the cursor slot/limits and
   the encoded text buffer stay with their owners. */
void BitmapTextDrawStateBind(BitmapTextDrawState *state,
    BitmapTextDrawGlobals *globals);

typedef struct BitmapTextCenteredNativeContext {
    const BitmapFont *font;
    BitmapTextDrawState *drawState;
    const uint8_t *glyphMap;          /* 0x005E047C */
    int32_t *centerOffset00e20770;   /* 0x00E20770 */
} BitmapTextCenteredNativeContext;

typedef struct BitmapTextCatalogCenteredNativeContext {
    TextSelection *selection;
    const BitmapTextCenteredNativeContext *drawing;
    const char **currentText00e20768; /* 0x00E20768 */
    uint32_t *resetFlag00d3b504;      /* 0x00D3B504 */
} BitmapTextCatalogCenteredNativeContext;

typedef struct BitmapWrappedNativeContext {
    const BitmapFont *font;
    BitmapTextDrawState *drawState;
    RichTextState *wordMetrics;
    uint8_t *lineBuffer00e3439c; /* 0x00E3439C, 200 bytes; valid lines fit */
    int32_t *maximumWidth00e2076c;   /* 0x00E2076C */
} BitmapWrappedNativeContext;

typedef struct BitmapTextCatalogWrappedNativeContext {
    TextSelection *selection;
    const BitmapWrappedNativeContext *drawing;
    const char **currentText00e20768; /* 0x00E20768 */
} BitmapTextCatalogWrappedNativeContext;

/* Native raw-byte map, including the 32 bytes preceding printable glyphs. */
const uint8_t *BitmapNativeGlyphMap(void);

/* Complete width owner 0x004CBF30 and glyph renderer 0x004CCA60. */
int32_t BitmapTextWidth(const BitmapFont *font, const uint8_t *text);
int32_t BitmapTextWidthNative(const BitmapFont *font,
    const uint8_t *text,const uint8_t glyphMap[256],uint32_t *currentGlyph);
int32_t BitmapTextEntryWidth(const BitmapFont *font,
    TextSelection *selection, int32_t group, int32_t entry);
int32_t BitmapTextEntryWidthNative(const BitmapFont *font,
    TextSelection *selection,int32_t group,int32_t entry,
    const uint8_t glyphMap[256],uint32_t *currentGlyph);
int32_t BitmapTextDrawAdvance(const BitmapFont *font,
    const uint8_t *text);
/* Complete typed C translation of native glyph renderer 0x004CCA60.
   `characterIndex` is the source byte minus 32 (0..223); `currentGlyph`
   receives the native shared glyph value, including zero for a missing glyph. */
int32_t BitmapFontDrawGlyph(const BitmapFont *font,
    uint8_t characterIndex, int32_t x, int32_t y, uint16_t color,
    uint32_t *currentGlyph);
/* Full native text state machine at 0x004CC770. Cursor limits are required
   caller-owned native state, not synthesized defaults. */
void BitmapTextDrawNative(const BitmapFont *font,
    BitmapTextDrawState *state, const uint8_t *text,
    int32_t x, int32_t y, int32_t fontId, uint16_t color);
/* Native wrappers 0x004CCBB0 and 0x004CCE00 around the shared renderer. */
void BitmapTextDrawSelectionNative(
    const BitmapFont *font, BitmapTextDrawState *state,
    TextSelection *selection, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t fontId, uint16_t color);
void BitmapTextDrawNumberNative(
    const BitmapFont *font, BitmapTextDrawState *state,
    char scratchText[256], int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t fontId,
    uint16_t color);
/* Complete native004CCCB0/004CCE90; all text/scratch/glyph state is shared. */
void BitmapTextDrawYearNative(const BitmapFont *font,
    BitmapTextDrawState *state, TextSelection *selection,
    char scratchText[256], int32_t mode, int32_t year,
    int32_t x, int32_t y, int32_t fontId, uint16_t color);
void BitmapTextDrawNumberCenteredNative(
    const BitmapTextCenteredNativeContext *context,
    char scratchText[256], int32_t value, char prefix, const char *suffix,
    int32_t x, int32_t y, int32_t width, int32_t fontId, uint16_t color);
void BitmapTextDrawAt(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, uint16_t color);
void BitmapTextDrawCentered(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CC720. The original font
   table, glyph map and offset global are explicit context inputs. */
void BitmapTextDrawCenteredNative(
    const BitmapTextCenteredNativeContext *context,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CCB30. */
void BitmapTextDrawCatalogCenteredNative(
    const BitmapTextCatalogCenteredNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CCFD0. */
void BitmapTextDrawCatalogWrappedNative(
    const BitmapTextCatalogWrappedNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t fontId, uint16_t color);
/* Complete native 0x004CD120 and 0x004CD010. The wrapper bridges the actual
   shared glyph around measuring/drawing; E20778 is published to word metrics. */
int32_t BitmapWrappedWordWidthNative(RichTextState *metrics,
    const uint8_t *text, uint32_t fontId);
void BitmapTextDrawWrappedNative(
    const BitmapWrappedNativeContext *context, const uint8_t *text,
    int32_t x, int32_t y, int32_t width, int32_t fontId, uint16_t color);
/* Startup convenience routines; these are not full native entrypoints. */
int32_t BitmapWrappedWordWidth(const BitmapFont *font,
    const uint8_t *text, int32_t *byteCount);
void BitmapTextDrawWrapped(const BitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    uint16_t color);
