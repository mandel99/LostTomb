#include "runtime/SoundAvailableSlot.h"
#include <string.h>



/* 0x0055FAF7 */
int32_t SoundFindAvailable3dSlot(const SoundAvailableSlots *s,int32_t (*status)(void *sample))
{
    if (s->mode==5 || s->disabled!=0) return -1;
    for (int32_t i=0;i<s->sampleCount;++i) {
        if (status(s->samples[i])!=4) return i;
    }
    return -1;
}

