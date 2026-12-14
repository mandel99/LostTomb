#include "runtime/ApplicationWindowActivation.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "runtime/VideoPlayer.h"

int32_t ApplicationWindowHandleDeactivateAudio(
    uint32_t message, uintptr_t wparam,
    const ApplicationWindowActivateAudioContext *context)
{
    if (message != WM_ACTIVATE || (wparam >> 16) == 0) {
        return 0;
    }

    DigitalSoundStreamClose(context->soundManager,
        VideoStreamMusic, context->soundOperations);
    DigitalSoundStreamClose(context->soundManager,
        VideoStreamCity, context->soundOperations);
    DigitalSoundStreamClose(context->soundManager,
        VideoStreamSpeech, context->soundOperations);
    *context->foregroundRestorePending = 1;
    return 1;
}
