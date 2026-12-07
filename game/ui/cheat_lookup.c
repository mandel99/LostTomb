#include "pharaoh/ui/cheat_lookup.h"

#include "pharaoh/core/memory_strings.h"

#include <stddef.h>

_Static_assert(sizeof(PharaohCheatRecord) == 12 &&
               offsetof(PharaohCheatRecord, callback) == 4 &&
               offsetof(PharaohCheatRecord, allowed_when_disabled) == 8,
               "cheat record layout must match Pharaoh.exe");

/* Complete typed one-callee C translation of Pharaoh.exe 0x0041D050. */
int32_t pharaoh_cheat_find(const char *text, uint8_t input_enabled,
    uint8_t cheats_disabled, const PharaohCheatRecord *records,
    uint32_t record_count)
{
    uint8_t encoded[100];
    uint32_t index;

    pharaoh_string_copy_bounded((char *)encoded, text, sizeof(encoded));
    encoded[99] = 0;
    for (index = 0; encoded[index] != 0u; ++index)
        encoded[index] ^= 3u;

    if (input_enabled == 0u)
        return -1;

    for (index = 0; index < record_count; ++index) {
        const uint8_t *left;
        const uint8_t *right;
        if (cheats_disabled != 0u &&
            records[index].allowed_when_disabled == 0u)
            continue;

        left = encoded;
        right = records[index].encoded_name;
        while (*left == *right) {
            if (*left == 0u)
                return (int32_t)index;
            ++left;
            ++right;
        }
    }
    return (int32_t)record_count;
}

/* Complete typed translation of Pharaoh.exe 0x0041D010. The native sets only
 * AL, and its one caller (0x0041D3F0) discards it. */
uint8_t pharaoh_cheat_execute(int32_t cheat_index, int32_t *execution_count,
    const PharaohCheatRecord *records, uint32_t record_count)
{
    if (cheat_index < 0 || (uint32_t)cheat_index >= record_count)
        return 0;
    *execution_count = (int32_t)((uint32_t)*execution_count + 1u);
    records[cheat_index].callback();
    return 1;
}
