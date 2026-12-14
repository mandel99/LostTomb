#include "ui/CheatLookup.h"

#include "core/MemoryStrings.h"

#include <stddef.h>

_Static_assert(sizeof(CheatRecord) == 12 &&
               offsetof(CheatRecord, callback) == 4 &&
               offsetof(CheatRecord, allowedWhenDisabled) == 8,
               "cheat record layout must match Pharaoh.exe");

/* Complete typed one-callee C translation of Pharaoh.exe 0x0041D050. */
int32_t CheatFind(const char *text, uint8_t inputEnabled,
    uint8_t cheatsDisabled, const CheatRecord *records,
    uint32_t recordCount)
{
    uint8_t encoded[100];
    uint32_t index;

    StringCopyBounded((char *)encoded, text, sizeof(encoded));
    encoded[99] = 0;
    for (index = 0; encoded[index] != 0u; ++index)
        encoded[index] ^= 3u;

    if (inputEnabled == 0u)
        return -1;

    for (index = 0; index < recordCount; ++index) {
        const uint8_t *left;
        const uint8_t *right;
        if (cheatsDisabled != 0u &&
            records[index].allowedWhenDisabled == 0u)
            continue;

        left = encoded;
        right = records[index].encodedName;
        while (*left == *right) {
            if (*left == 0u)
                return (int32_t)index;
            ++left;
            ++right;
        }
    }
    return (int32_t)recordCount;
}

/* Complete typed translation of Pharaoh.exe 0x0041D010. The native sets only
 * AL, and its one caller (0x0041D3F0) discards it. */
uint8_t CheatExecute(int32_t cheatIndex, int32_t *executionCount,
    const CheatRecord *records, uint32_t recordCount)
{
    if (cheatIndex < 0 || (uint32_t)cheatIndex >= recordCount)
        return 0;
    *executionCount = (int32_t)((uint32_t)*executionCount + 1u);
    records[cheatIndex].callback();
    return 1;
}
