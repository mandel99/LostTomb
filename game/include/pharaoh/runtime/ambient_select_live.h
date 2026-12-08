#ifndef PHARAOH_AMBIENT_SELECT_LIVE_H
#define PHARAOH_AMBIENT_SELECT_LIVE_H
#include "pharaoh/runtime/digital_sound_stream.h"
typedef struct PharaohAmbientSelectContext {
    const int32_t *enabled; /* 0x00F55B88 */
    const int32_t *scores; /* 0x00F55B50 */
    const int32_t *total; /* 0x00F55B84 */
    const int32_t *population; /* current player city record field */
    const int32_t *monument_value; /* 0x005F9058 */
    const uint8_t *active; /* 0x00E38EC0 */
    int32_t *current; /* 0x00F55B80 */
    PharaohDigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const PharaohDigitalSoundStreamCloseOperations *ops;
    void *user;
    void (*fade_up)(void *,uint32_t);
} PharaohAmbientSelectContext;
void pharaoh_ambient_select_live(PharaohAmbientSelectContext *c);
#endif
