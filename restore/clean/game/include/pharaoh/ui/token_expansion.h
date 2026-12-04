#ifndef PHARAOH_UI_TOKEN_EXPANSION_H
#define PHARAOH_UI_TOKEN_EXPANSION_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/runtime/text_loading.h"

typedef struct PharaohTokenExpansionEntry PharaohTokenExpansionEntry;

typedef const char *(*PharaohTokenExpansionResolve)(
    void *user_data, const PharaohTokenExpansionEntry *entry);

struct PharaohTokenExpansionEntry {
    const char *name;
    PharaohTokenExpansionResolve resolve;
};

typedef struct PharaohTokenExpansionOperations {
    void *user_data;
    int32_t (*compare_n)(void *user_data, const char *left,
        const char *right, size_t count);
} PharaohTokenExpansionOperations;

/* Complete typed translation of native 0x004CB980. Returns one after copying
   the source terminator, or zero for an unknown/unterminated token or when the
   destination capacity is exhausted. */
int32_t pharaoh_token_expand(
    const PharaohTokenExpansionEntry *entries,
    const PharaohTokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity);
void pharaoh_event_text_expand(
    const PharaohTokenExpansionEntry *entries,
    const PharaohTokenExpansionOperations *operations,
    const char *source, char *destination, int32_t capacity);

/* Complete translation of native 0x00448330, the request-phrase formatter.
   Its two operands are static objects, not caller state:
   - the phrase table 0x00784F20, built once at startup by the CRT initializer
     0x004482E0 -> 0x004482F0, which calls 0x004CBA60 with "EVENTMSG.TXT"
     (0x005D9A2C) and the id/name table 0x005D3010 ({id, "PHRASE_..."} pairs),
     and whose destructor 0x004CBD70 is registered by 0x00448310/0x00448320;
   - the token entries 0x00784F34, whose table pointer 0x004482D0 sets to
     0x005D2EC8 and which 0x00448370 shares.
   The native lookup is 0x004CBDB0 (`pharaoh_text_pointer_table_get`) and the
   expansion is 0x004CB980 (`pharaoh_token_expand`); the destination is cleared
   before the lookup, so an unknown id leaves an empty string. */
void pharaoh_event_phrase_format(
    const PharaohTextPointerTable *phrases,
    const PharaohTokenExpansionEntry *entries,
    const PharaohTokenExpansionOperations *operations,
    int32_t phrase_id, char *destination, int32_t capacity);

#endif
