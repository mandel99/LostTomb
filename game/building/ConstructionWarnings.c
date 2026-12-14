#include "building/ConstructionWarnings.h"
#include "commerce/ResourceIds.h"
#include "map/TerrainFlags.h"

typedef struct WarningRule {
    int32_t tool, industryInput, storedProduct, storedInput;
    int32_t producedInput, importedInput;
    int32_t missingMessage, producerMessage;
    int32_t importDisabledMessage, noRouteMessage;
} WarningRule;

static void CheckWarning(ConstructionWarningState *state,
    int32_t tool, const WarningRule *rule)
{
    int16_t trade;
    if (state->editorActive == 1u || tool != rule->tool ||
        state->industryActive[rule->industryInput] > 0) return;
    if (state->stored[rule->storedProduct] > 0 ||
        (rule->storedInput != ResourceNone &&
         state->stored[rule->storedInput] > 0)) return;
    state->showWarning(state->userData, rule->missingMessage, 0, 0);
    if (state->canProduce(state->userData, rule->producedInput) != 0) {
        state->showWarning(state->userData, rule->producerMessage, 0, 0);
        return;
    }
    if (state->canImport(state->userData, rule->importedInput) != 0) {
        trade = state->tradeStatus[rule->importedInput];
        if (trade == 1 || trade == 3) return;
        state->showWarning(state->userData,
            rule->importDisabledMessage, 0, 0);
        return;
    }
    state->showWarning(state->userData, rule->noRouteMessage, 0, 0);
}

/* Complete C translation of Pharaoh.exe 0x004E2D30. */
void WarningWorkers(
    ConstructionWarningState *state, int32_t tool)
{
    if (state->editorActive != 1u && tool != 0x5c &&
        state->warningShown == 0 &&
        state->buildingRequiredWorkers[tool] > 0 &&
        state->workersUnemployed > 9) {
        state->showWarning(state->userData, 0x11, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2D80. */
void WarningUnemployment(ConstructionWarningState *state)
{
    if (state->editorActive != 1u &&
        (state->scenarioMode != 0 || state->missionId != 0) &&
        state->population > 299 && state->unemploymentPercentage > 10) {
        state->showWarning(state->userData, 0x5c, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2DD0. */
void WarningLaborNeed(ConstructionWarningState *state)
{
    if (state->editorActive != 1u && state->population > 299 &&
        state->laborAvailable <= state->laborNeeded / 2) {
        state->showWarning(state->userData, 0x5d, 0, 0);
    }
}

static void CheckMissingBuilding(ConstructionWarningState *state,
    int32_t tool, int32_t requiredTool, int32_t count, int32_t message)
{
    if (state->editorActive != 1u && state->warningShown == 0 &&
        tool == requiredTool && count < 1) {
        state->showWarning(state->userData, message, 0, 0);
    }
}

/* Complete C translations of Pharaoh.exe 0x004E3100, 0x004E3140,
 * 0x004E3180, 0x004E31C0, 0x004E3200 and 0x004E3240. */
void WarningGranary(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, 0x47, state->granaryCount, 0x13);
}

void WarningBooth(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, 0x1f, state->boothCount, 0x2c);
}

void WarningBandstand(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, 0x1e, state->bandstandCount, 0x2d);
}

void WarningPavilion(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, 0x21, state->pavilionCount, 0x2e);
}

void WarningFort(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive != 1u && state->warningShown == 0 &&
        (tool == 0x28 || tool == 0x2c || tool == 0x2d) &&
        state->fortCount < 1) {
        state->showWarning(state->userData, 0x2a, 0, 0);
    }
}

void WarningRecruiter(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, 0x5f, state->recruiterCount, 0x2b);
}

