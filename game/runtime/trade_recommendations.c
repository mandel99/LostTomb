#include "pharaoh/runtime/trade_recommendations.h"

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/ui/rich_text.h"

#include <stdio.h>

enum {
    TRADE_SEARCH_LIMIT = 299,
    TRADE_ERROR_TEXT_BYTES = 0x6c,
    TRADE_PROMPT_TEXT_BYTES = 0x5c,
    TRADE_MESSAGE_BOX_YES_NO = 4,
    TRADE_MESSAGE_BOX_NO = 7
};

/* Complete C translation of Pharaoh.exe 0x00541310. */
int32_t pharaoh_trade_recommendations_load(
    const PharaohTradeModelLoadContext *c)
{
    const PharaohTradeModelOperations *const o = c->operations;
    const uint8_t *text;
    int32_t size;
    int32_t rows = 0;
    int32_t remaining;

    if (*c->spare_screen == NULL) {
        o->log(o->user_data, c->no_screen_text);
        return 0;
    }
    pharaoh_memory_fill_bytes((uint32_t *)(void *)*c->spare_screen,
        PHARAOH_TRADE_MODEL_SCRATCH_BYTES, 0);
    if (o->load_file(o->user_data, c->filename, *c->spare_screen, 0) == 0) {
        o->log(o->user_data, c->no_file_text);
        return 0;
    }
    size = o->file_size(o->user_data, c->filename);
    text = *c->spare_screen;
    remaining = TRADE_SEARCH_LIMIT;
    do {
        const int32_t span =
            pharaoh_ini_find_byte((const char *)text, '{', size);
        if (span == 0) break;
        ++rows;
        text += span;
    } while (--remaining > 0);
    if (rows != PHARAOH_TRADE_RECOMMENDATION_ROWS) {
        char error_text[TRADE_ERROR_TEXT_BYTES];
        char prompt_text[TRADE_PROMPT_TEXT_BYTES];
        (void)snprintf(error_text, sizeof error_text, c->row_count_format,
            rows + 1, PHARAOH_TRADE_RECOMMENDATION_ROWS);
        (void)snprintf(prompt_text, sizeof prompt_text, c->prompt_format,
            error_text);
        if (o->message_box(o->user_data, *c->window, prompt_text,
                c->prompt_caption, TRADE_MESSAGE_BOX_YES_NO) ==
                TRADE_MESSAGE_BOX_NO) {
            o->log(o->user_data, error_text);
            return 0;
        }
    }
    text = *c->spare_screen;
    remaining = TRADE_SEARCH_LIMIT;
    for (int32_t row = 0; row < PHARAOH_TRADE_RECOMMENDATION_ROWS; ++row) {
        text += pharaoh_ini_find_byte((const char *)text, '{', size);
        for (int32_t column = 0;
                column < PHARAOH_TRADE_RECOMMENDATION_COLUMNS; ++column) {
            text += pharaoh_model_text_skip_to_number((const char *)text);
            c->recommendations[row][column] =
                pharaoh_parse_decimal_with_tail(text, c->decimal_tail);
            text += pharaoh_ini_find_byte((const char *)text, ',', size);
        }
        if (--remaining <= 0) break;
    }
    o->log(o->user_data, c->loaded_text);
    return 1;
}
