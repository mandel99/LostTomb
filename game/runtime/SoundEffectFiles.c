#include "runtime/SoundEffectFiles.h"

void SoundEffectBindFile(
    SoundEffectFileIds *fileIds, int32_t slot,
    const char *filename,
    const SoundFileIdLoadContext *loadContext)
{
    fileIds->values[slot] = SoundFileIdLoad(loadContext,
        filename);
}

void WalkerSoundBindFile(uint32_t *walkerChannels,
    int32_t walkerType, const char *filename, int32_t soundSlot,
    const SoundFileIdLoadContext *loadContext)
{
    const uint32_t index = (uint32_t)walkerType *
        WalkerSoundSlotsPerType + (uint32_t)soundSlot;
    walkerChannels[index] = SoundFileIdLoad(loadContext,
        filename);
}
