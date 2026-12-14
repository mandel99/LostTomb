#include "commerce/TraderRecords.h"
#include "core/MemoryFill.h"

#include <stddef.h>

_Static_assert(sizeof(TradePrice) == 8,
    "native trade-price record layout");
_Static_assert(sizeof(TraderRecord) == 88 &&
    offsetof(TraderRecord, boughtResources) == 8 &&
    offsetof(TraderRecord, soldResources) == 44 &&
    offsetof(TraderRecord, boughtValue) == 80 &&
    offsetof(TraderRecord, soldValue) == 84,
    "native trader record layout");

/* Complete one-callee C translation of Pharaoh.exe 0x00444B30. */
void TraderCreate(
    TraderRecord records[TraderRecordCount],
    WalkerQueryRecord walkers[WalkerRecordCount],
    int32_t walkerId, int32_t *nextIndex)
{
    const int32_t index = *nextIndex;
    walkers[walkerId].traderRecordId = (uint8_t)index;
    MemoryFillBytes((uint32_t *)(void *)&records[index],
        sizeof(records[index]), 0);
    ++*nextIndex;
    if (*nextIndex > 99) *nextIndex = 0;
}

/* Complete C translation of Pharaoh.exe 0x00444B80. */
void TraderRecordSoldResource(TraderRecord *records,
    const TradePrice *prices, const WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t resource)
{
    TraderRecord *record = &records[walkers[walkerId].traderRecordId];
    ++record->soldCount;
    ++record->soldResources[resource];
    record->soldValue += prices[resource].sellPrice;
}

/* Complete C translation of Pharaoh.exe 0x00444BD0. */
void TraderRecordBoughtResource(TraderRecord *records,
    const TradePrice *prices, const WalkerQueryRecord *walkers,
    int32_t walkerId, int32_t resource)
{
    TraderRecord *record = &records[walkers[walkerId].traderRecordId];
    ++record->boughtCount;
    ++record->boughtResources[resource];
    record->boughtValue += prices[resource].buyPrice;
}
