#ifndef PHARAOH_UI_MESSAGE_LIST_DRAW_H
#define PHARAOH_UI_MESSAGE_LIST_DRAW_H

#include <stdint.h>

#include "pharaoh/rendering/image_draw.h"
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/bitmap_font.h"
#include "pharaoh/ui/button_border.h"
#include "pharaoh/ui/generic_button_focus.h"
#include "pharaoh/ui/token_expansion.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct PharaohMessageListOperations {
    void *user_data;
    void (*city)(void *);                                              /* 0x004DDDC0 */
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536820 */
    void (*inner_panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536A30 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);               /* 0x004CCB30 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font_id, uint16_t color);                              /* 0x004CCBB0 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);               /* 0x004CCFD0 */
} PharaohMessageListOperations;

/* Message list window layout globals 0x00E950F4..0x00E95110. */
typedef struct PharaohMessageListLayout {
    int32_t inner_height_blocks;   /* 0x00E950F4 */
    int32_t inner_width_blocks;    /* 0x00E950F8 */
    int32_t inner_y;               /* 0x00E950FC */
    int32_t inner_x;               /* 0x00E95100 */
    int32_t height_blocks;         /* 0x00E95104 */
    int32_t width_blocks;          /* 0x00E95108 */
    int32_t y;                     /* 0x00E9510C */
    int32_t x;                     /* 0x00E95110 */
} PharaohMessageListLayout;

typedef struct PharaohMessageListState {
    PharaohMessageListLayout *layout;                /* 0x00E950F4 */
    const int32_t *origin_x, *origin_y;              /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *message_count;                    /* 0x00E951EC */
    const int32_t *font_title, *font_normal, *font_empty; /* 0x00F56FB4/F8C/F94 */
} PharaohMessageListState;

typedef struct PharaohMessageListRecord {
    int32_t parameter_1, parameter_2;
    int16_t year, type, sequence;
    uint8_t is_read, month;
    int16_t phrases[15];
    uint8_t reserved_2e[2];
} PharaohMessageListRecord;

typedef struct PharaohMessageLanguageRecord {
    int16_t type, message_type;
    uint8_t reserved_04[0x34];
    int32_t urgent, video_text, reserved_40, title_text;
    int32_t subtitle_text, content_text;
} PharaohMessageLanguageRecord;

typedef struct PharaohMessageListForegroundState {
    const PharaohMessageListLayout *layout;         /* 0x00E950F4 */
    PharaohMessageListRecord *messages;             /* 0x00E95228 */
    const PharaohMessageLanguageRecord *language_messages; /* 0x00E209B8 */
    const uint8_t *language_message_data;           /* value of 0x00E36C74 */
    int32_t *message_count;                         /* 0x00E951EC */
    int32_t *scroll_position;                       /* 0x00E9511C */
    int32_t *scroll;                                /* 0x00E95120 */
    int32_t *thumb_dragged;                         /* 0x00E95118 */
    int32_t *thumb_y;                               /* 0x00E95114 */
    int32_t *focus_primary;                         /* 0x007056C8 */
    int32_t *focus_secondary;                       /* 0x007056C4 */
    int32_t *shown_type;                            /* 0x00E951DC */
    int32_t *shown_index;                           /* 0x00E951E4 */
    uint8_t *ui_redraw;                             /* 0x00E38DC9 */
    const int32_t *message_icon_base;               /* 0x00F566EC */
    const int32_t *panel_button_base;               /* 0x00F56494 */
    const int32_t *font_red;                        /* 0x00F56FA4 */
    const int32_t *font_white;                      /* 0x00F56F9C */
    PharaohImageButtonRecord *help_button;          /* 0x005C7E98 */
    PharaohImageButtonRecord *close_button;         /* 0x005C80F0 */
    PharaohImageButtonRecord *scroll_up_button;     /* 0x005C8118 */
    PharaohImageButtonRecord *scroll_down_button;   /* 0x005C8140 */
    PharaohImageButtonDrawState *button_drawing;
    PharaohImageDrawContext *image_drawing;
    const PharaohButtonBorderContext *button_border;
    /* Glyphs of font_white and font_red: the host keeps one glyph set per font id. */
    const PharaohBitmapFont *font, *focused_font;
    PharaohBitmapTextDrawState *text_drawing;
    PharaohTextSelection *text_selection;
    char *number_scratch_256;
    const PharaohTextPointerTable *event_texts;
    const PharaohTokenExpansionEntry *event_tokens;
    const PharaohTokenExpansionOperations *event_operations;
} PharaohMessageListForegroundState;

/* Complete typed C translation of Pharaoh.exe 0x004E1870. */
void pharaoh_message_list_draw_background(const PharaohMessageListState *s,
    const PharaohMessageListOperations *o);

/* Complete typed C translation of Pharaoh.exe 0x004E1A50. */
void pharaoh_message_list_draw_messages(PharaohMessageListForegroundState *state);

#endif
