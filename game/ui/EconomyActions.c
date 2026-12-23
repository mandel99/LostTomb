#include "ui/EconomyActions.h"
#include "commerce/TradeIds.h"
#include "scenario/PlayerRecord.h"

/* Complete hot-C translation of native callback 0x0040C670. */
void EconomyToggleResourceStep(EconomyState *state)
{
    int32_t *step = &state->players[state->currentPlayer].resourceSettingsStep;
    if (*step == 1) *step = 16;
    else if (*step == 16) *step = 1;
    state->redrawRequested = 1;
}

#include <limits.h>

/* The native indexes tradeState as WORDs across the native player array
   (CityRecord stride); the index keeps its high bits in EAX. */
#define PlayerRecordWords ((uint32_t)(sizeof(CityRecord) / sizeof(uint16_t)))

uint32_t EconomyValidateTradeMode(EconomyState *state,
    uint32_t resource)
{
    uint32_t eax = state->currentPlayer;
    uint32_t index = eax * PlayerRecordWords + resource;
    uint32_t result;
    uint16_t mode = state->players[eax].tradeState[resource];
    if (mode == TradeStatusImport || mode == TradeStatusImportAsNeeded) {
        /* 0x005599E9: import modes call 0x00443950. */
        result = state->canImport(state->userData, (int32_t)resource);
        if (result == 0u) {
            eax = state->currentPlayer;
            state->players[eax].tradeState[resource] = (uint16_t)result;
            return (result & 0xffffff00u) | 1u;
        }
        eax = state->currentPlayer;
    }
    index = eax * PlayerRecordWords + resource;
    eax = (index & 0xffff0000u) |
        state->players[eax].tradeState[resource];
    mode = (uint16_t)eax;
    if (mode == TradeStatusExport || mode == TradeStatusExportSurplus) {
        /* 0x00559A31: export modes call 0x00443B20. */
        eax = state->canExport(state->userData, (int32_t)resource);
        if (eax == 0u) {
            const uint32_t player = state->currentPlayer;
            index = player * PlayerRecordWords + resource;
            state->players[player].tradeState[resource] = 0;
            return (index & 0xffffff00u) | 1u;
        }
    }
    return eax & 0xffffff00u;
}

void EconomyTradeFilter(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    state->redrawRequested = 1;
    player->tradeFilter = player->tradeFilter == 0u;
}

void EconomyTradeBack(EconomyState *state)
{
    state->enterTradeParent(state->userData);
    state->redrawRequested = 1;
}

void EconomyTradeSelect(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    const uint32_t index = player->tradeFirst + state->buttonParameter;
    const uint32_t resource = state->tradeResources[index];
    state->selectedTradeResource = resource;
    (void)EconomyValidateTradeMode(state, resource);
    state->currentScreen = 40;
    state->redrawRequested = 1;
}

void EconomyTradeDirection(EconomyState *state)
{
    static const uint32_t next[6][2] = {
        {2, 5}, {4, 3}, {0, 4}, {5, 1}, {1, 2}, {3, 0}
    };
    if (state->tradeDirection <= 5u && state->buttonParameter <= 1u)
        state->tradeDirection = next[state->tradeDirection]
            [state->buttonParameter];
    state->selectionMarker = UINT_MAX;
    state->redrawRequested = 1;
}

void EconomyTaxRate(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    if (state->buttonParameter == 1u)
        player->taxRate = (int32_t)((uint32_t)player->taxRate - 1u);
    else if (state->buttonParameter == 0u)
        player->taxRate = (int32_t)((uint32_t)player->taxRate + 1u);
    if (player->taxRate < 0) player->taxRate = 0;
    else if (player->taxRate > 25) player->taxRate = 25;
    state->refreshTaxProjection(state->userData);
    state->refreshFinanceTotals(state->userData);
    state->refreshFinanceAllowance(state->userData);
    state->redrawRequested = 1;
}

void EconomyTradeHelp(EconomyState *state)
{
    state->showMessage(state->userData, 46, 1, 0);
    state->redrawRequested = 1;
}

void EconomyTradeLimit(EconomyState *state)
{
    uint32_t player = state->currentPlayer;
    uint32_t resource = state->selectedTradeResource;
    uint16_t *field = &state->players[player].tradeLimit[resource];
    int32_t price;
    if (state->buttonParameter == 1u) --*field;
    else if (state->buttonParameter == 0u) ++*field;
    price = (int32_t)(int16_t)*field * 100;
    price = state->clampTradeLimit(state->userData, resource, price);
    player = state->currentPlayer;
    price /= 100;
    resource = state->selectedTradeResource;
    state->players[player].tradeLimit[resource] = (uint16_t)price;
}

void EconomyDonate(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    player->donatedTotal = (int32_t)((uint32_t)player->donatedTotal +
        (uint32_t)player->donationAmount);
    player->financeTotal = (int32_t)((uint32_t)player->financeTotal +
        (uint32_t)player->donationAmount);
    player->treasury = (int32_t)((uint32_t)player->treasury -
        (uint32_t)player->donationAmount);
    state->refreshFinanceTotals(state->userData);
    state->refreshFinanceAllowance(state->userData);
    state->currentScreen = 7;
    state->redrawRequested = 1;
}

void EconomyDonationAmount(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    switch (state->buttonParameter) {
    case 0: player->donationAmount = 0; break;
    case 1: player->donationAmount = 500; break;
    case 2: player->donationAmount = 2000; break;
    case 3: player->donationAmount = 5000; break;
    case 4: player->donationAmount = 1000000; break;
    default: break;
    }
    if (player->donationAmount > player->treasury)
        player->donationAmount = player->treasury;
    if (player->donationAmount < 0) player->donationAmount = 0;
    state->redrawRequested = 1;
}

void EconomyResourceAmountUp(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    const uint32_t resource = player->selectedResource;
    const uint32_t amount = player->selectedAmount + 1u;
    int32_t maximum = state->resourceCeiling[resource] -
        state->resourceFloor[resource];
    player->selectedAmount = amount;
    if (player->stock[resource] / 100 < maximum)
        maximum = player->stock[resource] / 100;
    player->selectedAmount = (int32_t)amount < maximum ?
        amount : (uint32_t)maximum;
    state->redrawRequested = 1;
}

void EconomyResourceAmountDown(EconomyState *state)
{
    EconomyPlayer *player = &state->players[state->currentPlayer];
    if (state->amountDownEnabled != 0u &&
        (int32_t)player->selectedAmount > 0) {
        --player->selectedAmount;
    }
    state->redrawRequested = 1;
}

