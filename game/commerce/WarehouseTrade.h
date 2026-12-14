#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "commerce/StorageWithdraw.h"
#include "commerce/TraderRecords.h"
#include "map/RoadAccess.h"
#include "scenario/TutorialComplete.h"
#include "ui/CityUndoLive.h"
#include "ui/WalkerPhraseLive.h"
#include "scenario/PlayerRecord.h"

enum {
    WarehouseResourceCount = 36,
    WarehouseYard = 0x48,
    WarehouseRoom = 0x49,
    WarehouseYardUpgraded = 0xc1
};



typedef struct WarehouseTradeContext {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highestBuildingId; /* 0x0078D790 */
    CityRecord *cities; /* 0x00EA1870 */
    const uint32_t *currentPlayer;
    const TradePrice *prices;
    RoadAccessContext *roadAccess;
    const TutorialCompletionContext *tutorial;
    /* Per-player storage pointers are bound by the caller before each withdraw. */
    StorageWithdrawContext *withdraw;
    const WalkerPhraseContext *tradeRules;
    const CityUndoStorageContext *deliver;
} WarehouseTradeContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void WarehouseUpdateStock(WarehouseTradeContext *context);      /* 0x0045AAA0 */
void WarehouseRebuildStock(
    WarehouseTradeContext *context, int32_t player);                       /* 0x0045AAE0 */
int32_t StorageTradeExport(WarehouseTradeContext *context,
    int32_t player, int32_t buildingId, int32_t trader);                         /* 0x0045D010 */
int32_t StorageTradeImport(WarehouseTradeContext *context,
    int32_t player, int32_t buildingId, int32_t trader);                         /* 0x0045D370 */
