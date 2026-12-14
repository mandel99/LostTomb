#pragma once

#include <stdint.h>
#include "runtime/DigitalSoundDevice.h"

enum {
    SoundEffectRequestSlotCount = 19,
    SoundEffectRequestPanCenter = 0x40,
    SoundEffectRequestLoopCount = 1
};

typedef struct SoundEffectPlayRequest {
    int32_t sampleMatchTag;
    int32_t soundFileId;
    int32_t volume;
    int32_t pan;
    int32_t loopCount;
} SoundEffectPlayRequest;

_Static_assert(sizeof(SoundEffectPlayRequest) == 0x14,
               "native sound request size");

typedef struct SoundEffectRequestState {
    int32_t digitalSoundAvailable;
    uint8_t nativeSoundGate;
    const int32_t *soundFileIds; /* 0x00F543B8 */
    int32_t requestVolume;
    SoundEffectPlayRequest *request; /* 0x00E92DA8 */
} SoundEffectRequestState;

typedef struct SoundEffectRequestOperations {
    void *userData;
    void (*dispatch)(void *userData,
                     const SoundEffectPlayRequest *request);
} SoundEffectRequestOperations;

/* Original entry 0x0053B090. The caller supplies a valid effect slot in
   [0, SoundEffectRequestSlotCount). */
void SoundEffectRequest(
    SoundEffectRequestState *state,
    const SoundEffectRequestOperations *operations,
    int32_t effectSlot);
/* Concrete synchronous dispatcher to the complete55F0E8 C player. */
void SoundEffectRequestPlay(SoundEffectRequestState *,
    const DigitalSoundDeviceContext *,int32_t effectSlot);
