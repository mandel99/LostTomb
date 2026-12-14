#pragma once

#include "runtime/SoundEffectFiles.h"

enum {
    InterfaceSoundBindingCount = 19
};

typedef struct SoundEffectFileBinding {
    int32_t slot;
    const char *filename;
} SoundEffectFileBinding;

/* Native entry 0x0053AF90. Resets all 100 slots, then loads the 19
   interface/effect paths in native call order. */
void SoundEffectFilesInitialize(
    SoundEffectFileIds *fileIds,
    const SoundFileIdLoadContext *loadContext);
