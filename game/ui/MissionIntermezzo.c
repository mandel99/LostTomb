#include "core/NativeFunctionIds.h"
#include "ui/MissionIntermezzo.h"

enum {
    MissionChoiceSize = 44,
    DefaultTransitionTextId = 37,
    NoMission = 0x7f
};

void MissionChoiceHandleInput(
    MissionChoiceInputState *state,
    const MissionChoiceInputOperations *operations)
{
    if (state->inputEnabled == 0) return;

    const int32_t selected = state->settings->campaignLink;
    if (selected < 0 || selected >= state->index->count) {
        operations->selectionFailure(operations->userData,
            FunctionIconRowPick);
        return;
    }

    const CampaignLink *const link =
        &state->index->records[selected].link;
    for (int32_t choice = 0; choice < link->choiceCount; ++choice) {
        const CampaignChoice *const item = &link->choices[choice];
        if (operations->mouseInside(operations->userData,
                item->x + state->originX, item->y + state->originY,
                MissionChoiceSize, MissionChoiceSize) != 0) {
            *state->selectedChoice = (uint8_t)(choice + 1);
            operations->playFanfare(operations->userData,
                (choice & 1) != 0 ? "wavs\\Fanfare_Nu5.wav" :
                                    "wavs\\Fanfare_Nu1.wav",
                1, 0);
            *state->redrawRequested = 1;
            return;
        }
    }
}

void IntermezzoPrepare(IntermezzoState *state,
    const IntermezzoOperations *operations)
{
    *state->viewWidth = state->screenWidth;
    *state->viewX = (1024 - state->screenWidth) / 2;
    *state->viewHeight = state->screenHeight;
    *state->viewY = (768 - state->screenHeight) / 2;

    if (state->mode == 1) {
        operations->drawSprite(operations->userData,
            state->backgroundImage, 0, 0);
        return;
    }
    if (state->mode != 0 && state->mode != 2) return;

    if (state->mode == 2) {
        *state->musicFlagA = 1;
        *state->musicFlagB = 1;
    }
    if (state->scenarioMode != 0) {
        operations->drawSprite(operations->userData,
            state->backgroundImage + (state->mode == 0), 0, 0);
        *state->redrawRequested = 1;
        return;
    }
    if (state->missionId != NoMission) {
        operations->drawSprite(operations->userData,
            state->backgroundImage + (state->mode == 0), 0, 0);
        if (state->mode == 0) {
            *state->musicFlagA = 1;
            *state->musicFlagB = 1;
        }
        operations->playMissionTrack(operations->userData,
            state->mode == 2, state->classicalNames, state->missionId);
    }
    *state->redrawRequested = 1;
}

int32_t MissionTransitionTextId(
    const CampaignIndex *index, const SettingsFile *settings,
    int32_t scenarioMode)
{
    if (scenarioMode == 0) {
        const int32_t selected = settings->campaignLink;
        if (selected >= 0 && selected < index->count) {
            return index->records[selected].link.transitionTextId;
        }
    }
    return DefaultTransitionTextId;
}

static const CampaignLink *SelectedLink(
    const MissionChoiceRenderState *state)
{
    const int32_t selected = state->settings->campaignLink;
    if (selected < 0 || selected >= state->index->count) return 0;
    return &state->index->records[selected].link;
}

void MissionChoiceDrawMarkers(
    const MissionChoiceRenderState *state,
    const MissionChoiceRenderOperations *operations)
{
    const CampaignLink *const link = SelectedLink(state);
    if (link == 0) return;
    for (int32_t choice = 0; choice < link->choiceCount; ++choice) {
        const CampaignChoice *const item = &link->choices[choice];
        const int32_t x = item->x + state->originX;
        const int32_t y = item->y + state->originY;
        int32_t marker;
        if (operations->mouseInside(operations->userData, x, y,
                MissionChoiceSize, MissionChoiceSize) != 0) {
            marker = 1;
        } else {
            marker = (int32_t)state->selectedChoice - 1 == choice ? 2 : 0;
        }
        operations->drawSprite(operations->userData,
            state->markerImageBase + marker, x, y);
    }
}

void MissionChoiceDraw(
    MissionChoiceRenderState *state,
    const MissionChoiceRenderOperations *operations)
{
    const CampaignLink *const link = SelectedLink(state);
    if (link == 0) return;

    *state->panelX = state->originX;
    *state->panelY = state->originY;
    *state->viewX = (1024 - state->screenWidth) / 2;
    *state->viewY = (768 - state->screenHeight) / 2;
    *state->viewWidth = state->screenWidth;
    *state->viewHeight = state->screenHeight;
    operations->drawSprite(operations->userData,
        state->choiceBackgroundImage, 0, 0);
    operations->drawSprite(operations->userData,
        state->choiceLinkImageBase + link->backgroundId,
        *state->panelX, *state->panelY);
    operations->drawLanguage(operations->userData, 144, link->textId,
        *state->panelX + 20, *state->panelY + 410,
        state->largeFont, 0);
    int32_t textId = 0;
    if (state->selectedChoice != 0) {
        textId = link->choices[state->selectedChoice - 1].textId;
    }
    operations->drawLanguageMultiline(operations->userData, 144, textId,
        *state->panelX + 20, *state->panelY + 440, 560,
        state->blackFont, 0);
}
