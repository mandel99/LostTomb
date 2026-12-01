#ifndef PHARAOH_RUNTIME_COMMAND_LINE_TAIL_LIVE_H
#define PHARAOH_RUNTIME_COMMAND_LINE_TAIL_LIVE_H
#include "pharaoh/runtime/crt_multibyte.h"
typedef struct PharaohCommandLineTailLive {
    const uint32_t *initialized; /* 0x01266A84 */
    uint8_t *const *command_line; /* 0x01267AA4 */
    const PharaohCrtMultibyteState *multibyte;
    void (*initialize_multibyte)(void *user); /* 0x00569BF5 */
    void *user;
} PharaohCommandLineTailLive;
/* 0x0056793C */
uint8_t *pharaoh_crt_command_line_tail(const PharaohCommandLineTailLive *c);
#endif
