#pragma once

#include <stdint.h>

#include "runtime/SoundFileIdLoad.h"

enum {
    SoundEffectFileSlotCount = 100,
    WalkerSoundSlotsPerType = 5
};

typedef struct SoundEffectFileIds {
    uint32_t values[SoundEffectFileSlotCount];
} SoundEffectFileIds;

_Static_assert(sizeof(SoundEffectFileIds) == 400,
    "native sound-effect file-ID table size");

/* Native entry 0x0053AF70. The native routine stores the loader's full
   32-bit result at the supplied slot without a range check. */
void SoundEffectBindFile(
    SoundEffectFileIds *fileIds, int32_t slot,
    const char *filename,
    const SoundFileIdLoadContext *loadContext);

void WalkerSoundBindFile(uint32_t *walkerChannels,
    int32_t walkerType, const char *filename, int32_t soundSlot,
    const SoundFileIdLoadContext *loadContext);
