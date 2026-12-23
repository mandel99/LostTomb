/* Mission briefing and victory speech backdrop. */
#include "ui/MissionSpeechScreen.h"

/* The backdrop is 1024x768; 0x00E38EA8 holds 0x7F when no mission is set. */
enum { SpeechBackdropWidth = 1024, SpeechBackdropHeight = 768, SpeechMissionNone = 0x7f };
/* The screen kinds of 0x006FDCB0. */
enum { SpeechScreenIntro = 0, SpeechScreenStill = 1, SpeechScreenVictory = 2 };

void MissionSpeechScreenDraw(const MissionSpeechScreenContext *c,
    const MissionSpeechScreenOperations *o)
{
    const int32_t kind = *c->screenKind;
    int32_t image;

    *c->viewWidth = *c->screenWidth;
    *c->viewX = (SpeechBackdropWidth - *c->screenWidth) / 2;
    *c->viewHeight = *c->screenHeight;
    *c->viewY = (SpeechBackdropHeight - *c->screenHeight) / 2;
    if (kind == SpeechScreenStill) {
        o->drawImage(o->userData, *c->backgroundImage, 0, 0);
        return;
    }
    if (kind != SpeechScreenIntro && kind != SpeechScreenVictory) {
        return;
    }
    image = *c->backgroundImage + (kind == SpeechScreenIntro ? 1 : 0);
    if (kind == SpeechScreenVictory) {
        *c->speechStarted = 1;
        *c->speechPending = 1;
    }
    if (*c->speechDisabled != 0) {
        o->drawImage(o->userData, image, 0, 0);
    } else if (*c->missionId != SpeechMissionNone) {
        const int32_t id = *c->missionId;
        const SpeechFileName *files;
        o->drawImage(o->userData, image, 0, 0);
        if (kind == SpeechScreenIntro) {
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
