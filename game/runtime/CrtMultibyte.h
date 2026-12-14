#pragma once

#include <stdint.h>

enum { CrtMbFlagCount = 257 };

/* The multibyte code page globals: _mbctype, __mbcodepage, __ismbcodepage,
   __mblcid and __mbulinfo. */
typedef struct CrtMultibyteState {
    uint8_t *flags;     /* 0x01266840, CrtMbFlagCount bytes */
    uint32_t *codepage; /* 0x01266710 */
    uint32_t *enabled;  /* 0x0126672C */
    uint32_t *locale;   /* 0x01266944 */
    uint32_t *symbols;  /* 0x01266720, 3 DWORDs */
} CrtMultibyteState;

typedef struct CrtMultibyteBlockTable {
    uint8_t *const *blocks;
    uint32_t count;
    int32_t *errorCode;
} CrtMultibyteBlockTable;

/* Native entry 0x00569A47. */
void CrtMultibyteReset(CrtMultibyteState *state);
uint32_t CrtTestMultibyteCharacter(
    const CrtMultibyteState *state, const uint16_t attributes[256],
    uint8_t character, uint32_t scalarMask, uint8_t multibyteMask);
uint32_t CrtIsMultibyteLeadByte(
    const CrtMultibyteState *state, uint8_t character);
uint8_t *CrtMultibyteFindCharacter(
    const CrtMultibyteState *state, uint8_t *text, uint32_t value);
uint8_t CrtMultibyteBlockFlag(
    const CrtMultibyteBlockTable *table, uint32_t index);
int32_t CrtMultibyteSetMode(
    const CrtMultibyteBlockTable *table,
    uint32_t index, int32_t mode);
uint32_t CrtLocaleFromCodepage(int32_t codepage);

/* Native entry 0x00567AE6. */
void CrtParseCommandLine(
    const CrtMultibyteState *state,
    const uint8_t *commandLine,
    char **arguments,
    uint8_t *buffer,
    int32_t *argumentCount,
    int32_t *characterCount);
