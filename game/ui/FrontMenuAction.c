#include "ui/FrontMenuAction.h"
#include "ui/MenuModeIds.h"

#include <stddef.h>

enum {
    FrontMenuActionPlayerSelection = 0,
    FrontMenuActionSupport = 1,
    FrontMenuActionCustomMaps = 2,
    FrontMenuActionHighScores = 3,
    FrontMenuActionExit = 4,
    FrontMenuHighScoresWindow = 0x53
};

/* Complete typed logical owner of native callback 0x00417FF0. */
void FrontMenuDispatchAction(void *userData)
{
    FrontMenuActionContext *const context = userData;
    FrontMenuActionState *const state = context->state;
    const FrontMenuActionOperations *const operations =
        context->operations;
    const int32_t action = state->inputState->selectedPrimaryParameter;

    *state->actionActive = 0;
    *state->menuActionReset = 1;

    switch (action) {
    case FrontMenuActionPlayerSelection:
        operations->openPlayerSelection(operations->userData);
        *state->continueCampaignPending = 0;
        break;

    case FrontMenuActionSupport:
        /* SW_MINIMIZE, then the support site with SW_SHOW. */
        (void)operations->showWindow(operations->userData, *state->window, 6);
        (void)operations->shellExecute(operations->userData, *state->window,
            state->openOperation, state->supportWebsite, NULL, NULL, 5);
        break;

    case FrontMenuActionCustomMaps:
        *state->campaignFlowMode = 2;
        *state->mapSelectionReturnsToFrontMenu = 1;
        *state->saveSelectionMode = 0;
        *state->continueCampaignPending = 0;
        *state->mapSelectionCampaignMode = MapSelectionListCustomMaps;
        *state->mapSelectionMode = 3;
        operations->openCustomMapSelection(operations->userData);
        break;

    case FrontMenuActionHighScores:
        operations->openHighScores(operations->userData);
        *state->currentWindowId = FrontMenuHighScoresWindow;
        break;

    case FrontMenuActionExit:
        /* WM_KEYDOWN with VK_ESCAPE. */
        (void)operations->postMessage(operations->userData, *state->window,
            0x100u, 0x1bu, 0);
        break;

    default:
        break;
    }
}

void FrontMenuIgnoreSecondaryAction(void *userData)
{
    (void)userData;
}

void FrontMenuConfirmExit(FrontMenuExitState *state,
    const FrontMenuExitOperations *operations)
{
    const char *body;
    const char *title;
    int32_t result;

    operations->stopVideo(operations->userData);
    body = operations->selectBodyText(operations->userData, 5, 0);
    title = operations->selectTitleText(operations->userData, 5, 1);
    result = operations->showMessageBox(operations->userData,
        title, body, 4);
    *state->mouseButtonBits = 0;
    if (result == 6) {
        *state->postCloseRequested = 1;
        *state->redrawRequest = 1;
    }
}
