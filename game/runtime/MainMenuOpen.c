#include "ui/MainMenuOpen.h"

#include <stdio.h>

enum {
    NativeMenuWindowId = 0x30,
    NativeFileListSearchMode = 0,
    MenuSavePatternBytes = 260
};

void MainMenuWindowShow(const MainMenuOpenContext *context)
{
    MainMenuWindowState *state = context->state;
    const MainMenuOpenOperations *operations = context->operations;
    state->campaignPeriodOpen = CampaignAnyPeriodOpen(
        context->campaignIndex);
    state->menuActive = 1;
    state->saveDirectoryHasFiles = 0;
    state->selectedSaveAvailable = 0;

    if (context->selectedSaveFilename[0] != '\0') {
        ReadOnlyFile *file = operations->openFile(
            operations->userData, context->selectedSaveFilename, "rb");
        if (file != NULL) {
            (void)operations->closeFile(operations->userData, file);
            state->selectedSaveAvailable = 1;
        }
    }

    char savePattern[MenuSavePatternBytes];
    (void)snprintf(savePattern, sizeof(savePattern), "save\\%s\\*.sav",
        context->saveDirectory);
    if (operations->countMatchingFiles(operations->userData, savePattern,
            NativeFileListSearchMode) > 0) {
        state->saveDirectoryHasFiles = 1;
    }

    state->activeWindow = NativeMenuWindowId;
    state->redrawRequested = 1;
}
