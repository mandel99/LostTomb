#include "runtime/SoundEffectRequest.h"

void SoundEffectRequest(
    SoundEffectRequestState *state,
    const SoundEffectRequestOperations *operations,
    int32_t effectSlot)
{
    if (state->digitalSoundAvailable == 0 ||
        effectSlot >= SoundEffectRequestSlotCount ||
        state->nativeSoundGate == 0) {
        return;
    }

    const int32_t soundFileId = state->soundFileIds[effectSlot];
    if (soundFileId < 0) {
        return;
    }

    state->request->sampleMatchTag = -1;
    state->request->soundFileId = soundFileId;
    state->request->volume = state->requestVolume;
    state->request->pan = SoundEffectRequestPanCenter;
    state->request->loopCount = SoundEffectRequestLoopCount;
    operations->dispatch(operations->userData, state->request);
}
