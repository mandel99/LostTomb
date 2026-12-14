#include "runtime/SoundEffectInitialization.h"

#include <stdint.h>

static const SoundEffectFileBinding interfaceSoundBindings[
    InterfaceSoundBindingCount] = {
    { 0, "audio\\wavs\\button.wav" },
    { 1, "audio\\wavs\\no.wav" },
    { 2, "audio\\wavs\\dig.wav" },
    { 3, "audio\\wavs\\fire.wav" },
    { 4, "audio\\wavs\\crash.wav" },
    { 5, "audio\\wavs\\splash.wav" },
    { 6, "audio\\wavs\\menu.wav" },
    { 7, "audio\\wavs\\build.wav" },
    { 8, "audio\\wavs\\build.wav" },
    { 9, "audio\\wavs\\fanfare1.wav" },
    { 10, "audio\\wavs\\fanfare2.wav" },
    { 17, "audio\\wavs\\crash.wav" },
    { 18, "audio\\wavs\\fire.wav" },
    { 11, "audio\\wavs\\ship_collision_beam.wav" },
    { 12, "audio\\wavs\\ship_collision_fore_quarter.wav" },
    { 13, "audio\\wavs\\ship_collision_aft_quarter.wav" },
    { 14, "audio\\wavs\\ship_collision_bow.wav" },
    { 15, "audio\\wavs\\ship_collision_stern.wav" },
    { 16, "audio\\wavs\\ship_order_top_speed.wav" }
};

void SoundEffectFilesInitialize(
    SoundEffectFileIds *fileIds,
    const SoundFileIdLoadContext *loadContext)
{
    for (int32_t slot = 0;
         slot < SoundEffectFileSlotCount; ++slot) {
        fileIds->values[slot] = UINT32_MAX;
    }

    for (uint32_t index = 0;
         index < InterfaceSoundBindingCount; ++index) {
        const SoundEffectFileBinding *binding =
            &interfaceSoundBindings[index];
        SoundEffectBindFile(fileIds, binding->slot,
            binding->filename, loadContext);
    }
}
