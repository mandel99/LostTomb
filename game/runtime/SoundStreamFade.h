#pragma once

#include "runtime/DigitalSoundStream.h"

typedef struct SoundStreamFadeContext {
    DigitalSoundDeviceState *sound; /* 0x00E92BF8 */
    const DigitalSoundStreamCloseOperations *streamOperations;
    const int32_t *soundBackendActive; /* 0x00F55B88 */
    int32_t *musicFadeActive; /* 0x00F55B8C */
    int32_t *speechFadeActive; /* 0x00F55B90 */
} SoundStreamFadeContext;

/* Native entry 0x0053B690. Complete fade and close, without frame stepping. */
void SoundStreamFadeToStop(
    const SoundStreamFadeContext *context, uint32_t channel);

/* Native entry 0x0053B6F0. Channel 0 is music, channel 1 is speech. */
void SoundStreamFadeDown(
    const SoundStreamFadeContext *context, uint32_t channel);
