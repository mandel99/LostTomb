#ifndef PHARAOH_RUNTIME_SOUND_AVAILABLE_SLOT_H
#define PHARAOH_RUNTIME_SOUND_AVAILABLE_SLOT_H
#include <stdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stddef.h>

typedef struct PharaohSoundAvailableSlots {
    uint8_t reserved_000[0x164];
    int32_t mode;
    uint8_t reserved_168[0x1e4-0x168];
    int32_t sample_count;
    uint8_t reserved_1e8[8];
    void **samples;
    uint8_t reserved_1f4[12];
    int32_t disabled;
} PharaohSoundAvailableSlots;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(PharaohSoundAvailableSlots,samples)==0x1f0,"native samples");
_Static_assert(offsetof(PharaohSoundAvailableSlots,disabled)==0x200,"native disabled");
#endif
/* 0x0055FAF7 */
int32_t pharaoh_sound_find_available_3d_slot(const PharaohSoundAvailableSlots *s,int32_t (*status)(void *sample));
#endif
