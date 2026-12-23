#include "building/ConstructionWarnings.h"
#include "commerce/ResourceIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "commerce/TradeIds.h"
#include "ui/WarningIds.h"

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
    if (state->editorActive != 1u && tool != Well &&
        state->warningShown == 0 &&
        state->buildingRequiredWorkers[tool] > 0 &&
        state->workersUnemployed > 9) {
        state->showWarning(state->userData, WarningCityNeedsMoreWorkers, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2D80. */
void WarningUnemployment(ConstructionWarningState *state)
{
    if (state->editorActive != 1u &&
        (state->scenarioMode != 0 || state->missionId != 0) &&
        state->population > 299 && state->unemploymentPercentage > 10) {
        state->showWarning(state->userData, WarningTooFewJobsForPopulation, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E2DD0. */
void WarningLaborNeed(ConstructionWarningState *state)
{
    if (state->editorActive != 1u && state->population > 299 &&
        state->laborAvailable <= state->laborNeeded / 2) {
        state->showWarning(state->userData, WarningFoodLevelsLow, 0, 0);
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
    CheckMissingBuilding(state, tool, Granary, state->granaryCount, WarningBuildBazaarsDistributeFood);
}

void WarningBooth(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, Booth, state->boothCount, WarningBuildJugglingSchool);
}

void WarningBandstand(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, Bandstand, state->bandstandCount, WarningBuildConservatory);
}

void WarningPavilion(ConstructionWarningState *state,
    int32_t tool)
{
    CheckMissingBuilding(state, tool, Pavilion, state->pavilionCount, WarningBuildDanceSchool);
}

void WarningFort(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive != 1u && state->warningShown == 0 &&
        (tool == FortCharioteers || tool == FortArchers || tool == FortInfantry) &&
        state->fortCount < 1) {
        state->showWarning(state->userData, WarningNeedsWorkingRecruiterConscriptSoldiers, 0, 0);
    }
}

void WarningRecruiter(ConstructionWarningState *state,
    int32_t tool)
{
    /* 0x004E3240 tests the weapons stock, not a recruiter count. */
    CheckMissingBuilding(state, tool, Recruiter, state->weaponsStored, WarningSoldiersNeedSuppliesWeapons);
}

/* Complete C translation of Pharaoh.exe 0x004E32E0. */
void WarningWell(ConstructionWarningState *state,
    int32_t tool, int32_t x, int32_t y)
{
    const int32_t tile = state->mapOrigin + y * 228 + x;
    if (state->editorActive != 1u && state->warningShown == 0 &&
        tool == Well && (state->terrain[tile] & TerrainFlagGroundwater) == 0) {
        state->showWarning(state->userData, WarningNeedsAccessFullWaterLiftOperate, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4E10. */
void WarningSandstone(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive == 1u ||
        (tool != SunTemple && tool != Mausoleum) ||
        state->industryActive[30] > 0 || state->stored[30] > 0) return;
    state->showWarning(state->userData, WarningMonumentNeedsSandstone, 0, 0);
    if (state->canProduce(state->userData, Sandstone) != 0) {
        state->showWarning(state->userData, WarningBuildSandstoneQuarry, 0, 0);
    } else if (state->canImport(state->userData, Sandstone) == 0) {
        state->showWarning(state->userData, WarningSetUpTradeRouteImport, 0, 0);
    } else if (state->tradeStatus[30] != 1 &&
               state->tradeStatus[30] != TradeStatusImportAsNeeded) {
        state->showWarning(state->userData, WarningInstructOverseerCommerceImport, 0, 0);
    }
}

/* Complete C translation of Pharaoh.exe 0x004E4ED0. */
void WarningPtolemaic(ConstructionWarningState *state,
    int32_t tool)
{
    if (state->editorActive == 1u ||
        (tool != Lighthouse && tool != Caesareum && tool != AlexandriaLibrary)) return;
    if (state->stored[35] == 0) {
        state->showWarning(state->userData, WarningMonumentNeedsMarble, 0, 0);
        if (state->canImport(state->userData, Marble) == 0) {
            state->showWarning(state->userData, WarningSetUpTradeRouteImport, 0, 0);
        } else if (state->tradeStatus[35] != 1 &&
                   state->tradeStatus[35] != TradeStatusImportAsNeeded) {
            state->showWarning(state->userData, WarningInstructOverseerCommerceImport, 0, 0);
        }
    }
    if (tool == AlexandriaLibrary) {
        if (state->industryActive[29] != 0 || state->stored[29] != 0) return;
        state->showWarning(state->userData, WarningMonumentNeedsCopper, 0, 0);
        if (state->canImport(state->userData, Copper) != 0) {
            if (state->tradeStatus[29] != 1 &&
                state->tradeStatus[29] != TradeStatusImportAsNeeded) {
                state->showWarning(state->userData, WarningInstructOverseerCommerceImport, 0, 0);
            }
            return;
        }
    } else {
        if (tool != Caesareum) return;
        if (state->industryActive[26] != 0 || state->stored[26] != 0) return;
        state->showWarning(state->userData, WarningMonumentNeedsGranite, 0, 0);
        if (state->canImport(state->userData, Granite) != 0) {
            if (state->tradeStatus[26] != 1 &&
                state->tradeStatus[26] != TradeStatusImportAsNeeded) {
                state->showWarning(state->userData, WarningInstructOverseerCommerceImport, 0, 0);
            }
            return;
        }
    }
    state->showWarning(state->userData, WarningSetUpTradeRouteImport, 0, 0);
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
