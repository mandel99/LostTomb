#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/DigitalSoundStream.h"

typedef struct SoundVolumeStepBindings {
    const int32_t *enabled; /* 0x00F55B88 */
    const uint32_t *streamEnabled; /* 0x00E92DD0 */
    const int32_t *maxVolume; /* 0x00E38EC8, 3 entries */
    const DigitalSoundDeviceState *device;
    const DigitalSoundStreamCloseOperations *ops;
} SoundVolumeStepBindings;
/* 0x0053B790 */
void SoundStreamRaiseVolume(const SoundVolumeStepBindings *c,uint32_t index);
