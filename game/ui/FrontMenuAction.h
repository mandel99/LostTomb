#pragma once

#include "ui/GenericButtonInput.h"

#include <stdint.h>

typedef struct FrontMenuActionState {
    const GenericButtonInputState *inputState;
    uint8_t *actionActive;                          /* 0x00E38EA8 */
    uint32_t *menuActionReset;                     /* 0x005D2A2C */
    uint32_t *continueCampaignPending;             /* 0x00F53F78 */
    uint32_t *campaignFlowMode;                    /* 0x00E38EBC */
    uint32_t *mapSelectionReturnsToFrontMenu;   /* 0x00605A3C */
    uint8_t *saveSelectionMode;                    /* 0x00E38E60 */
    uint32_t *mapSelectionCampaignMode;           /* 0x00704DB0 */
    uint32_t *mapSelectionMode;                    /* 0x00704DAC */
    uint8_t *currentWindowId;                      /* 0x00E38DDA */
    void *const *window;                             /* 0x00E39140 */
    const char *openOperation;                      /* 0x005761D8 "open" */
    const char *supportWebsite;                     /* 0x0057BFB0 */
} FrontMenuActionState;

typedef struct FrontMenuActionOperations {
    void *userData;
    void (*openPlayerSelection)(void *userData);     /* 0x00516BB0 */
    int32_t (*showWindow)(void *userData, void *window, int32_t command); /* IAT 0x0056F178 */
    uintptr_t (*shellExecute)(void *userData, void *window, const char *operation, const char *filename, const char *parameters, const char *directory, int32_t show); /* IAT 0x0056F16C */
    void (*openCustomMapSelection)(void *userData); /* 0x0041F870 */
    void (*openHighScores)(void *userData);          /* 0x004C5920 */
    int32_t (*postMessage)(void *userData, void *window, uint32_t message, uintptr_t wparam, intptr_t lparam); /* IAT 0x0056F174 */
} FrontMenuActionOperations;

typedef struct FrontMenuActionContext {
    FrontMenuActionState *state;
    const FrontMenuActionOperations *operations;
} FrontMenuActionContext;

typedef struct FrontMenuExitState {
    uint8_t *mouseButtonBits;
    uint8_t *postCloseRequested;
    uint8_t *redrawRequest;
} FrontMenuExitState;

typedef struct FrontMenuExitOperations {
    void *userData;
    void (*stopVideo)(void *userData);
    const char *(*selectBodyText)(void *userData, int32_t group,
        int32_t entry);
    const char *(*selectTitleText)(void *userData, int32_t group,
        int32_t entry);
    int32_t (*showMessageBox)(void *userData, const char *title,
        const char *body, uint32_t type);
} FrontMenuExitOperations;

/* Dispatches the five native front-menu action IDs using typed game/platform
   operations supplied by the owning runtime. */
void FrontMenuDispatchAction(void *userData);

/* The native secondary callback performs no work. */
void FrontMenuIgnoreSecondaryAction(void *userData);

/* Native VK_ESCAPE branch used by front-menu action 4. */
void FrontMenuConfirmExit(FrontMenuExitState *state,
    const FrontMenuExitOperations *operations);
