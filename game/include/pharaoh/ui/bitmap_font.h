#ifndef PHARAOH_UI_BITMAP_FONT_H
#define PHARAOH_UI_BITMAP_FONT_H
#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/ui/rich_text.h"

typedef struct PharaohTextSelection PharaohTextSelection;

typedef struct PharaohBitmapFont {
    const PharaohSpriteImageRecord *images;
    uint32_t first_image, image_count;
    int32_t measure_space, draw_space, measure_gap, draw_gap, baseline;
    void *user_data;
    uint32_t *current_glyph;
    void (*draw_glyph)(void *, uint32_t image, int32_t x, int32_t y, uint16_t color);
} PharaohBitmapFont;

/* The shared native text drawing globals. Each member points at the actual
   global; the host binds them to PharaohBitmapTextDrawGlobals storage. */
typedef struct PharaohBitmapTextDrawState {
    int32_t *cursor_x;                 /* 0x00E20778 */
    int32_t *cursor_y;                 /* 0x00E20774 */
    int32_t *encoded_character_index;  /* 0x00E2077C */
    const char *encoded_text_00e34338; /* 0x00E34338 */
    uint32_t *hash_mode;               /* 0x00E20780 */
    uint32_t *character_index;         /* 0x00E20784 */
    uint32_t *anchor_captured;         /* 0x00E20788 */
    int32_t *anchor_advance;           /* 0x00E2078C */
    int32_t *anchor_x;                 /* 0x00E20790 */
    int32_t *anchor_y;                 /* 0x00E20794 */
    uint8_t *previous_space;           /* 0x00E20798 */
    uint8_t *duplicate_space;          /* 0x00E20799 */
    const int32_t *cursor_slot; /* 0x00E20990; text-input active field */
    const int32_t *cursor_limits;      /* 0x00E207EC; cursor positions */
    uint32_t *outline;                 /* 0x00D3B510 */
    uint32_t *vertical_shadow;         /* 0x00D3B518 */
    uint32_t *diagonal_shadow;         /* 0x00D3B514 */
    uint32_t *current_glyph;           /* 0x00D3B5C0 */
    uint16_t *color;                   /* 0x00D3B51C */
    uint32_t *reset_flag;              /* 0x00D3B504 */
    const uint32_t *font_id_large_a;   /* 0x00F56FB4 */
    const uint32_t *font_id_large_b;   /* 0x00F56FBC */
    const uint32_t *font_id_small;     /* 0x00F56F84 */
    int32_t *baseline;                 /* 0x00D3B500 */
} PharaohBitmapTextDrawState;

/* C storage of the globals above, for hosts without the native image. */
typedef struct PharaohBitmapTextDrawGlobals {
    int32_t cursor_x, cursor_y, encoded_character_index;
    uint32_t hash_mode, character_index, anchor_captured;
    int32_t anchor_advance, anchor_x, anchor_y;
    uint8_t previous_space, duplicate_space;
    uint32_t outline, vertical_shadow, diagonal_shadow, current_glyph;
    uint16_t color;
    uint32_t reset_flag;
    uint32_t font_id_large_a, font_id_large_b, font_id_small;
    int32_t baseline;
} PharaohBitmapTextDrawGlobals;

/* Point every scalar member of state at globals; the cursor slot/limits and
   the encoded text buffer stay with their owners. */
void pharaoh_bitmap_text_draw_state_bind(PharaohBitmapTextDrawState *state,
    PharaohBitmapTextDrawGlobals *globals);

typedef struct PharaohBitmapTextCenteredNativeContext {
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *draw_state;
    const uint8_t *glyph_map;          /* 0x005E047C */
    int32_t *center_offset_00e20770;   /* 0x00E20770 */
} PharaohBitmapTextCenteredNativeContext;

typedef struct PharaohBitmapTextCatalogCenteredNativeContext {
    PharaohTextSelection *selection;
    const PharaohBitmapTextCenteredNativeContext *drawing;
    const char **current_text_00e20768; /* 0x00E20768 */
    uint32_t *reset_flag_00d3b504;      /* 0x00D3B504 */
} PharaohBitmapTextCatalogCenteredNativeContext;

typedef struct PharaohBitmapWrappedNativeContext {
    const PharaohBitmapFont *font;
    PharaohBitmapTextDrawState *draw_state;
    PharaohRichTextState *word_metrics;
    uint8_t *line_buffer_00e3439c; /* 0x00E3439C, 200 bytes; valid lines fit */
    int32_t *maximum_width_00e2076c;   /* 0x00E2076C */
} PharaohBitmapWrappedNativeContext;

typedef struct PharaohBitmapTextCatalogWrappedNativeContext {
    PharaohTextSelection *selection;
    const PharaohBitmapWrappedNativeContext *drawing;
    const char **current_text_00e20768; /* 0x00E20768 */
} PharaohBitmapTextCatalogWrappedNativeContext;

