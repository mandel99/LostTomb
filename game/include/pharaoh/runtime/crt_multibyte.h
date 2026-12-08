#ifndef PHARAOH_RUNTIME_CRT_MULTIBYTE_H
#define PHARAOH_RUNTIME_CRT_MULTIBYTE_H

#include <stdint.h>

enum { PHARAOH_CRT_MB_FLAG_COUNT = 257 };

/* The multibyte code page globals: _mbctype, __mbcodepage, __ismbcodepage,
   __mblcid and __mbulinfo. */
typedef struct PharaohCrtMultibyteState {
    uint8_t *flags;     /* 0x01266840, PHARAOH_CRT_MB_FLAG_COUNT bytes */
    uint32_t *codepage; /* 0x01266710 */
    uint32_t *enabled;  /* 0x0126672C */
    uint32_t *locale;   /* 0x01266944 */
    uint32_t *symbols;  /* 0x01266720, 3 DWORDs */
} PharaohCrtMultibyteState;

typedef struct PharaohCrtMultibyteBlockTable {
    uint8_t *const *blocks;
    uint32_t count;
    int32_t *error_code;
} PharaohCrtMultibyteBlockTable;

/* Native entry 0x00569A47. */
void pharaoh_crt_multibyte_reset(PharaohCrtMultibyteState *state);
uint32_t pharaoh_crt_test_multibyte_character(
    const PharaohCrtMultibyteState *state, const uint16_t attributes[256],
    uint8_t character, uint32_t scalar_mask, uint8_t multibyte_mask);
uint32_t pharaoh_crt_is_multibyte_lead_byte(
    const PharaohCrtMultibyteState *state, uint8_t character);
uint8_t *pharaoh_crt_multibyte_find_character(
    const PharaohCrtMultibyteState *state, uint8_t *text, uint32_t value);
uint8_t pharaoh_crt_multibyte_block_flag(
    const PharaohCrtMultibyteBlockTable *table, uint32_t index);
int32_t pharaoh_crt_multibyte_set_mode(
    const PharaohCrtMultibyteBlockTable *table,
    uint32_t index, int32_t mode);
uint32_t pharaoh_crt_locale_from_codepage(int32_t codepage);

/* Native entry 0x00567AE6. */
void pharaoh_crt_parse_command_line(
    const PharaohCrtMultibyteState *state,
    const uint8_t *command_line,
    char **arguments,
    uint8_t *buffer,
    int32_t *argument_count,
    int32_t *character_count);

#endif
