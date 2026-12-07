#include "pharaoh/runtime/model_text.h"

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/ui/rich_text.h"

#include <stdio.h>

enum { NATIVE_NUMBER_SCAN_LIMIT = 999 };

uint32_t pharaoh_model_text_skip_to_number(const char *text)
{
    uint32_t offset;
    for (offset = 0; offset < NATIVE_NUMBER_SCAN_LIMIT; ++offset) {
        const uint8_t value = (uint8_t)text[offset];
        if ((value >= (uint8_t)'0' && value <= (uint8_t)'9') ||
            value == (uint8_t)'-') {
            return offset;
        }
    }
    return NATIVE_NUMBER_SCAN_LIMIT;
}

enum {
    MODEL_SEARCH_LIMIT = 299,
    MODEL_ERROR_TEXT_BYTES = 0x6c,
    MODEL_PROMPT_TEXT_BYTES = 0x5c,
    MODEL_MESSAGE_BOX_YES_NO = 4,
    MODEL_MESSAGE_BOX_NO = 7
};

int32_t pharaoh_model_text_open(const PharaohModelTextLoad *t,
    const char *filename, const char *no_screen_text, const char *no_file_text)
{
    const PharaohModelTextOperations *const o = t->operations;
    if (*t->spare_screen == NULL) {
        o->log(o->user_data, no_screen_text);
        return 0;
    }
    pharaoh_memory_fill_bytes((uint32_t *)(void *)*t->spare_screen,
        PHARAOH_MODEL_TEXT_SCRATCH_BYTES, 0);
    if (o->load_file(o->user_data, filename, *t->spare_screen, 0) == 0) {
        o->log(o->user_data, no_file_text);
        return 0;
    }
    return 1;
}

int32_t pharaoh_model_text_count_rows(const uint8_t *text, int32_t size)
{
    int32_t rows = 0;
    int32_t remaining = MODEL_SEARCH_LIMIT;
    do {
        const int32_t span =
            pharaoh_ini_find_byte((const char *)text, '{', size);
        if (span == 0) break;
        ++rows;
        text += span;
    } while (--remaining > 0);
    return rows;
}

int32_t pharaoh_model_text_confirm_rows(const PharaohModelTextLoad *t,
    int32_t rows, int32_t expected, const char *format, const char *caption)
{
    const PharaohModelTextOperations *const o = t->operations;
    char error_text[MODEL_ERROR_TEXT_BYTES];
    char prompt_text[MODEL_PROMPT_TEXT_BYTES];
    if (rows == expected) return 1;
    (void)snprintf(error_text, sizeof error_text, format, rows + 1, expected);
    (void)snprintf(prompt_text, sizeof prompt_text, t->prompt_format,
        error_text);
    if (o->message_box(o->user_data, *t->window, prompt_text, caption,
            MODEL_MESSAGE_BOX_YES_NO) == MODEL_MESSAGE_BOX_NO) {
        o->log(o->user_data, error_text);
        return 0;
    }
    return 1;
}

const uint8_t *pharaoh_model_text_parse_rows(const PharaohModelTextLoad *t,
    const uint8_t *text, int32_t size, int32_t *values, int32_t rows,
    int32_t columns)
{
    int32_t remaining = MODEL_SEARCH_LIMIT;
    for (int32_t row = 0; row < rows; ++row) {
        text += pharaoh_ini_find_byte((const char *)text, '{', size);
        for (int32_t column = 0; column < columns; ++column) {
            text += pharaoh_model_text_skip_to_number((const char *)text);
            *values++ = pharaoh_parse_decimal_with_tail(text, t->decimal_tail);
            text += pharaoh_ini_find_byte((const char *)text, ',', size);
        }
        if (--remaining <= 0) break;
    }
    return text;
}
