#pragma once

#include <stdint.h>
#include "runtime/DigitalSoundStream.h"

typedef struct ApplicationWindowActivateAudioContext {
    int32_t *foregroundRestorePending;
    DigitalSoundDeviceState *soundManager;
    const DigitalSoundStreamCloseOperations *soundOperations;
} ApplicationWindowActivateAudioContext;

/* Implements the native WM_ACTIVATE branch when its high-word minimized
   flag is set. The focus-restoration branch remains in the host proc. */
int32_t ApplicationWindowHandleDeactivateAudio(
    uint32_t message, uintptr_t wparam,
    const ApplicationWindowActivateAudioContext *context);
