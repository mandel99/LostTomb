#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdint.h>
#include <stddef.h>

typedef struct SoundAvailableSlots {
    uint8_t reserved000[0x164];
    int32_t mode;
    uint8_t reserved168[0x1e4-0x168];
    int32_t sampleCount;
    uint8_t reserved1e8[8];
    void **samples;
    uint8_t reserved1f4[12];
    int32_t disabled;
} SoundAvailableSlots;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(SoundAvailableSlots,samples)==0x1f0,"native samples");
_Static_assert(offsetof(SoundAvailableSlots,disabled)==0x200,"native disabled");
#endif
/* 0x0055FAF7 */
int32_t SoundFindAvailable3dSlot(const SoundAvailableSlots *s,int32_t (*status)(void *sample));
