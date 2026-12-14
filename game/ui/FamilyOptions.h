#pragma once

#include <stdint.h>

typedef struct FamilyOptionsState {
    uint8_t savedGameAvailable;
    uint8_t campaignAvailable;
    uint8_t campaignResumeMode;
    uint8_t editorAvailable;
    uint8_t currentScreen;
    uint8_t redrawRequested;
    uint8_t gameLoaded;
    uint32_t selectedFamily;
    uint32_t missionSelectionPending;
    uint32_t mapSelectionMode;
    uint32_t mapSelectionSource;
    uint32_t editorNextWindow;
    uint32_t editorMode;
    uint32_t transientA;
    uint32_t transientB;
    void (*stopMenuSound)(void *userData);
    void (*loadSavedFamily)(void *userData);
    uint8_t (*campaignHasEntries)(void *userData);
    const char *(*selectText)(void *userData, int32_t group,
        int32_t index);
    int32_t (*runTextDialog)(void *userData, const char *first,
        const char *second, int32_t mode);
    void (*showMapSelection)(void *userData);
    void (*prepareEditorMapName)(void *userData);
    void *userData;
} FamilyOptionsState;

void FamilyResumeAction(FamilyOptionsState *state);
void FamilyCustomMissionsAction(FamilyOptionsState *state);
void FamilyEditorAction(FamilyOptionsState *state);
void FamilyEditMapAction(FamilyOptionsState *state);
