#pragma once

#include <stdint.h>

enum { EconomyResourceCapacity = 64 };

typedef struct EconomyPlayer {
    int32_t taxRate;
    uint8_t tradeFilter;
    uint16_t tradeState[EconomyResourceCapacity];
    uint16_t tradeLimit[EconomyResourceCapacity];
    uint32_t tradeFirst;
    int32_t treasury;
    int32_t donationAmount;
    int32_t donatedTotal;
    int32_t financeTotal;
    uint32_t selectedResource;
    uint32_t selectedAmount;
    int32_t stock[EconomyResourceCapacity];
    int32_t resourceSettingsStep;
} EconomyPlayer;

typedef struct EconomyState {
    EconomyPlayer *players;
    uint32_t currentPlayer;
    uint32_t buttonParameter;
    uint32_t selectedTradeResource;
    uint32_t tradeDirection;
    uint32_t selectionMarker;
    uint8_t currentScreen;
    uint8_t redrawRequested;
    uint8_t amountDownEnabled;
    const uint32_t *tradeResources;
    const int32_t *resourceFloor;
    const int32_t *resourceCeiling;
    uint32_t (*canExport)(void *userData, int32_t resource);
    uint32_t (*canImport)(void *userData, int32_t resource);
    int32_t (*clampTradeLimit)(void *userData, uint32_t resource,
        int32_t value);
    void (*enterTradeParent)(void *userData);
    void (*refreshTaxProjection)(void *userData);
    void (*refreshFinanceTotals)(void *userData);
    void (*refreshFinanceAllowance)(void *userData);
    void (*showMessage)(void *userData, int32_t message, int32_t value,
        uint8_t templated);
    void *userData;
} EconomyState;

uint32_t EconomyValidateTradeMode(EconomyState *state,
    uint32_t resource);
void EconomyTradeFilter(EconomyState *state);
void EconomyToggleResourceStep(EconomyState *state);
void EconomyTradeBack(EconomyState *state);
void EconomyTradeSelect(EconomyState *state);
void EconomyTradeDirection(EconomyState *state);
void EconomyTaxRate(EconomyState *state);
void EconomyTradeHelp(EconomyState *state);
void EconomyTradeLimit(EconomyState *state);
void EconomyDonate(EconomyState *state);
void EconomyDonationAmount(EconomyState *state);
void EconomyResourceAmountUp(EconomyState *state);
void EconomyResourceAmountDown(EconomyState *state);
int32_t CityResourceCapAmount(uint32_t resource, int32_t value);
