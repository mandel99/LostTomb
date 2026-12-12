#ifndef PHARAOH_RUNTIME_GAME_FILE_UPGRADE_H
#define PHARAOH_RUNTIME_GAME_FILE_UPGRADE_H

#include <stdint.h>

#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/scenario/player_record.h"

enum {
    PHARAOH_UPGRADE_WALKER_RECORD_COUNT = 1999,
    PHARAOH_UPGRADE_EVENT_RECORD_COUNT = 150,
    PHARAOH_UPGRADE_EMPIRE_CITY_RECORD_COUNT = 61,
    PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT = 200,
    PHARAOH_UPGRADE_STORAGE_RECORD_COUNT = 200,
    PHARAOH_UPGRADE_PLAYER_RECORD_COUNT = 2,
    PHARAOH_UPGRADE_BUILDING_RECORD_COUNT = 4000
};

/* Legacy clear cursor anchored at native walker+2, with388-byte stride. */
typedef struct PharaohUpgradeWalkerRecord {
    uint8_t cleared_field;
    uint8_t unknown_001[0x12f];
    uint16_t reset_word;
    uint8_t unknown_132[0x52];
} PharaohUpgradeWalkerRecord;

typedef struct PharaohUpgradeEventRecord {
    uint8_t reset_fields[4];
    uint8_t unknown_04[0x78];
} PharaohUpgradeEventRecord;

/* An empire city before the resource lists grew from 30 to 36 entries. */
typedef struct PharaohLegacyEmpireCityRecord {
    uint8_t in_use, reserved_01, kind, name_id, route_id, is_open;
    uint8_t buys[30];
    uint8_t sells[30];
    int16_t cost_to_open, unread_default, trader_entry_delay, trader_blocked, map_object;
    uint8_t is_sea_trade, reserved_59;
    int16_t trader_walkers[8];
} PharaohLegacyEmpireCityRecord;

/* The 0x62-byte object and 0x6A-byte storage strides are not DWORD multiples:
   the native packs these records on WORD boundaries. */
#pragma pack(push, 2)
/* An empire object before the trade amounts became one level per resource:
   three resource bit masks select level 3, 2 or 1. */
typedef struct PharaohLegacyEmpireObjectRecord {
    uint8_t unchanged_fields[0x3e]; /* kind .. invasion_years, as today */
    uint8_t reserved_3e[2];
    uint32_t trade_high_resources;
    uint32_t trade_medium_resources;
    uint32_t trade_low_resources;
} PharaohLegacyEmpireObjectRecord;

/* A storage before 36 resources: 30 states and accept amounts, no get amounts. */
typedef struct PharaohLegacyStorageRecord {
    int32_t reserved_00;
    int16_t building_id;
    int16_t reserved_06;
    uint8_t in_use;
    uint8_t empty_all;
    uint8_t resource_state[30];
    uint8_t reserved_28[6];
    int16_t accept_amount[30];
} PharaohLegacyStorageRecord;
#pragma pack(pop)

typedef union PharaohUpgradeEmpireCityRecord {
    uint8_t bytes[0x6a];
    PharaohEmpireCityRecord current;
    PharaohLegacyEmpireCityRecord legacy;
} PharaohUpgradeEmpireCityRecord;
typedef union PharaohUpgradeEmpireObjectRecord {
    uint8_t bytes[0x62];
    PharaohEmpireObjectRecord current;
    PharaohLegacyEmpireObjectRecord legacy;
} PharaohUpgradeEmpireObjectRecord;
typedef union PharaohUpgradeStorageRecord {
    uint8_t bytes[0xc4];
    PharaohBuildingStorageRecord current;
    PharaohLegacyStorageRecord legacy;
} PharaohUpgradeStorageRecord;
typedef union PharaohUpgradePlayerRecord {
    uint8_t bytes[sizeof(PharaohScenarioPlayerRuntime)];
    PharaohScenarioPlayerRuntime player;
} PharaohUpgradePlayerRecord;
typedef union PharaohUpgradeBuildingRecord {
    uint8_t bytes[0x108];
    PharaohBuildingTypeRecord building;
} PharaohUpgradeBuildingRecord;

