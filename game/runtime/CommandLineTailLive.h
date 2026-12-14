#pragma once
#include "runtime/CrtMultibyte.h"
typedef struct CommandLineTailLive {
    const uint32_t *initialized; /* 0x01266A84 */
    uint8_t *const *commandLine; /* 0x01267AA4 */
    const CrtMultibyteState *multibyte;
    void (*initializeMultibyte)(void *user); /* 0x00569BF5 */
    void *user;
} CommandLineTailLive;
/* 0x0056793C */
uint8_t *CrtCommandLineTail(const CommandLineTailLive *c);
