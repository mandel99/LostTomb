#include "ui/MainMenuOpen.h"
#include "ui/MenuModeIds.h"

enum {
    MainMenuActionContinue = 0,
    MainMenuActionCampaign = 1,
    MainMenuActionLoadSave = 2,
    MainMenuActionCustomMaps = 3,
    MainMenuActionChangePlayer = 4,
    MainMenuWindowCampaign = 0x17,
    MainMenuWindowPlayerSelection = 0x2f,
    MainMenuWindowMain = 0x30,
    MainMenuWindowMapSelection = 0x3d,
    MainMenuWindowGameplay = 1
};

/* Complete typed logical owner of Pharaoh.exe 0x004CB800. */
void MainMenuRunContinue(
    const MainMenuActionContext *context)
{
    MainMenuActionState *const state = context->state;
    const MainMenuActionOperations *const operations =
        context->operations;
    operations->stopSound(operations->userData);
    if (state->windowState->selectedSaveAvailable != 0) {
        *state->selectionFlag605a3c = 0;
        *state->selectionFlag6de515 = 0;
        operations->loadSelectedSave(operations->userData,
            context->selectedSavePath);
        *state->currentWindowId = MainMenuWindowGameplay;
    } else {
        *state->mainMenuField7027ac = 0;
        *state->mainMenuField7027b0 = 0;
        *state->campaignMode6fdc98 = CampaignMenuFamily;
        *state->currentWindowId = MainMenuWindowCampaign;
    }
    *state->redrawRequested = 1;
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB860. */
void MainMenuRunCampaign(
    const MainMenuActionContext *context)
{
    MainMenuActionState *const state = context->state;
    const MainMenuActionOperations *const operations =
        context->operations;
    if (state->windowState->menuActive == 0) return;
    if (operations->hasCampaignHistory(operations->userData) == 0 &&
        operations->confirmCampaignRestart(operations->userData) == 7)
        return;
    if (state->windowState->campaignPeriodOpen != 0) {
        *state->currentWindowId = MainMenuWindowCampaign;
        *state->campaignMode6fdc98 = CampaignMenuExploreHistory;
    } else {
        *state->selectionFlag605a3c = 0;
        *state->selectionFlag6de515 = 0;
        *state->mapMode704dac = 2;
        *state->mapChanged704db0 = 1;
        /* The map selection opener switches to its window itself. */
        operations->openMapSelection(operations->userData);
    }
    *state->redrawRequested = 1;
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB910. */
void MainMenuRunLoadSave(
    const MainMenuActionContext *context)
{
    MainMenuActionState *const state = context->state;
    const MainMenuActionOperations *const operations =
        context->operations;
    if (state->windowState->saveDirectoryHasFiles != 0) {
        *state->selectionFlag605a3c = 0;
        *state->selectionFlag6de515 = 0;
        operations->openSavedGameDialog(operations->userData);
        *state->loadDialogReturnWindow = MainMenuWindowMain;
    }
}

/* Complete typed logical owner of Pharaoh.exe 0x004CB940. */
void MainMenuRunCustomMaps(
    const MainMenuActionContext *context)
{
    MainMenuActionState *const state = context->state;
    const MainMenuActionOperations *const operations =
        context->operations;
    *state->campaignModeE38ebc = 2;
    *state->selectionFlag605a3c = 0;
    *state->selectionFlag6de515 = 0;
    *state->mapChanged704db0 = 0;
    *state->mapMode704dac = 3;
    /* Tail call: the opener selects its window and requests the redraw. */
    operations->openMapSelection(operations->userData);
}

void MainMenuDispatchAction(
    const MainMenuActionContext *context, int32_t action)
{
    MainMenuActionState *const state = context->state;
    const MainMenuActionOperations *const operations =
        context->operations;

    switch (action) {
    case MainMenuActionContinue:
        MainMenuRunContinue(context);
        break;
    case MainMenuActionCampaign:
        MainMenuRunCampaign(context);
        break;
    case MainMenuActionLoadSave:
        MainMenuRunLoadSave(context);
        break;
    case MainMenuActionCustomMaps:
        MainMenuRunCustomMaps(context);
        break;

    case MainMenuActionChangePlayer:
        operations->openPlayerSelection(operations->userData);
        *state->currentWindowId = MainMenuWindowPlayerSelection;
        *state->redrawRequested = 1;
        break;

    default:
        break;
    }
}
