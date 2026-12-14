/* Mission briefing and victory speech backdrop. */
#include "ui/MissionSpeechScreen.h"

void MissionSpeechScreenDraw(const MissionSpeechScreenContext *c,
    const MissionSpeechScreenOperations *o)
{
    const int32_t kind = *c->screenKind;
    int32_t image;

    *c->viewWidth = *c->screenWidth;
    *c->viewX = (0x400 - *c->screenWidth) / 2;
    *c->viewHeight = *c->screenHeight;
    *c->viewY = (0x300 - *c->screenHeight) / 2;
    if (kind == 1) {
        o->drawImage(o->userData, *c->backgroundImage, 0, 0);
        return;
    }
    if (kind != 0 && kind != 2) {
        return;
    }
    image = *c->backgroundImage + (kind == 0 ? 1 : 0);
    if (kind == 2) {
        *c->speechStarted = 1;
        *c->speechPending = 1;
    }
    if (*c->speechDisabled != 0) {
        o->drawImage(o->userData, image, 0, 0);
    } else if (*c->missionId != 0x7f) {
        const int32_t id = *c->missionId;
        const SpeechFileName *files;
        o->drawImage(o->userData, image, 0, 0);
        if (kind == 0) {
            *c->speechStarted = 1;
            *c->speechPending = 1;
            files = *c->classicCampaign != 0 ? c->introClassicFiles : c->introFiles;
        } else {
            files = *c->classicCampaign == 0 ? c->victoryFiles : c->victoryClassicFiles;
        }
        o->playSpeech(o->userData, files[id]);
    }
    *c->redraw = 1;
}
