#include "runtime/SoundVolumeStep.h"
#include <string.h>



/* 0x0053B790 */
void SoundStreamRaiseVolume(const SoundVolumeStepBindings *c,uint32_t index)
{
    if (!*c->enabled || !c->streamEnabled[index]) return;
    if (!DigitalSoundStreamIsPlaying(c->device,index,c->ops)) return;
    int32_t volume=(int32_t)((uint32_t)DigitalSoundStreamGetVolume(c->device,index,c->ops)+5u);
    if (index<3 && volume>c->maxVolume[index]) volume=c->maxVolume[index];
    DigitalSoundStreamSetVolume(c->device,index,volume,c->ops);
}