/* Complete C translation of Pharaoh.exe 0x004E32E0. */
void WarningWell(ConstructionWarningState *state,
    int32_t tool, int32_t x, int32_t y)
{
    const int32_t tile = state->mapOrigin + y * 228 + x;
    if (state->editorActive != 1u && state->warningShown == 0 &&
        tool == 0x5c && (state->terrain[tile] & TerrainFlagGroundwater) == 0) {
        state->showWarning(state->userData, 0x26, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4E10. */
void WarningSandstone(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive == 1u ||
        (tool != 0xd5 && tool != 0xde) ||
        state->industryActive[30] > 0 || state->stored[30] > 0) return;
    state->showWarning(state->userData, 0xa4, 0, 0);
    if (state->canProduce(state->userData, 30) != 0) {
        state->showWarning(state->userData, 0xa5, 0, 0);
    } else if (state->canImport(state->userData, 30) == 0) {
        state->showWarning(state->userData, 0x1f, 0, 0);
    } else if (state->tradeStatus[30] != 1 &&
               state->tradeStatus[30] != 3) {
        state->showWarning(state->userData, 0x20, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4ED0. */
void WarningPtolemaic(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive == 1u ||
        (tool != 0xe4 && tool != 0xe3 && tool != 0xe1)) return;
    if (state->stored[35] == 0) {
        state->showWarning(state->userData, 0xf2, 0, 0);
        if (state->canImport(state->userData, 35) == 0) {
            state->showWarning(state->userData, 0x1f, 0, 0);
        } else if (state->tradeStatus[35] != 1 &&
                   state->tradeStatus[35] != 3) {
            state->showWarning(state->userData, 0x20, 0, 0);
        }
    }
    if (tool == 0xe1) {
        if (state->industryActive[29] != 0 || state->stored[29] != 0) return;
        state->showWarning(state->userData, 0xf1, 0, 0);
        if (state->canImport(state->userData, 29) != 0) {
            if (state->tradeStatus[29] != 1 &&
                state->tradeStatus[29] != 3) {
                state->showWarning(state->userData, 0x20, 0, 0);
            }
            return;
        }
    } else {
        if (tool != 0xe3) return;
        if (state->industryActive[26] != 0 || state->stored[26] != 0) return;
        state->showWarning(state->userData, 0xf8, 0, 0);
        if (state->canImport(state->userData, 26) != 0) {
            if (state->tradeStatus[26] != 1 &&
                state->tradeStatus[26] != 3) {
                state->showWarning(state->userData, 0x20, 0, 0);
            }
            return;
        }
    }
    state->showWarning(state->userData, 0x1f, 0, 0);
}

#define WARNING_FUNCTION(name, ...) \
    void Warning##name(ConstructionWarningState *state, \
        int32_t tool) { static const WarningRule rule = { __VA_ARGS__ }; \
        CheckWarning(state, tool, &rule); }

/* Complete C translations of Pharaoh.exe 0x004E33A0, 0x004E3460,
 * 0x004E3520, 0x004E35E0, 0x004E36A0, 0x004E39D0, 0x004E3CF0 and
 * 0x004E4490 respectively. */
WARNING_FUNCTION(Brewery, 0x6e, 14, 15, 14, 14, 14, 0x1b, 0x22, 0x20, 0x1f)
WARNING_FUNCTION(Weaver, 0x6f, 16, 17, 16, 16, 16, 0x1c, 0x23, 0x20, 0x1f)
WARNING_FUNCTION(Jeweler, 0x71, 18, 19, 18, 18, 18, 0x1e, 0x25, 0x20, 0x1f)
WARNING_FUNCTION(Potter, 0x72, 11, 13, 11, 11, 11, 0x1d, 0x24, 0x20, 0x1f)
WARNING_FUNCTION(Papyrus, 0xcb, 22, 23, 22, 22, 22, 0x50, 0x51, 0x20, 0x1f)
WARNING_FUNCTION(Paint, 0xe9, 32, 33, 32, 32, 32, 0x105, 0x106, 0x107, 0x108)
WARNING_FUNCTION(Cattle, 0xc2, 1, 9, ResourceNone, 1, 9, 0x52, 0x53, 0x20, 0x1f)
WARNING_FUNCTION(Carpenters, 0xb1, 20, 20, ResourceNone, 20, 20, 0x8f, 0x90, 0x20, 0x1f)

#undef WARNING_FUNCTION
