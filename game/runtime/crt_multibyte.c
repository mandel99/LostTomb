#include "pharaoh/runtime/crt_multibyte.h"

#include "pharaoh/core/memory_strings.h"

#include <stdbool.h>
#include <string.h>

void pharaoh_crt_multibyte_reset(PharaohCrtMultibyteState *state)
{
    memset(state->flags, 0, PHARAOH_CRT_MB_FLAG_COUNT);
    *state->codepage = 0;
    *state->enabled = 0;
    *state->locale = 0;
    state->symbols[0] = 0;
    state->symbols[1] = 0;
    state->symbols[2] = 0;
}

static bool is_lead_byte(
    const PharaohCrtMultibyteState *state, uint8_t value)
{
    return (state->flags[(uint32_t)value + 1u] & 4u) != 0u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569800. */
uint32_t pharaoh_crt_test_multibyte_character(
    const PharaohCrtMultibyteState *state, const uint16_t attributes[256],
    uint8_t character, uint32_t scalar_mask, uint8_t multibyte_mask)
{
    if ((state->flags[(uint32_t)character + 1u] & multibyte_mask) != 0u)
        return 1;
    if (scalar_mask != 0u && (attributes[character] & scalar_mask) != 0u)
        return 1;
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x005697EF. */
uint32_t pharaoh_crt_is_multibyte_lead_byte(
    const PharaohCrtMultibyteState *state, uint8_t character)
{
    return pharaoh_crt_test_multibyte_character(
        state, NULL, character, 0u, 4u);
}

/* Complete typed translation of Pharaoh.exe 0x0056B104. */
uint8_t *pharaoh_crt_multibyte_find_character(
    const PharaohCrtMultibyteState *state, uint8_t *text, uint32_t value)
{
    if (*state->enabled == 0u)
        return (uint8_t *)pharaoh_string_find_character(
            (const char *)text, (int)value);
    for (;;) {
        const uint16_t first = *text;
        if (first == 0u) return value == 0u ? text : NULL;
        if (!is_lead_byte(state, (uint8_t)first)) {
            if (value == first) return text;
            ++text;
        } else {
            const uint8_t second = text[1];
            if (second == 0u) return NULL;
            if (value == ((uint32_t)first << 8) + second) return text;
            text += 2;
        }
    }
}

static uint8_t *multibyte_block_flag_address(
    const PharaohCrtMultibyteBlockTable *table, uint32_t index)
{
    return table->blocks[index >> 5] + 4u + (index & 31u) * 8u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005691BF. */
uint8_t pharaoh_crt_multibyte_block_flag(
    const PharaohCrtMultibyteBlockTable *table, uint32_t index)
{
    if (index >= table->count)
        return 0;
    return *multibyte_block_flag_address(table, index) & UINT8_C(0x40);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056ABA0. */
int32_t pharaoh_crt_multibyte_set_mode(
    const PharaohCrtMultibyteBlockTable *table,
    uint32_t index, int32_t mode)
{
    uint8_t *flag_address;
    uint8_t flag;

    if (index < table->count) {
        flag_address = multibyte_block_flag_address(table, index);
        flag = *flag_address;
        if ((flag & UINT8_C(1)) != 0u) {
            if (mode == 0x8000) {
                *flag_address = flag & UINT8_C(0x7f);
            } else if (mode == 0x4000) {
                *flag_address = flag | UINT8_C(0x80);
            } else {
                *table->error_code = 0x16;
                return -1;
            }
            return (flag & UINT8_C(0x80)) != 0u ? 0x4000 : 0x8000;
        }
    }
    *table->error_code = 9;
    return -1;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569A14. */
uint32_t pharaoh_crt_locale_from_codepage(int32_t codepage)
{
    switch (codepage) {
    case 932: return 0x411;
    case 936: return 0x804;
    case 949: return 0x412;
    case 950: return 0x404;
    default: return 0;
    }
}

void pharaoh_crt_parse_command_line(
    const PharaohCrtMultibyteState *state,
    const uint8_t *command_line,
    char **arguments,
    uint8_t *buffer,
    int32_t *argument_count,
    int32_t *character_count)
{
    const uint8_t *current;
    char **argument_cursor;
    bool quoted = false;

    *character_count = 0;
    *argument_count = 1;
    if (arguments != NULL) {
        *arguments++ = (char *)buffer;
    }

    if (*command_line == '"') {
        for (;;) {
            const uint8_t value = command_line[1];
            current = command_line + 1;
            if (value == '"' || value == 0u) break;
            if (is_lead_byte(state, value)) {
                ++*character_count;
                if (buffer != NULL) {
                    *buffer++ = *current;
                    current = command_line + 2;
                }
            }
            ++*character_count;
            command_line = current;
            if (buffer != NULL) *buffer++ = *current;
        }
        ++*character_count;
        if (buffer != NULL) *buffer++ = 0;
        if (*current == '"') current = command_line + 2;
    } else {
        uint8_t value;
        do {
            ++*character_count;
            if (buffer != NULL) *buffer++ = *command_line;
            value = *command_line;
            current = command_line + 1;
            if (is_lead_byte(state, value)) {
                ++*character_count;
                if (buffer != NULL) *buffer++ = *current;
                current = command_line + 2;
            }
            if (value == ' ') break;
            if (value == 0u) {
                --current;
                goto program_name_complete;
            }
            command_line = current;
        } while (value != '\t');
        if (buffer != NULL) buffer[-1] = 0;
    }

program_name_complete:
    argument_cursor = arguments;
    while (*current != 0u) {
        while (*current == ' ' || *current == '\t') ++current;
        if (*current == 0u) break;

        if (argument_cursor != NULL) {
            *argument_cursor++ = (char *)buffer;
            arguments = argument_cursor;
        }
        ++*argument_count;

        for (;;) {
            bool copy_character = true;
            uint32_t backslashes = 0;
            const uint8_t *quote_position;
            uint8_t value;

            while (*current == '\\') {
                ++current;
                ++backslashes;
            }
            if (*current == '"') {
                quote_position = current;
                if ((backslashes & 1u) == 0u) {
                    if (!quoted ||
                        (quote_position = current + 1, current[1] != '"')) {
                        copy_character = false;
                        quote_position = current;
                    }
                    quoted = !quoted;
                    argument_cursor = arguments;
                }
                backslashes >>= 1;
                current = quote_position;
            }
            while (backslashes != 0u) {
                if (buffer != NULL) *buffer++ = '\\';
                ++*character_count;
                --backslashes;
            }

            value = *current;
            if (value == 0u ||
                (!quoted && (value == ' ' || value == '\t'))) break;
            if (copy_character) {
                if (buffer == NULL) {
                    if (is_lead_byte(state, value)) {
                        ++current;
                        ++*character_count;
                    }
                } else {
                    if (is_lead_byte(state, value)) {
                        *buffer++ = value;
                        ++current;
                        ++*character_count;
                    }
                    *buffer++ = *current;
                }
                ++*character_count;
            }
            ++current;
        }

        if (buffer != NULL) *buffer++ = 0;
        ++*character_count;
    }

    if (argument_cursor != NULL) *argument_cursor = NULL;
    ++*argument_count;
}
