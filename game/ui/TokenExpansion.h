#pragma once

#include <stddef.h>
#include <stdint.h>

#include "runtime/TextLoading.h"

typedef struct TokenExpansionEntry TokenExpansionEntry;

typedef const char *(*TokenExpansionResolve)(
    void *userData, const TokenExpansionEntry *entry);

struct TokenExpansionEntry {
    const char *name;
    TokenExpansionResolve resolve;
};

typedef struct TokenExpansionOperations {
    void *userData;
    int32_t (*compareN)(void *userData, const char *left,
        const char *right, size_t count); /* 0x0056B240 */
} TokenExpansionOperations;

/* Complete typed translation of native 0x004CB980. Returns one after copying
   the source terminator, or zero for an unknown/unterminated token or when the
   destination capacity is exhausted. */
int32_t TokenExpand(
    const TokenExpansionEntry *entries,
    const TokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity);
void EventTextExpand(
    const TokenExpansionEntry *entries,
    const TokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity);
