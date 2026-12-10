#ifndef PHARAOH_UI_EVENT_TEXT_FORMAT_H
#define PHARAOH_UI_EVENT_TEXT_FORMAT_H
#include "pharaoh/runtime/text_loading.h"
#include "pharaoh/ui/token_expansion.h"
#include "pharaoh/runtime/quoted_settings_live.h"

/* Complete translation of native 0x00448330, the request-phrase formatter. A
   nonpositive capacity leaves the destination untouched.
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
void pharaoh_event_text_format(const PharaohTextPointerTable *table,
    const PharaohTokenExpansionEntry *tokens,
    const PharaohTokenExpansionOperations *operations,
    int32_t text_id, char *destination, int32_t capacity);
/* Static initializer 0x004482D0: points the token entries at 0x005D2EC8. */
typedef struct PharaohEventTextTokenInit {
    uintptr_t *token_table; /* 0x00784F34, a pointer cell */
    const void *entries; /* 0x005D2EC8 */
} PharaohEventTextTokenInit;
void pharaoh_event_text_tokens_static_init(const PharaohEventTextTokenInit *c); /* 0x004482D0 */
/* 0x005D3010: the 601 phrase keys of 0x00784F20, ended by {0xFFFFFFFF, NULL}. */
extern const PharaohQuotedSettingKey pharaoh_event_phrase_keys[602];
#endif