/* Native raw-byte map, including the 32 bytes preceding printable glyphs. */
const uint8_t *pharaoh_bitmap_native_glyph_map(void);

/* Complete width owner 0x004CBF30 and glyph renderer 0x004CCA60. */
int32_t pharaoh_bitmap_text_width(const PharaohBitmapFont *font, const uint8_t *text);
int32_t pharaoh_bitmap_text_width_native(const PharaohBitmapFont *font,
    const uint8_t *text,const uint8_t glyph_map[256],uint32_t *current_glyph);
int32_t pharaoh_bitmap_text_entry_width(const PharaohBitmapFont *font,
    PharaohTextSelection *selection, int32_t group, int32_t entry);
int32_t pharaoh_bitmap_text_entry_width_native(const PharaohBitmapFont *font,
    PharaohTextSelection *selection,int32_t group,int32_t entry,
    const uint8_t glyph_map[256],uint32_t *current_glyph);
int32_t pharaoh_bitmap_text_draw_advance(const PharaohBitmapFont *font,
    const uint8_t *text);
/* Complete typed C translation of native glyph renderer 0x004CCA60.
   `character_index` is the source byte minus 32 (0..223); `current_glyph`
   receives the native shared glyph value, including zero for a missing glyph. */
int32_t pharaoh_bitmap_font_draw_glyph(const PharaohBitmapFont *font,
    uint8_t character_index, int32_t x, int32_t y, uint16_t color,
    uint32_t *current_glyph);
/* Full native text state machine at 0x004CC770. Cursor limits are required
   caller-owned native state, not synthesized defaults. */
void pharaoh_bitmap_text_draw_native(const PharaohBitmapFont *font,
    PharaohBitmapTextDrawState *state, const uint8_t *text,
    int32_t x, int32_t y, int32_t font_id, uint16_t color);
/* Native wrappers 0x004CCBB0 and 0x004CCE00 around the shared renderer. */
void pharaoh_bitmap_text_draw_selection_native(
    const PharaohBitmapFont *font, PharaohBitmapTextDrawState *state,
    PharaohTextSelection *selection, int32_t group, int32_t entry,
    int32_t x, int32_t y, int32_t font_id, uint16_t color);
void pharaoh_bitmap_text_draw_number_native(
    const PharaohBitmapFont *font, PharaohBitmapTextDrawState *state,
    char scratch_text[256], int32_t value, char prefix,
    const char *suffix, int32_t x, int32_t y, int32_t font_id,
    uint16_t color);
/* Complete native004CCCB0/004CCE90; all text/scratch/glyph state is shared. */
void pharaoh_bitmap_text_draw_year_native(const PharaohBitmapFont *font,
    PharaohBitmapTextDrawState *state, PharaohTextSelection *selection,
    char scratch_text[256], int32_t mode, int32_t year,
    int32_t x, int32_t y, int32_t font_id, uint16_t color);
void pharaoh_bitmap_text_draw_number_centered_native(
    const PharaohBitmapTextCenteredNativeContext *context,
    char scratch_text[256], int32_t value, char prefix, const char *suffix,
    int32_t x, int32_t y, int32_t width, int32_t font_id, uint16_t color);
void pharaoh_bitmap_text_draw_at(const PharaohBitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, uint16_t color);
void pharaoh_bitmap_text_draw_centered(const PharaohBitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CC720. The original font
   table, glyph map and offset global are explicit context inputs. */
void pharaoh_bitmap_text_draw_centered_native(
    const PharaohBitmapTextCenteredNativeContext *context,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    int32_t font_id, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CCB30. */
void pharaoh_bitmap_text_draw_catalog_centered_native(
    const PharaohBitmapTextCatalogCenteredNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t font_id, uint16_t color);
/* Complete typed translation of Pharaoh.exe 0x004CCFD0. */
void pharaoh_bitmap_text_draw_catalog_wrapped_native(
    const PharaohBitmapTextCatalogWrappedNativeContext *context,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width,
    int32_t font_id, uint16_t color);
/* Complete native 0x004CD120 and 0x004CD010. The wrapper bridges the actual
   shared glyph around measuring/drawing; E20778 is published to word metrics. */
int32_t pharaoh_bitmap_wrapped_word_width_native(PharaohRichTextState *metrics,
    const uint8_t *text, uint32_t font_id);
void pharaoh_bitmap_text_draw_wrapped_native(
    const PharaohBitmapWrappedNativeContext *context, const uint8_t *text,
    int32_t x, int32_t y, int32_t width, int32_t font_id, uint16_t color);
/* Startup convenience routines; these are not full native entrypoints. */
int32_t pharaoh_bitmap_wrapped_word_width(const PharaohBitmapFont *font,
    const uint8_t *text, int32_t *byte_count);
void pharaoh_bitmap_text_draw_wrapped(const PharaohBitmapFont *font,
    const uint8_t *text, int32_t x, int32_t y, int32_t width,
    uint16_t color);
#endif
