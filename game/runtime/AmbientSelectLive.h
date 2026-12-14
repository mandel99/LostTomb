#pragma once
#include "runtime/DigitalSoundStream.h"
typedef struct AmbientSelectContext {
    const int32_t *enabled; /* 0x00F55B88 */
    const int32_t *scores; /* 0x00F55B50 */
    const int32_t *total; /* 0x00F55B84 */
    const int32_t *population; /* current player city record field */
    const int32_t *monumentValue; /* 0x005F9058 */
    const uint8_t *active; /* 0x00E38EC0 */
    int32_t *current; /* 0x00F55B80 */
    DigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *ops;
    void *user;
    void (*fadeUp)(void *,uint32_t);
} AmbientSelectContext;
void AmbientSelectLive(AmbientSelectContext *c);