typedef struct PharaohUpgradeFormationRecord {
    uint8_t unknown_00[0x84];
    int32_t ship_walker_id;
    uint8_t unknown_88[8];
} PharaohUpgradeFormationRecord;

_Static_assert(sizeof(PharaohUpgradeWalkerRecord) == 0x184,
    "native upgraded walker record size changed");
_Static_assert(sizeof(PharaohUpgradeEventRecord) == 0x7c,
    "native upgraded event record size changed");
_Static_assert(sizeof(PharaohUpgradeEmpireCityRecord) == 0x6a &&
    sizeof(PharaohUpgradeEmpireObjectRecord) == 0x62 &&
    sizeof(PharaohUpgradeStorageRecord) == 0xc4 &&
    sizeof(PharaohLegacyEmpireCityRecord) == 0x5e &&
    offsetof(PharaohLegacyEmpireCityRecord, sells) == 0x24 &&
    offsetof(PharaohLegacyEmpireCityRecord, cost_to_open) == 0x42 &&
    offsetof(PharaohEmpireCityRecord, cost_to_open) == 0x4e &&
    offsetof(PharaohLegacyEmpireObjectRecord, trade_high_resources) == 0x40 &&
    offsetof(PharaohEmpireObjectRecord, trade_amounts) == 0x3e &&
    offsetof(PharaohLegacyStorageRecord, accept_amount) == 0x2e &&
    sizeof(PharaohLegacyStorageRecord) == 0x6a &&
    offsetof(PharaohScenarioPlayerRuntime, legacy_resources_withdrawn) == 0x2796 &&
    offsetof(PharaohScenarioPlayerRuntime, legacy_resources_stored) == 0x27de &&
    offsetof(PharaohScenarioPlayerRuntime, resources_withdrawn) == 0x4860 &&
    offsetof(PharaohScenarioPlayerRuntime, resources_stored) == 0x48f0 &&
    offsetof(PharaohBuildingTypeRecord, statue_orientation) == 0xaa &&
    offsetof(PharaohEmpireObjectRecord, city_type) == 0x18 &&
    offsetof(PharaohWalkerQueryRecord, ship_formation_id_092) == 0x92 &&
    offsetof(PharaohWalkerQueryRecord, transport_state_130) == 0x130,
    "native relayout record size changed");
_Static_assert(sizeof(PharaohUpgradePlayerRecord) == 0x49d8,
    "native player record size changed");
_Static_assert(sizeof(PharaohUpgradeBuildingRecord) == 0x108,
    "native building record size changed");
_Static_assert(sizeof(PharaohUpgradeFormationRecord) == 0x90 &&
    offsetof(PharaohUpgradeFormationRecord, ship_walker_id) == 0x84,
    "native formation record size changed");

void pharaoh_game_file_upgrade_clear_walker_fields(
    PharaohUpgradeWalkerRecord records[PHARAOH_UPGRADE_WALKER_RECORD_COUNT]);
void pharaoh_game_file_upgrade_event_fields(
    PharaohUpgradeEventRecord records[PHARAOH_UPGRADE_EVENT_RECORD_COUNT]);
void pharaoh_game_file_relayout_empire_cities(
    PharaohUpgradeEmpireCityRecord records[PHARAOH_UPGRADE_EMPIRE_CITY_RECORD_COUNT]);
void pharaoh_game_file_upgrade_empire_object_flags(
    PharaohUpgradeEmpireObjectRecord records[PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT]);
void pharaoh_game_file_relayout_storages(
    PharaohUpgradeStorageRecord records[PHARAOH_UPGRADE_STORAGE_RECORD_COUNT]);
void pharaoh_game_file_upgrade_widen_player_counts(
    PharaohUpgradePlayerRecord records[PHARAOH_UPGRADE_PLAYER_RECORD_COUNT]);
void pharaoh_game_file_upgrade_empire_object_states(
    PharaohUpgradeEmpireObjectRecord records[PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT]);
void pharaoh_game_file_upgrade_building_orientation(
    PharaohUpgradeBuildingRecord records[PHARAOH_UPGRADE_BUILDING_RECORD_COUNT]);
void pharaoh_game_file_rebuild_ship_walker_ids(
    PharaohUpgradeFormationRecord formations[50],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT]);

#endif
