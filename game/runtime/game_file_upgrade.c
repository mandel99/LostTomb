#include "pharaoh/runtime/game_file_upgrade.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"

#include <string.h>
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"
#include "pharaoh/commerce/empire_queries.h"

/* Complete C translation of Pharaoh.exe 0x004D32D0. */
void pharaoh_game_file_upgrade_clear_walker_fields(
    PharaohUpgradeWalkerRecord records[PHARAOH_UPGRADE_WALKER_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_WALKER_RECORD_COUNT;
         ++index) {
        records[index].cleared_field = 0;
        records[index].reset_word = UINT16_C(0xffff);
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3D80. */
void pharaoh_game_file_upgrade_event_fields(
    PharaohUpgradeEventRecord records[PHARAOH_UPGRADE_EVENT_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_EVENT_RECORD_COUNT;
         ++index) {
        records[index].reset_fields[0] = 6;
        records[index].reset_fields[1] = 6;
        records[index].reset_fields[2] = 6;
        records[index].reset_fields[3] = 6;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D18F0. */
void pharaoh_game_file_relayout_empire_cities(
    PharaohUpgradeEmpireCityRecord records[PHARAOH_UPGRADE_EMPIRE_CITY_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_EMPIRE_CITY_RECORD_COUNT;
         ++index) {
        const PharaohLegacyEmpireCityRecord old = records[index].legacy;
        PharaohEmpireCityRecord *city = &records[index].current;
        memset(city, 0, sizeof *city);
        city->in_use = old.in_use;
        city->reserved_01 = old.reserved_01;
        city->kind = old.kind;
        city->name_id = old.name_id;
        city->route_id = old.route_id;
        city->is_open = old.is_open;
        for (int32_t resource = 0; resource < 30; ++resource) {
            city->buys[resource] = old.buys[resource];
            city->sells[resource] = old.sells[resource];
        }
        city->cost_to_open = old.cost_to_open;
        city->unread_default = old.unread_default;
        city->trader_entry_delay = old.trader_entry_delay;
        city->trader_blocked = old.trader_blocked;
        city->map_object = old.map_object;
        city->is_sea_trade = old.is_sea_trade;
        city->reserved_59 = old.reserved_59;
        memcpy(city->trader_walkers, old.trader_walkers, sizeof city->trader_walkers);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D19E0. */
void pharaoh_game_file_upgrade_empire_object_flags(
    PharaohUpgradeEmpireObjectRecord records[PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT;
         ++index) {
        const PharaohLegacyEmpireObjectRecord old = records[index].legacy;
        PharaohEmpireObjectRecord *object = &records[index].current;
        const uint32_t high = old.trade_high_resources;
        const uint32_t medium = old.trade_medium_resources;
        const uint32_t low = old.trade_low_resources;
        memcpy(object, old.unchanged_fields, sizeof old.unchanged_fields);
        for (uint32_t bit = 0; bit < 32; ++bit) {
            const uint32_t mask = UINT32_C(1) << bit;
            object->trade_amounts[bit] = (high & mask) != 0u ? 3u :
                (medium & mask) != 0u ? 2u : (low & mask) != 0u ? 1u : 0u;
        }
        for (uint32_t resource = 32; resource < 36; ++resource)
            object->trade_amounts[resource] = 2;
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D3200. */
void pharaoh_game_file_relayout_storages(
    PharaohUpgradeStorageRecord records[PHARAOH_UPGRADE_STORAGE_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_STORAGE_RECORD_COUNT;
         ++index) {
        const PharaohLegacyStorageRecord old = records[index].legacy;
        PharaohBuildingStorageRecord *storage = &records[index].current;
        memset(storage, 0, sizeof *storage);
        storage->reserved_00 = old.reserved_00;
        storage->building_id = old.building_id;
        storage->reserved_06 = old.reserved_06;
        storage->in_use = old.in_use;
        storage->empty_all = old.empty_all;
        for (int32_t resource = 0; resource < 30; ++resource) {
            storage->resource_state[resource] = old.resource_state[resource];
            storage->accept_amount[resource] = old.accept_amount[resource];
        }
        memcpy(storage->reserved_2e, old.reserved_28, sizeof storage->reserved_2e);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D18B0. */
void pharaoh_game_file_upgrade_widen_player_counts(
    PharaohUpgradePlayerRecord records[PHARAOH_UPGRADE_PLAYER_RECORD_COUNT])
{
    for (int32_t player = 0; player < PHARAOH_UPGRADE_PLAYER_RECORD_COUNT;
         ++player) {
        PharaohScenarioPlayerRuntime *record = &records[player].player;
        for (int32_t index = 0; index < 30; ++index) {
            record->resources_withdrawn[index] =
                (uint32_t)(int32_t)record->legacy_resources_withdrawn[index];
            record->resources_stored[index] =
                (uint32_t)(int32_t)record->legacy_resources_stored[index];
        }
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D17E0. */
void pharaoh_game_file_upgrade_empire_object_states(
    PharaohUpgradeEmpireObjectRecord records[PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT])
{
    for (int32_t index = 0; index < PHARAOH_UPGRADE_EMPIRE_OBJECT_RECORD_COUNT;
         ++index) {
        PharaohEmpireObjectRecord *record = &records[index].current;
        if (record->in_use == 0 || record->kind != EmpireObjectCity) continue;
        switch (record->city_type) {
        case 0: case 3: case 5: record->city_type = 4; break;
        case 1: record->city_type = 0; break;
        case 2: record->city_type = 1; break;
        case 4: case 6: record->city_type = 6; break;
        default: break;
        }
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D4180. */
void pharaoh_game_file_upgrade_building_orientation(
    PharaohUpgradeBuildingRecord records[PHARAOH_UPGRADE_BUILDING_RECORD_COUNT])
{
    /* Possible native bug: EDX is cleared once before the loop (004D4181),
     * so a flagged statue also marks later unflagged statues. Preserve it. */
    uint8_t persistent_flag = 0;
    for (int32_t id = 1; id < PHARAOH_UPGRADE_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *record = &records[id].building;
        int16_t type;
        uint32_t value;
        if (record->state != BuildingStateInUse) continue;
        type = record->building_type;
        if (type != BuildingSmallStatue && type != BuildingMediumStatue && type != BuildingLargeStatue) continue;
        value = record->statue_orientation;
        if ((value & 0x40u) != 0u) {
            persistent_flag = 1;
            value -= 0x40u;
        }
        ++value;
        if (value == 4u) value = 0;
        record->statue_orientation = (uint8_t)((persistent_flag << 4) + value);
    }
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004D3D00. */
void pharaoh_game_file_rebuild_ship_walker_ids(
    PharaohUpgradeFormationRecord formations[50],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT])
{
    for (int32_t formation = 0; formation < 50; ++formation) {
        const int32_t walker_id = formations[formation].ship_walker_id;
        const uint8_t type = walkers[walker_id].type;
        if (type != WalkerTypeTransport && type != WalkerTypeEnemyTransport && type != WalkerTypeEgyptianTransport)
            formations[formation].ship_walker_id = 0;
    }
    for (int32_t walker_id = 1; walker_id < PHARAOH_WALKER_RECORD_COUNT;
         ++walker_id) {
        const PharaohWalkerQueryRecord *walker = &walkers[walker_id];
        if (walker->type == WalkerTypeTransport && walker->state == WalkerStateAlive &&
            walker->action_state != WalkerActionDying && walker->transport_state_130 != 0) {
            formations[walker->ship_formation_id_092].ship_walker_id = walker_id;
        }
    }
}
