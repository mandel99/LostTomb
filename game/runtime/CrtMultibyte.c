#include "runtime/CrtMultibyte.h"

#include "core/MemoryStrings.h"

#include <stdbool.h>
#include <string.h>

void CrtMultibyteReset(CrtMultibyteState *state)
{
    memset(state->flags, 0, CrtMbFlagCount);
    *state->codepage = 0;
    *state->enabled = 0;
    *state->locale = 0;
    state->symbols[0] = 0;
    state->symbols[1] = 0;
    state->symbols[2] = 0;
}

static bool IsLeadByte(
    const CrtMultibyteState *state, uint8_t value)
{
    return (state->flags[(uint32_t)value + 1u] & 4u) != 0u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569800. */
uint32_t CrtTestMultibyteCharacter(
    const CrtMultibyteState *state, const uint16_t attributes[256],
    uint8_t character, uint32_t scalarMask, uint8_t multibyteMask)
{
    if ((state->flags[(uint32_t)character + 1u] & multibyteMask) != 0u)
        return 1;
    if (scalarMask != 0u && (attributes[character] & scalarMask) != 0u)
        return 1;
    return 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x005697EF. */
uint32_t CrtIsMultibyteLeadByte(
    const CrtMultibyteState *state, uint8_t character)
{
    return CrtTestMultibyteCharacter(
        state, NULL, character, 0u, 4u);
}

/* Complete typed translation of Pharaoh.exe 0x0056B104. */
uint8_t *CrtMultibyteFindCharacter(
    const CrtMultibyteState *state, uint8_t *text, uint32_t value)
{
    if (*state->enabled == 0u)
        return (uint8_t *)StringFindCharacter(
            (const char *)text, (int)value);
    for (;;) {
        const uint16_t first = *text;
        if (first == 0u) return value == 0u ? text : NULL;
        if (!IsLeadByte(state, (uint8_t)first)) {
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

static uint8_t *MultibyteBlockFlagAddress(
    const CrtMultibyteBlockTable *table, uint32_t index)
{
    return table->blocks[index >> 5] + 4u + (index & 31u) * 8u;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x005691BF. */
uint8_t CrtMultibyteBlockFlag(
    const CrtMultibyteBlockTable *table, uint32_t index)
{
    if (index >= table->count)
        return 0;
    return *MultibyteBlockFlagAddress(table, index) & UINT8_C(0x40);
}

/* Complete zero-callee C translation of Pharaoh.exe 0x0056ABA0. */
int32_t CrtMultibyteSetMode(
    const CrtMultibyteBlockTable *table,
    uint32_t index, int32_t mode)
{
    uint8_t *flagAddress;
    uint8_t flag;

    if (index < table->count) {
        flagAddress = MultibyteBlockFlagAddress(table, index);
        flag = *flagAddress;
        if ((flag & UINT8_C(1)) != 0u) {
            if (mode == 0x8000) {
                *flagAddress = flag & UINT8_C(0x7f);
            } else if (mode == 0x4000) {
                *flagAddress = flag | UINT8_C(0x80);
            } else {
                *table->errorCode = 0x16;
                return -1;
            }
            return (flag & UINT8_C(0x80)) != 0u ? 0x4000 : 0x8000;
        }
    }
    *table->errorCode = 9;
    return -1;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00569A14. */
uint32_t CrtLocaleFromCodepage(int32_t codepage)
{
    switch (codepage) {
    case 932: return 0x411;
    case 936: return 0x804;
    case 949: return 0x412;
    case 950: return 0x404;
    default: return 0;
    }
}

void CrtParseCommandLine(
    const CrtMultibyteState *state,
    const uint8_t *commandLine,
    char **arguments,
    uint8_t *buffer,
    int32_t *argumentCount,
    int32_t *characterCount)
{
    const uint8_t *current;
    char **argumentCursor;
    bool quoted = false;

    *characterCount = 0;
    *argumentCount = 1;
    if (arguments != NULL) {
        *arguments++ = (char *)buffer;
    }

    if (*commandLine == '"') {
        for (;;) {
            const uint8_t value = commandLine[1];
            current = commandLine + 1;
            if (value == '"' || value == 0u) break;
            if (IsLeadByte(state, value)) {
                ++*characterCount;
                if (buffer != NULL) {
                    *buffer++ = *current;
                    current = commandLine + 2;
                }
            }
            ++*characterCount;
            commandLine = current;
            if (buffer != NULL) *buffer++ = *current;
        }
        ++*characterCount;
        if (buffer != NULL) *buffer++ = 0;
        if (*current == '"') current = commandLine + 2;
    } else {
        uint8_t value;
        do {
            ++*characterCount;
            if (buffer != NULL) *buffer++ = *commandLine;
            value = *commandLine;
            current = commandLine + 1;
            if (IsLeadByte(state, value)) {
                ++*characterCount;
                if (buffer != NULL) *buffer++ = *current;
                current = commandLine + 2;
            }
            if (value == ' ') break;
            if (value == 0u) {
                --current;
                goto programNameComplete;
            }
            commandLine = current;
        } while (value != '\t');
        if (buffer != NULL) buffer[-1] = 0;
    }

programNameComplete:
    argumentCursor = arguments;
    while (*current != 0u) {
        while (*current == ' ' || *current == '\t') ++current;
        if (*current == 0u) break;

        if (argumentCursor != NULL) {
            *argumentCursor++ = (char *)buffer;
            arguments = argumentCursor;
        }
        ++*argumentCount;

        for (;;) {
            bool copyCharacter = true;
            uint32_t backslashes = 0;
            const uint8_t *quotePosition;
            uint8_t value;

            while (*current == '\\') {
                ++current;
                ++backslashes;
            }
            if (*current == '"') {
                quotePosition = current;
                if ((backslashes & 1u) == 0u) {
                    if (!quoted ||
                        (quotePosition = current + 1, current[1] != '"')) {
                        copyCharacter = false;
                        quotePosition = current;
                    }
                    quoted = !quoted;
                    argumentCursor = arguments;
                }
                backslashes >>= 1;
                current = quotePosition;
            }
            while (backslashes != 0u) {
                if (buffer != NULL) *buffer++ = '\\';
                ++*characterCount;
                --backslashes;
            }

            value = *current;
            if (value == 0u ||
                (!quoted && (value == ' ' || value == '\t'))) break;
            if (copyCharacter) {
                if (buffer == NULL) {
                    if (IsLeadByte(state, value)) {
                        ++current;
                        ++*characterCount;
                    }
                } else {
                    if (IsLeadByte(state, value)) {
                        *buffer++ = value;
                        ++current;
                        ++*characterCount;
                    }
                    *buffer++ = *current;
                }
                ++*characterCount;
            }
            ++current;
        }

        if (buffer != NULL) *buffer++ = 0;
        ++*characterCount;
    }

    if (argumentCursor != NULL) *argumentCursor = NULL;
    ++*argumentCount;
}
