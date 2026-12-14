#pragma once

/* The trade state of a resource in the player record, set on the resource
   settings panel. Walkers import under 1 and 3 and export under 2 and 4. */
typedef enum TradeStatus {
    TradeStatusNone = 0,
    TradeStatusImport = 1,
    TradeStatusExport = 2,
    TradeStatusImportAsNeeded = 3,
    TradeStatusExportSurplus = 4
} TradeStatus;

/* The order of a storage yard, granary or bazaar for one resource. */
typedef enum StorageOrder {
    StorageOrderAccept = 0,
    StorageOrderRefuse = 1,
    StorageOrderGet = 2,
    StorageOrderEmpty = 3
} StorageOrder;
