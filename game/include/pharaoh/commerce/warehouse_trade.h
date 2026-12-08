#ifndef PHARAOH_COMMERCE_WAREHOUSE_TRADE_H
#define PHARAOH_COMMERCE_WAREHOUSE_TRADE_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_withdraw.h"
#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/map/road_access.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/ui/city_undo_live.h"
#include "pharaoh/ui/walker_phrase_live.h"

enum {
    PHARAOH_WAREHOUSE_RESOURCE_COUNT = 36,
    PHARAOH_WAREHOUSE_YARD = 0x48,
    PHARAOH_WAREHOUSE_ROOM = 0x49,
    PHARAOH_WAREHOUSE_YARD_UPGRADED = 0xc1
};

/* Typed view of the native 0x49D8-byte city bank fields used here. */
typedef struct PharaohWarehouseCity {
    uint8_t reserved_0000[2];
    uint8_t in_use;
    uint8_t reserved_0003[9];
    int32_t treasury;
    uint8_t reserved_0010[0x2752 - 0x10];
    int16_t storage_cursor;
    uint8_t reserved_2754[0x2c64 - 0x2754];
    int32_t exports_this_year;
    uint8_t reserved_2c68[4];
    int32_t imports_this_year;
    uint8_t reserved_2c70[0x42c4 - 0x2c70];
    int32_t caravan_import_resource;
    int32_t caravan_backup_import_resource;
    uint8_t reserved_42cc[0x45cc - 0x42cc];
    int32_t ra_exports_bonus_months;
    uint8_t reserved_45d0[0x4860 - 0x45d0];
    uint32_t storage_space[PHARAOH_WAREHOUSE_RESOURCE_COUNT];
    uint32_t storage_stored[PHARAOH_WAREHOUSE_RESOURCE_COUNT];
    uint8_t reserved_4980[0x49d8 - 0x4980];
} PharaohWarehouseCity;

_Static_assert(sizeof(PharaohWarehouseCity) == 0x49d8 &&
    offsetof(PharaohWarehouseCity, treasury) == 0x0c &&
    offsetof(PharaohWarehouseCity, storage_cursor) == 0x2752 &&
    offsetof(PharaohWarehouseCity, exports_this_year) == 0x2c64 &&
    offsetof(PharaohWarehouseCity, imports_this_year) == 0x2c6c &&
    offsetof(PharaohWarehouseCity, caravan_import_resource) == 0x42c4 &&
    offsetof(PharaohWarehouseCity, ra_exports_bonus_months) == 0x45cc &&
    offsetof(PharaohWarehouseCity, storage_space) == 0x4860 &&
    offsetof(PharaohWarehouseCity, storage_stored) == 0x48f0,
    "native warehouse city fields");

typedef struct PharaohWarehouseTradeContext {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *highest_building_id; /* 0x0078D790 */
    PharaohWarehouseCity *cities; /* 0x00EA1870 */
    const uint32_t *current_player;
    const PharaohTradePrice *prices;
    PharaohRoadAccessContext *road_access;
    const PharaohTutorialCompletionContext *tutorial;
    /* Per-player storage pointers are bound by the caller before each withdraw. */
    PharaohStorageWithdrawContext *withdraw;
    const PharaohWalkerPhraseContext *trade_rules;
    const PharaohCityUndoStorageContext *deliver;
} PharaohWarehouseTradeContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_warehouse_update_stock(PharaohWarehouseTradeContext *context);      /* 0x0045AAA0 */
void pharaoh_warehouse_rebuild_stock(
    PharaohWarehouseTradeContext *context, int32_t player);                       /* 0x0045AAE0 */
int32_t pharaoh_storage_trade_export(PharaohWarehouseTradeContext *context,
    int32_t player, int32_t building_id, int32_t trader);                         /* 0x0045D010 */
int32_t pharaoh_storage_trade_import(PharaohWarehouseTradeContext *context,
    int32_t player, int32_t building_id, int32_t trader);                         /* 0x0045D370 */

#endif
