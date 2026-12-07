#include "pharaoh/runtime/event_reason_phrases.h"

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/runtime/model_text.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/ui/rich_text.h"

#include <stdio.h>

enum {
    REASON_ERROR_TEXT_BYTES = 0x6c,
    REASON_PROMPT_TEXT_BYTES = 0x5c,
    REASON_MESSAGE_BOX_YES_NO = 4,
    REASON_MESSAGE_BOX_NO = 7
};

/* Complete C translation of Pharaoh.exe 0x0044EFA0. */
uint8_t pharaoh_event_reason_phrases_load(
    const PharaohEventReasonPhraseContext *c)
{
    const PharaohEventReasonPhraseOperations *const o = c->operations;
    const uint8_t *text;
    int32_t size;
    int32_t span;
    int32_t rows = 0;

    if (*c->spare_screen == NULL) {
        o->log(o->user_data, c->no_screen_text);
        return 0;
    }
    pharaoh_memory_fill_bytes((uint32_t *)(void *)*c->spare_screen,
        PHARAOH_EVENT_REASON_TEXT_BUFFER_BYTES, 0);
    if (o->load_file(o->user_data, c->filename, *c->spare_screen, 0) == 0) {
        o->log(o->user_data, c->no_file_text);
        return 0;
    }
    size = o->file_size(o->user_data, c->filename);
    text = *c->spare_screen;
    span = pharaoh_ini_find_byte((const char *)text, '{', size);
    if (span != 0) {
        do {
            if (++rows > PHARAOH_EVENT_REASON_PHRASE_ROWS) break;
            text += span;
            span = pharaoh_ini_find_byte((const char *)text, '{', size);
        } while (span != 0);
    }
    if (rows != PHARAOH_EVENT_REASON_PHRASE_ROWS) {
        char error_text[REASON_ERROR_TEXT_BYTES];
        char prompt_text[REASON_PROMPT_TEXT_BYTES];
        (void)snprintf(error_text, sizeof error_text, c->row_count_format,
            PHARAOH_EVENT_REASON_PHRASE_ROWS);
        (void)snprintf(prompt_text, sizeof prompt_text, c->prompt_format,
            error_text);
        if (o->message_box(o->user_data, *c->window, prompt_text,
                c->prompt_caption, REASON_MESSAGE_BOX_YES_NO) ==
                REASON_MESSAGE_BOX_NO) {
            o->log(o->user_data, error_text);
            return 0;
        }
    }
    text = *c->spare_screen;
    for (int32_t row = 0; row < PHARAOH_EVENT_REASON_PHRASE_ROWS; ++row) {
        text += pharaoh_ini_find_byte((const char *)text, '{', size);
        for (int32_t column = 0; column < PHARAOH_EVENT_REASON_PHRASE_COLUMNS;
                ++column) {
            text += pharaoh_model_text_skip_to_number((const char *)text);
            c->table->value[row][column] =
                (uint8_t)pharaoh_parse_decimal_with_tail(text, c->decimal_tail);
            text += pharaoh_ini_find_byte((const char *)text, ',', size);
        }
    }
    o->log(o->user_data, c->loaded_text);
    return 1;
}
