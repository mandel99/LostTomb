#include "pharaoh/runtime/sound_available_slot.h"
#include <string.h>



/* 0x0055FAF7 */
int32_t pharaoh_sound_find_available_3d_slot(const PharaohSoundAvailableSlots *s,int32_t (*status)(void *sample))
{
    if (s->mode==5 || s->disabled!=0) return -1;
    for (int32_t i=0;i<s->sample_count;++i) {
        if (status(s->samples[i])!=4) return i;
    }
    return -1;
}

