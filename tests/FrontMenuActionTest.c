#include "ui/FrontMenuAction.h"

#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d\n", __LINE__); \
    return 1; } } while (0)

typedef struct TestOperations { int32_t calls[5]; } TestOperations;

static void Record(void *data, int32_t action)
{
    ++((TestOperations *)data)->calls[action];
}

static void OpenPlayer(void *data) { Record(data, 0); }
static void OpenSupport(void *data) { Record(data, 1); }
static void OpenMaps(void *data) { Record(data, 2); }
static void OpenScores(void *data) { Record(data, 3); }
static void RequestExit(void *data) { Record(data, 4); }

int main(void)
{
    GenericButtonInputState input = { 0 };
    uint8_t actionActive = 1, saveSelectionMode = 1, window = 0;
    uint32_t menuActionReset = 0, continuePending = 1;
    uint32_t campaignMode = 0, returnsToFrontMenu = 0;
    uint32_t mapCampaignMode = 7, mapMode = 9;
    FrontMenuActionState state = { 0 };
    TestOperations testOperations = { { 0 } };
    const FrontMenuActionOperations operations = {
        &testOperations, OpenPlayer, OpenSupport, OpenMaps,
        OpenScores, RequestExit
    };
    FrontMenuActionContext context = { &state, &operations };

    state.inputState = &input;
    state.actionActive = &actionActive;
    state.menuActionReset = &menuActionReset;
    state.continueCampaignPending = &continuePending;
    state.campaignFlowMode = &campaignMode;
    state.mapSelectionReturnsToFrontMenu = &returnsToFrontMenu;
    state.saveSelectionMode = &saveSelectionMode;
    state.mapSelectionCampaignMode = &mapCampaignMode;
    state.mapSelectionMode = &mapMode;
    state.currentWindowId = &window;

    input.selectedPrimaryParameter = 0;
    FrontMenuDispatchAction(&context);
    CHECK(testOperations.calls[0] == 1 && actionActive == 0 &&
        menuActionReset == 1 && continuePending == 0);
    input.selectedPrimaryParameter = 1;
    FrontMenuDispatchAction(&context);
    CHECK(testOperations.calls[1] == 1 && menuActionReset == 1);
    input.selectedPrimaryParameter = 2;
    FrontMenuDispatchAction(&context);
    CHECK(testOperations.calls[2] == 1 && campaignMode == 2 &&
        returnsToFrontMenu == 1 && saveSelectionMode == 0 &&
        continuePending == 0 && mapCampaignMode == 0 && mapMode == 3);
    input.selectedPrimaryParameter = 3;
    FrontMenuDispatchAction(&context);
    CHECK(testOperations.calls[3] == 1 && window == 0x53);
    input.selectedPrimaryParameter = 4;
    FrontMenuDispatchAction(&context);
    CHECK(testOperations.calls[4] == 1);
    return 0;
}
