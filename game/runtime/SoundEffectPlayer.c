#include "runtime/SoundEffectRequest.h"

static void DispatchToPlayer(void *data,
    const SoundEffectPlayRequest *request)
{
    const DigitalSoundDeviceContext *player=
        *(const DigitalSoundDeviceContext *const *)data;
    const DigitalSoundRequest actual={
        request->sampleMatchTag,request->soundFileId,request->volume,
        request->pan,request->loopCount};
    (void)DigitalSoundPlaySample(
        player->state,player->operations,&actual);
}

void SoundEffectRequestPlay(SoundEffectRequestState *state,
    const DigitalSoundDeviceContext *player,int32_t effectSlot)
{
    const DigitalSoundDeviceContext *live=player;
    const SoundEffectRequestOperations operations={&live,DispatchToPlayer};
    SoundEffectRequest(state,&operations,effectSlot);
}
