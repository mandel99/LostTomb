#ifndef PHARAOH_RUNTIME_SOUND_VOLUME_STEP_H
#define PHARAOH_RUNTIME_SOUND_VOLUME_STEP_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/runtime/digital_sound_stream.h"

typedef struct PharaohSoundVolumeStepBindings {
    const int32_t *enabled; /* 0x00F55B88 */
    const uint32_t *stream_enabled; /* 0x00E92DD0 */
    const int32_t *max_volume; /* 0x00E38EC8, 3 entries */
    const PharaohDigitalSoundDeviceState *device;
    const PharaohDigitalSoundStreamCloseOperations *ops;
} PharaohSoundVolumeStepBindings;
/* 0x0053B790 */
void pharaoh_sound_stream_raise_volume(const PharaohSoundVolumeStepBindings *c,uint32_t index);
#endif
