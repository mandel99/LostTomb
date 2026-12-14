#pragma once

#include "walker/RecordQueries.h"

#include <stdint.h>

enum {
    TraderResourceCount = 36,
    TraderRecordCount = 100
};

typedef struct TradePrice {
    int32_t buyPrice;
    int32_t sellPrice;
} TradePrice;

typedef struct TraderRecord {
    int32_t boughtCount;
    int32_t soldCount;
    uint8_t boughtResources[TraderResourceCount];
    uint8_t soldResources[TraderResourceCount];
    int32_t boughtValue;
    int32_t soldValue;
} TraderRecord;

void TraderRecordSoldResource(TraderRecord *records,
    const TradePrice *prices, const WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t resource);
void TraderRecordBoughtResource(TraderRecord *records,
    const TradePrice *prices, const WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t resource);
void TraderCreate(
    TraderRecord records[TraderRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId, int32_t *nextIndex);
