#include "runtime/SoundStreamFade.h"

enum {
    SoundStreamMusicChannel = 0,
    SoundStreamSpeechChannel = 1,
    SoundStreamFadeStep = 5
};

/* Complete C algorithm reused from the prior LostTomb SoundFades owner.
 * Native 0x0053B690 completes the fade synchronously; 0x0053B6F0 advances
 * only one step and is a different entry. */
void SoundStreamFadeToStop(
    const SoundStreamFadeContext *context, uint32_t channel)
{
    if (*context->soundBackendActive == 0 ||
        context->sound->streamHandles[channel] == 0 ||
        DigitalSoundStreamIsPlaying(context->sound, channel,
            context->streamOperations) == 0) return;

    int32_t volume = DigitalSoundStreamGetVolume(
        context->sound, channel, context->streamOperations);
    while (volume > 0) {
        volume = (int32_t)((uint32_t)volume - SoundStreamFadeStep);
        DigitalSoundStreamSetVolume(context->sound, channel,
            volume, context->streamOperations);
    }
    DigitalSoundStreamClose(context->sound, channel,
        context->streamOperations);
}

void SoundStreamFadeDown(
    const SoundStreamFadeContext *context, uint32_t channel)
{
    if (*context->soundBackendActive != 0 &&
        context->sound->streamHandles[channel] != 0 &&
        DigitalSoundStreamIsPlaying(context->sound, channel,
            context->streamOperations) != 0) {
        const int32_t volume = DigitalSoundStreamGetVolume(
            context->sound, channel, context->streamOperations);
        const int32_t nextVolume = (int32_t)((uint32_t)volume -
            SoundStreamFadeStep);
        if (nextVolume >= 0) {
            DigitalSoundStreamSetVolume(context->sound, channel,
                nextVolume, context->streamOperations);
            return;
        }
        DigitalSoundStreamClose(context->sound, channel,
            context->streamOperations);
    }

    if (channel == SoundStreamMusicChannel) {
        *context->musicFadeActive = 0;
    } else if (channel == SoundStreamSpeechChannel) {
        *context->speechFadeActive = 0;
    }
}
