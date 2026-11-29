#include "pharaoh/runtime/sound_effect_files.h"

void pharaoh_sound_effect_bind_file(
    PharaohSoundEffectFileIds *file_ids, int32_t slot,
    const char *filename,
    const PharaohSoundFileIdLoadContext *load_context)
{
    file_ids->values[slot] = pharaoh_sound_file_id_load(load_context,
        filename);
}

void pharaoh_walker_sound_bind_file(uint32_t *walker_channels,
    int32_t walker_type, const char *filename, int32_t sound_slot,
    const PharaohSoundFileIdLoadContext *load_context)
{
    const uint32_t index = (uint32_t)walker_type *
        PHARAOH_WALKER_SOUND_SLOTS_PER_TYPE + (uint32_t)sound_slot;
    walker_channels[index] = pharaoh_sound_file_id_load(load_context,
        filename);
}
