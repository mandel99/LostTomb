#include "ui/TokenExpansion.h"

/* Complete one-callee C translation of Pharaoh.exe 0x00448370. */
void EventTextExpand(
    const TokenExpansionEntry *entries,
    const TokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity)
{
    destination[0] = '\0';
    (void)TokenExpand(
        entries, operations, source, destination, capacity);
}

int32_t TokenExpand(
    const TokenExpansionEntry *entries,
    const TokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity)
{
    int32_t sourceIndex = 0;
    int32_t destinationIndex = 0;

    for (;;) {
        char value = source[sourceIndex];
        while (value != '[') {
            if (destinationIndex >= capacity) return 0;
            destination[destinationIndex] = value;
            if (value == '\0') return 1;
            ++sourceIndex;
            ++destinationIndex;
            value = source[sourceIndex];
        }

        const int32_t tokenStart = sourceIndex + 1;
        do {
            ++sourceIndex;
            value = source[sourceIndex];
            if (value == '\0') return 0;
        } while (value != ']');

        const size_t tokenLength =
            (size_t)(sourceIndex - tokenStart);
        const TokenExpansionEntry *entry = entries;
        while (entry->name != NULL &&
               operations->compareN(operations->userData, entry->name,
                   source + tokenStart, tokenLength) != 0) {
            ++entry;
        }
        if (entry->name == NULL) return 0;

        const char *replacement = entry->resolve(
            operations->userData, entry);
        if (replacement != NULL) {
            while (*replacement != '\0') {
                if (destinationIndex >= capacity) return 0;
                destination[destinationIndex++] = *replacement++;
            }
        }
        ++sourceIndex;
    }
}
