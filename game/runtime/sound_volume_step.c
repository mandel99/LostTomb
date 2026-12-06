#include "pharaoh/runtime/sound_volume_step.h"
#include <string.h>



/* 0x0053B790 */
void pharaoh_sound_stream_raise_volume(const PharaohSoundVolumeStepBindings *c,uint32_t index)
{
    if (!*c->enabled || !c->stream_enabled[index]) return;
    if (!pharaoh_digital_sound_stream_is_playing(c->device,index,c->ops)) return;
    int32_t volume=(int32_t)((uint32_t)pharaoh_digital_sound_stream_get_volume(c->device,index,c->ops)+5u);
    if (index<3 && volume>c->max_volume[index]) volume=c->max_volume[index];
    pharaoh_digital_sound_stream_set_volume(c->device,index,volume,c->ops);
}

