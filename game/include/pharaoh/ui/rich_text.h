#ifndef PHARAOH_UI_RICH_TEXT_H
#define PHARAOH_UI_RICH_TEXT_H

#include "pharaoh/assets/sprite_libraries.h"

#include <stdint.h>

enum { PHARAOH_RICH_TEXT_LINK_LIMIT = 50 };

typedef struct PharaohRichTextLink {
    int32_t left;
    int32_t right;
    int32_t top;
    int32_t bottom;
    int32_t id;
} PharaohRichTextLink;

typedef struct PharaohRichTextOperations {
    void *user_data;
    void (*draw_sprite)(void *user_data, uint32_t image, int32_t x,
        int32_t y); /* 0x0053E590 */
    void (*draw_glyph)(void *user_data, uint32_t image, int32_t x,
        int32_t y, uint16_t color); /* 0x0053E590 */
} PharaohRichTextOperations;

typedef struct PharaohRichTextState {
    const PharaohSpriteImageRecord *images; /* 0x010D69F8 */
    uint32_t image_count;              /* 0x0126517C */
    uint32_t normal_font;              /* 0x00D3B168 */
    uint32_t link_font;                /* 0x00D3B164 */
    uint32_t large_font;               /* 0x00F56F84 */
    uint32_t inline_image_first;       /* 0x00F55C04 */
    int32_t text_width_blocks;         /* 0x00D3B14C */
    int32_t scroll_position;           /* 0x00D3B130 */
    int32_t viewport_lines;            /* 0x00D3B13C */
    int32_t line_count;                /* 0x00D3B138 */
    int32_t consumed_bytes;            /* 0x00E20760 */
    int32_t current_line_width;        /* 0x00E20778 */
    int32_t maximum_line_width;        /* 0x00E2076C */
    int32_t current_y_advance;         /* 0x00E20774 */
    uint16_t color;                    /* 0x00D3B51C */
    int32_t color_variant;             /* 0x00E92DFC */
    PharaohRichTextLink links[PHARAOH_RICH_TEXT_LINK_LIMIT]; /* 0x00D3A6F8 */
    int32_t link_count;                /* 0x00D3A6F0, the next record */
    int32_t total_link_count;          /* 0x00D3A6EC, capped at 50 */
    uint32_t current_glyph;            /* 0x00D3B5C0, live across sprite calls */
    uint32_t draw_mode;                /* 0x00E20780 */
    uint8_t draw_active;               /* 0x00E20799 */
    /* The live bytes after the eight DWORD powers 0x005E05AC (shared with
       file_read_part.media_prefixed_path). */
    const uint8_t *decimal_tail;       /* 0x005E05AC */
    uint8_t line_buffer[200]; /* standalone normalized owner */
    uint8_t *borrowed_line_buffer;     /* 0x00E3439C when host-bound */
} PharaohRichTextState;

typedef struct PharaohRichTextScrollbarState {
    int32_t mouse_x;
    int32_t mouse_y;
    uint8_t mouse_left_down;
    int32_t panel_x;
    int32_t panel_y;
    int32_t panel_width_blocks;
    int32_t panel_height_blocks;
    int32_t scroll_maximum;
    int32_t scroll_position;
    int32_t drag_position;
    uint8_t dragging;
    uint8_t redraw_requested;
} PharaohRichTextScrollbarState;

/* Complete typed translations of native 0x004CC070, 0x004C8040,
   0x004C7FD0, 0x004CC020, 0x004C8480, 0x004C8680, 0x004C8590 and
   0x004C8070. */
/* Exact native004CC070: tail is the live byte storage immediately after the
 * eight DWORD powers (native005E05AC, shared media-prefixed filename).
 * Callers must provide enough readable tail bytes for the digit count. */
int32_t pharaoh_parse_decimal_with_tail(const uint8_t *text,const uint8_t *tail);
/* Convenience for at most eight digits, excluding an optional leading minus. */
int32_t pharaoh_parse_decimal(const uint8_t *text);
void pharaoh_rich_text_reset_links(PharaohRichTextState *state);
void pharaoh_rich_text_add_link(PharaohRichTextState *state, int32_t id,
    int32_t left, int32_t right, int32_t y);
int32_t pharaoh_rich_text_character_width(PharaohRichTextState *state,
    uint8_t character, uint32_t font);
/* Draw callbacks are required when calculate is zero. The callback shares
 * current_glyph, color and metric fields with its renderer; they stay live.
 * Native numeric link markers require their following delimiter/text. */
int32_t pharaoh_rich_text_draw_glyph(PharaohRichTextState *state,
    const PharaohRichTextOperations *operations,uint32_t font,uint8_t glyph,
    int32_t x,int32_t y,int32_t calculate,int32_t flags);
void pharaoh_rich_text_draw_line(PharaohRichTextState *state,
    const PharaohRichTextOperations *operations,const uint8_t *text,
    int32_t x,int32_t y,int32_t calculate,int32_t flags);
int32_t pharaoh_rich_text_word_width(PharaohRichTextState *state,
    const uint8_t *text);
void pharaoh_rich_text_draw(PharaohRichTextState *state,
    const PharaohRichTextOperations *operations, const uint8_t *text,
    int32_t x, int32_t y, int32_t width, int32_t calculate,
    int32_t flags);

/* Complete typed translation of native 0x004C7DB0. */
int32_t pharaoh_rich_text_handle_scrollbar(
    PharaohRichTextScrollbarState *scrollbar,
    PharaohRichTextState *rich_text);

#endif
