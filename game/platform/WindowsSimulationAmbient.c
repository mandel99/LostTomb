#include "platform/WindowsSimulationAmbient.h"

#include <stddef.h>

#include "runtime/AmbientSelectLive.h"
#include "runtime/SoundStreamFade.h"
#include "runtime/SoundVolumeStep.h"
#include "ui/WindowIds.h"

_Static_assert(offsetof(SettingsFile, soundCityVolume) -
    offsetof(SettingsFile, soundMusicVolume) == 2 * sizeof(int32_t),
    "stream volumes 0x00E38EC8 are music, speech and city");

/* 0x005F9058: the monument value the selector compares with 1000; no native
   code writes it, so it keeps its initial 10000. */
static const int32_t AmbientMonumentValue = 10000;

static void AmbientRaise(void *data, uint32_t channel) /* 0x0053B790 */
{
    const WindowsSimulationAmbientContext *context = data;
    WindowsStartupHost *host = context->host;
    const SoundVolumeStepBindings step = {.enabled = &host->sound.ready,
        .streamEnabled = host->sound.state.streamHandles,
        .maxVolume = &host->settings.soundMusicVolume, .device = &host->sound.state,
        .ops = &host->sound.streamOperations};
    SoundStreamRaiseVolume(&step, channel);
}

void WindowsSimulationAmbientUpdate(
    const WindowsSimulationAmbientContext *context, uint8_t window,
    const uint32_t scores[12], const uint32_t *total)
{
    WindowsStartupHost *host;
    if (context == NULL || scores == NULL || total == NULL) return;
    if (context->locustCountdown == NULL || context->hailstormCountdown == NULL ||
            context->frogCountdown == NULL)
        return;
    if (*context->locustCountdown != 0 || *context->hailstormCountdown != 0 ||
            *context->frogCountdown != 0)
        return;
    host = context->host;
    if (host->cityScrollRequested != 0) {
        int32_t unusedMusic = 0, unusedSpeech = 0;
        const SoundStreamFadeContext fade = {&host->sound.state,
            &host->sound.streamOperations, &host->sound.ready,
            &unusedMusic, &unusedSpeech};
        SoundStreamFadeDown(&fade, 2);
    } else if (window == WindowCity || window == WindowBuildingInfo ||
            window == WindowMessageDialog) {
        const CityRecord *player =
            &context->players[*context->currentPlayer];
        AmbientSelectContext select = {.enabled = &host->sound.ready,
            .scores = (const int32_t *)(const void *)scores,
            .total = (const int32_t *)(const void *)total,
            .population = &player->population,
            .monumentValue = &AmbientMonumentValue,
            .active = &host->settings.soundCityEnabled,
            .current = context->currentStream,
            .sound = &host->sound.state, .ops = &host->sound.streamOperations,
            .user = (void *)context, .fadeUp = AmbientRaise};
        AmbientSelectLive(&select);
    } else if (DigitalSoundStreamIsPlaying(&host->sound.state, 2,
            &host->sound.streamOperations) != 0) {
        DigitalSoundStreamClose(&host->sound.state, 2,
            &host->sound.streamOperations);
    }
}
