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

enum {
    WarehouseResourceCount = 36,
    WarehouseYard = 0x48,
    WarehouseRoom = 0x49,
    WarehouseYardUpgraded = 0xc1
};

/* Typed view of the native 0x49D8-byte city bank fields used here. */
typedef struct WarehouseCity {
    uint8_t reserved0000[2];
    uint8_t inUse;
    uint8_t reserved0003[9];
    int32_t treasury;
    uint8_t reserved0010[0x2752 - 0x10];
    int16_t storageCursor;
    uint8_t reserved2754[0x2c64 - 0x2754];
    int32_t exportsThisYear;
    uint8_t reserved2c68[4];
    int32_t importsThisYear;
    uint8_t reserved2c70[0x42c4 - 0x2c70];
    int32_t caravanImportResource;
    int32_t caravanBackupImportResource;
    uint8_t reserved42cc[0x45cc - 0x42cc];
    int32_t raExportsBonusMonths;
    uint8_t reserved45d0[0x4860 - 0x45d0];
    uint32_t storageSpace[WarehouseResourceCount];
    uint32_t storageStored[WarehouseResourceCount];
    uint8_t reserved4980[0x49d8 - 0x4980];
} WarehouseCity;

_Static_assert(sizeof(WarehouseCity) == 0x49d8 &&
    offsetof(WarehouseCity, treasury) == 0x0c &&
    offsetof(WarehouseCity, storageCursor) == 0x2752 &&
    offsetof(WarehouseCity, exportsThisYear) == 0x2c64 &&
    offsetof(WarehouseCity, importsThisYear) == 0x2c6c &&
    offsetof(WarehouseCity, caravanImportResource) == 0x42c4 &&
    offsetof(WarehouseCity, raExportsBonusMonths) == 0x45cc &&
    offsetof(WarehouseCity, storageSpace) == 0x4860 &&
    offsetof(WarehouseCity, storageStored) == 0x48f0,
    "native warehouse city fields");

typedef struct WarehouseTradeContext {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highestBuildingId; /* 0x0078D790 */
    WarehouseCity *cities; /* 0x00EA1870 */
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
