#include "ui/FamilyOptions.h"
#include "ui/WindowIds.h"

void FamilyResumeAction(FamilyOptionsState *state)
{
    state->stopMenuSound(state->userData);
    if (state->savedGameAvailable != 0u) {
        state->selectedFamily = 0;
        state->gameLoaded = 0;
        state->loadSavedFamily(state->userData);
        state->currentScreen = 1;
    } else {
        state->transientA = 0;
        state->transientB = 0;
        state->missionSelectionPending = 0;
        state->currentScreen = 0x17;
    }
    state->redrawRequested = 1;
}

void FamilyCustomMissionsAction(FamilyOptionsState *state)
{
    if (state->campaignAvailable == 0u) return;
    if (state->campaignHasEntries(state->userData) == 0u) {
        const char *first = state->selectText(state->userData, 5, 0x8d);
        const char *second = state->selectText(state->userData, 5, 0x8e);
        if (state->runTextDialog(state->userData, first, second, 4) == 7)
            return;
    }
    if (state->campaignResumeMode != 0u) {
        state->currentScreen = 0x17;
        state->missionSelectionPending = 1;
    } else {
        state->selectedFamily = 0;
        state->gameLoaded = 0;
        state->mapSelectionMode = 2;
        state->mapSelectionSource = 1;
        state->showMapSelection(state->userData);
    }
    state->redrawRequested = 1;
}

void FamilyEditorAction(FamilyOptionsState *state)
{
    if (state->editorAvailable == 0u) return;
    state->selectedFamily = 0;
    state->gameLoaded = 0;
    state->prepareEditorMapName(state->userData);
    state->editorNextWindow = WindowMainMenu;
}

void FamilyEditMapAction(FamilyOptionsState *state)
{
    state->editorMode = 2;
    state->selectedFamily = 0;
    state->gameLoaded = 0;
    state->mapSelectionSource = 0;
    state->mapSelectionMode = 3;
    state->showMapSelection(state->userData);
}
