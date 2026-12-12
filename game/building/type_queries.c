#include "pharaoh/building/type_queries.h"
#include "pharaoh/building/ferry_link_ids.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/walker/walker_motion_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/ui/window_ids.h"
#include "pharaoh/core/memory_fill.h"

/* Complete one-callee C translation of Pharaoh.exe 0x0046A230. */
void pharaoh_building_clear_all(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t *highest_id_ever, int32_t *extra_sequence)
{
    pharaoh_memory_fill_bytes((uint32_t *)(void *)buildings,
        (uint32_t)(sizeof(*buildings) * PHARAOH_BUILDING_RECORD_COUNT), 0);
    *highest_id_ever = 0;
    *extra_sequence = 0;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E6EB0. */
void pharaoh_city_locusts_start(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t *countdown)
{
    *countdown = -1;
    pharaoh_building_adjust_active_rating_004e8e80(buildings, -15);
}

/* Complete one-callee C translation of Pharaoh.exe 0x004F6AD0. */
void VictoryUpdateWinHouseCount(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int32_t *win_house_level, int32_t *win_house_count)
{
    *win_house_count =
        LevelMapGetHouseCountForLevel(buildings, *win_house_level);
}




#include <stddef.h>
#include <string.h>
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

_Static_assert(sizeof(PharaohBuildingTypeRecord) == PHARAOH_BUILDING_RECORD_SIZE &&
    offsetof(PharaohBuildingTypeRecord, state) == 0 &&
    offsetof(PharaohBuildingTypeRecord, x) == 0x06 &&
    offsetof(PharaohBuildingTypeRecord, y) == 0x08 &&
    offsetof(PharaohBuildingTypeRecord, grid_offset) == 0x0c &&
    offsetof(PharaohBuildingTypeRecord, building_type) == 0x10 &&
    offsetof(PharaohBuildingTypeRecord, subtype) == 0x12 &&
    offsetof(PharaohBuildingTypeRecord, house_population) == 0x1c &&
    offsetof(PharaohBuildingTypeRecord, house_population_room) == 0x1e &&
    offsetof(PharaohBuildingTypeRecord, distance_from_entry) == 0x20 &&
    offsetof(PharaohBuildingTypeRecord, road_access_x) == 0x26 &&
    offsetof(PharaohBuildingTypeRecord, road_access_y) == 0x28 &&
    offsetof(PharaohBuildingTypeRecord, walker_id) == 0x2a &&
    offsetof(PharaohBuildingTypeRecord, walker_id2) == 0x2c &&
    offsetof(PharaohBuildingTypeRecord, immigrant_walker_id) == 0x2e &&
    offsetof(PharaohBuildingTypeRecord, walker_id4) == 0x30 &&
    offsetof(PharaohBuildingTypeRecord, farm_water_access) == 0x35 &&
    offsetof(PharaohBuildingTypeRecord, next_storage_building_id) == 0x3a &&
    offsetof(PharaohBuildingTypeRecord, storage_link_amount) == 0x3c &&
    offsetof(PharaohBuildingTypeRecord, tax_collector_service) == 0x4e &&
    offsetof(PharaohBuildingTypeRecord, formation_id) == 0x50 &&
    offsetof(PharaohBuildingTypeRecord, pyramid_size_variant) == 0x54 &&
    offsetof(PharaohBuildingTypeRecord, pyramid_work_phase) == 0x55 &&
    offsetof(PharaohBuildingTypeRecord, pyramid_work_column) == 0x56 &&
    offsetof(PharaohBuildingTypeRecord, pyramid_work_row) == 0x57 &&
    offsetof(PharaohBuildingTypeRecord, monument_stage) == 0x58 &&
    offsetof(PharaohBuildingTypeRecord, monument_worker_id) == 0x5c &&
    offsetof(PharaohBuildingTypeRecord, pyramid_worker_id_64) == 0x64 &&
    offsetof(PharaohBuildingTypeRecord, destination_walker_count) == 0x104 &&
    offsetof(PharaohBuildingTypeRecord, destination_payload_total) == 0x106 &&
    offsetof(PharaohBuildingTypeRecord, origin_x) == 0x68 &&
    offsetof(PharaohBuildingTypeRecord, origin_y) == 0x6c &&
    offsetof(PharaohBuildingTypeRecord, house_native_84) == 0x84 &&
    offsetof(PharaohBuildingTypeRecord, house_tax_income) == 0x8c &&
    offsetof(PharaohBuildingTypeRecord, bazaar_pottery_supply) == 0x9e &&
    offsetof(PharaohBuildingTypeRecord, bazaar_jewelry_supply) == 0xa0 &&
    offsetof(PharaohBuildingTypeRecord, bazaar_linen_supply) == 0xa2 &&
    offsetof(PharaohBuildingTypeRecord, bazaar_beer_supply) == 0xa4 &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_a6) == 0xa6 &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_a7) == 0xa7 &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_a8) == 0xa8 &&
    offsetof(PharaohBuildingTypeRecord, temple_upgrade) == 0xa9 &&
    offsetof(PharaohBuildingTypeRecord, shipwright_boat_id) == 0xb6 &&
    offsetof(PharaohBuildingTypeRecord, money_value) == 0xb8 &&
    offsetof(PharaohBuildingTypeRecord, ruin_has_plague) == 0xbd &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_c1) == 0xc1 &&
    offsetof(PharaohBuildingTypeRecord, linked_ferry_building_id) == 0xc4 &&
    offsetof(PharaohBuildingTypeRecord, ferry_queue_id) == 0xca &&
    offsetof(PharaohBuildingTypeRecord, repair_queue_id) == 0xcb &&
    offsetof(PharaohBuildingTypeRecord, secondary_input_stock) == 0xcc &&
    offsetof(PharaohBuildingTypeRecord, secondary_resource_model) == 0xce &&
    offsetof(PharaohBuildingTypeRecord, house_plague_risk) == 0xfc,
    "native building record type layout");

/* Complete one-callee C translation of Pharaoh.exe 0x004684E0. */
void pharaoh_building_refresh_money_values(
    PharaohBuildingTypeRecord *buildings,
    const volatile int32_t *highest_id,
    uint32_t (*money_value_for_building)(void *user_data, int32_t building_id),
    void *user_data)
{
    int32_t building_id = 1;
    if (*highest_id < 1) return;
    do {
        PharaohBuildingTypeRecord *const building = &buildings[building_id];
        if (building->state == BuildingStateInUse) {
            building->money_value = 0;
            if (building->house_size == 0) {
                building->money_value =
                    money_value_for_building(user_data, building_id);
            }
        }
        ++building_id;
    } while (building_id <= *highest_id);
}

_Static_assert(sizeof(PharaohHouseExpansionRecord) == PHARAOH_BUILDING_RECORD_SIZE &&
    offsetof(PharaohHouseExpansionRecord, grid_offset) == 0x0c &&
    offsetof(PharaohHouseExpansionRecord, subtype) == 0x12 &&
    offsetof(PharaohHouseExpansionRecord, house_population) == 0x1c &&
    offsetof(PharaohHouseExpansionRecord, inventory) == 0x54 &&
    offsetof(PharaohHouseExpansionRecord, no_space_to_expand) == 0x7e,
    "native house expansion record layout");



/* Complete C translation of Pharaoh.exe 0x004D3F60. */
void pharaoh_buildings_reset_runtime_fields(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT])
{
    int32_t id;
    for (id = 1; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *building = &buildings[id];
        switch (building->building_type) {
        case BuildingFerryLanding:
            building->ferry_queue_id = building->runtime_value_c1;
            building->runtime_value_c1 = 0;
            building->repair_queue_id = 0;
            break;
        case BuildingShipwright:
            building->repair_queue_id = building->runtime_value_c1;
            building->runtime_value_c1 = 0;
            building->ferry_queue_id = 0;
            break;
        case BuildingBazaar:
        case BuildingGranary:
        case BuildingStorageYard:
        case BuildingBazaarUp:
        case BuildingGranaryUp:
        case BuildingStorageYardUp:
            building->repair_queue_id = 0;
            building->ferry_queue_id = 0;
            break;
        default:
            building->runtime_value_c1 = 0;
            building->repair_queue_id = 0;
            building->ferry_queue_id = 0;
            break;
        }
    }
}

/* 0x004D2FA0 moves whole runs of fields: the older 0xF4-byte record lacked
   the twelve bytes before the bazaar supplies (non-house types only) and the
   eight-byte tail, so the later runs move up. Each run is named by the
   current fields it holds. */
typedef struct PharaohLegacyBuildingRegions {
    uint8_t unchanged[0x92];                 /* state .. royal_tomb_view, kept in place */
    uint8_t supplies_to_orientation[0x0d];   /* bazaar_supply .. industry_orientation */
    uint8_t reserved_9f;
    uint8_t fetch_slot_to_walkers[0x0c];     /* bazaar_fetch_slot .. storage_walker_id */
    uint8_t money_to_blocks[0x12];           /* money_value .. monument_remaining_blocks */
    uint8_t reserved_be[2];
    uint8_t inputs_to_plague_risk[0x34];     /* secondary_input_stock .. house_plague_risk */
} PharaohLegacyBuildingRegions;

typedef struct PharaohBuildingRegions {
    uint8_t unchanged[0x92];
    uint8_t added_type_data[0x0c];           /* cleared for non-house types */
    uint8_t supplies_to_orientation[0x0d];
    uint8_t reserved_ab;
    uint8_t fetch_slot_to_walkers[0x0c];
    uint8_t money_to_blocks[0x12];
    uint8_t reserved_ca[2];
    uint8_t inputs_to_plague_risk[0x34];
    uint8_t added_tail[8];                   /* problem_overlay_flags .. destination totals */
} PharaohBuildingRegions;

_Static_assert(sizeof(PharaohLegacyBuildingRegions) == 0xf4 &&
    sizeof(PharaohBuildingRegions) == PHARAOH_BUILDING_RECORD_SIZE &&
    offsetof(PharaohBuildingRegions, supplies_to_orientation) ==
        offsetof(PharaohBuildingTypeRecord, bazaar_supply) &&
    offsetof(PharaohBuildingRegions, fetch_slot_to_walkers) ==
        offsetof(PharaohBuildingTypeRecord, bazaar_fetch_slot) &&
    offsetof(PharaohBuildingRegions, money_to_blocks) ==
        offsetof(PharaohBuildingTypeRecord, money_value) &&
    offsetof(PharaohBuildingRegions, inputs_to_plague_risk) ==
        offsetof(PharaohBuildingTypeRecord, secondary_input_stock) &&
    offsetof(PharaohBuildingRegions, added_tail) ==
        offsetof(PharaohBuildingTypeRecord, problem_overlay_flags),
    "building migration runs end at the current fields");

/* Complete C translation of Pharaoh.exe 0x004D2FA0. */
void pharaoh_buildings_migrate_record_layout(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT])
{
    int32_t id;
    for (id = 0; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohLegacyBuildingRegions old;
        PharaohBuildingRegions converted;
        int16_t building_type;

        memcpy(&old, &buildings[id], sizeof old);
        memset(&converted, 0, sizeof converted);
        memcpy(&converted, &old, sizeof old);
        building_type = buildings[id].building_type;
        /* Houses (10..0x1D) and types 0xB7/0xD2 keep their type data in place. */
        if ((building_type < BuildingHouseCrudeHut || building_type > BuildingHousePalatialEstate) &&
                building_type != BuildingPyramid && building_type != BuildingSphinx) {
            memset(converted.added_type_data, 0, sizeof converted.added_type_data);
            memcpy(converted.supplies_to_orientation, old.supplies_to_orientation,
                sizeof converted.supplies_to_orientation);
            memcpy(converted.fetch_slot_to_walkers, old.fetch_slot_to_walkers,
                sizeof converted.fetch_slot_to_walkers);
        }
        memcpy(converted.money_to_blocks, old.money_to_blocks, sizeof converted.money_to_blocks);
        memcpy(converted.inputs_to_plague_risk, old.inputs_to_plague_risk,
            sizeof converted.inputs_to_plague_risk);
        memcpy(&buildings[id], &converted, sizeof converted);
    }
}

/* Complete C translation of Pharaoh.exe 0x004D3DA0. */
void pharaoh_monuments_reset_runtime_fields(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t pyramid_style, const int32_t *pyramid_part_counts,
    const int32_t *mastaba_part_counts, int32_t *sphinx_completed)
{
    int32_t id = 1;
    do {
        PharaohBuildingTypeRecord *building = &buildings[id];
        if (building->state == BuildingStateInUse) {
            switch (building->building_type) {
            case BuildingPyramid:
                building->pyramid_completion_shown = 0;
                id += -1 + (pyramid_style == 5 ?
                    mastaba_part_counts[building->pyramid_size_variant] :
                    pyramid_part_counts[building->pyramid_size_variant]);
                break;
            case BuildingSmallObelisk:
            case BuildingLargeObelisk:
                building->pyramid_completion_shown = 0;
                break;
            case BuildingSphinx:
                *sphinx_completed = 0;
                break;
            case BuildingSunTemple:
                building->complex_completion_shown = 0;
                id += 99;
                break;
            case BuildingMausoleum:
                building->mausoleum_completion_shown = 0;
                id += 0x73;
                break;
            case BuildingAlexandriaLibrary:
                building->complex_completion_shown = 0;
                id += 0x18;
                break;
            case BuildingCaesareum:
                building->complex_completion_shown = 0;
                id += 8;
                break;
            case BuildingLighthouse:
                building->complex_completion_shown = 0;
                break;
            case BuildingSmallRoyalTomb:
                building->royal_tomb_completion_shown = 0;
                id += 0xa6;
                break;
            case BuildingAbuSimbel:
                building->abu_simbel_completion_shown = 0;
                id += 0x0f;
                break;
            case BuildingMediumRoyalTomb:
                building->royal_tomb_completion_shown = 0;
                id += 0x9d;
                break;
            case BuildingLargeRoyalTomb:
                building->royal_tomb_completion_shown = 0;
                id += 0x1b4;
                break;
            case BuildingGrandRoyalTomb:
                building->royal_tomb_completion_shown = 0;
                id += 0x200;
                break;
            default:
                break;
            }
        }
        ++id;
    } while (id < PHARAOH_BUILDING_RECORD_COUNT);
}

/* Complete C translation of Pharaoh.exe 0x00460EA0. */
int32_t pharaoh_shipwright_boat_destination(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    uint32_t boat_type)
{
    int32_t building_type;
    int32_t id;

    if (boat_type == WalkerTypeFishingBoat) building_type = BuildingFishingWharf;
    else building_type = boat_type == WalkerTypeTransport ?
        BuildingTransportWharf : BuildingWarshipWharf;

    for (id = 1; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *building = &buildings[id];
        int32_t walker_id;

        if (building->state == BuildingStateUnused || building->building_type != building_type)
            continue;
        walker_id = building->shipwright_boat_id;
        if (walker_id < 1) return id;
        if (walkers[walker_id].state == WalkerStateUnused ||
            (walkers[walker_id].type != boat_type &&
             walkers[walker_id].type != WalkerTypeNone) ||
            walkers[walker_id].building_id != id) {
            building->shipwright_boat_id = 0;
            return id;
        }
    }
    return 0;
}
_Static_assert(offsetof(PharaohBuildingTypeRecord, orders_view) == 0xdc &&
    sizeof(PharaohShipwrightOrderRecord) == 0x1c,
    "native building orders layout");
_Static_assert(sizeof(PharaohHousePopulationPlayerMetrics) == 0x4644 &&
    offsetof(PharaohHousePopulationPlayerMetrics, people_in_huts_and_shanties) == 0x2708 &&
    offsetof(PharaohHousePopulationPlayerMetrics, people_in_manors_and_up) == 0x270c &&
    offsetof(PharaohHousePopulationPlayerMetrics, last_used_house_add) == 0x2718 &&
    offsetof(PharaohHousePopulationPlayerMetrics, last_used_house_remove) == 0x271c &&
    offsetof(PharaohHousePopulationPlayerMetrics, people_in_huts) == 0x463c &&
    offsetof(PharaohHousePopulationPlayerMetrics, people_in_residences_and_up) == 0x4640,
    "native house-population player fields");
_Static_assert(sizeof(PharaohSunTemplePartDefinition) == 0x34,
    "native sun-temple part definition layout");
_Static_assert(sizeof(PharaohBuildingRepairQueueEntry) == 0x1c &&
    offsetof(PharaohBuildingRepairQueueEntry, building_id) == 0x18,
    "native building repair queue layout");

/* Complete C translation of Pharaoh.exe 0x00480860. */
int32_t pharaoh_dock_registry_index(int32_t dock_count,
    const int16_t dock_ids[PHARAOH_DOCK_REGISTRY_CAPACITY],
    int32_t building_id)
{
    int32_t index;
    if (dock_count <= 0) return -1;
    for (index = 0; index < PHARAOH_DOCK_REGISTRY_CAPACITY; ++index)
        if (dock_ids[index] == building_id) return index;
    return -1;
}

/* Complete C translation of Pharaoh.exe 0x0047F190. */
int32_t pharaoh_building_is_water_lift_footprint(
    const int16_t *building_ids,
    const PharaohBuildingTypeRecord *buildings,
    const int32_t footprint_offsets[4], int32_t grid_offset)
{
    const int32_t building_id = building_ids[grid_offset];
    int32_t index;
    if (building_id == 0 || buildings[building_id].building_type != BuildingWaterLift) return 0;
    for (index = 0; index < 4; ++index)
        if (building_ids[grid_offset + footprint_offsets[index]] != building_id)
            return 0;
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00459EC0. */
int32_t pharaoh_building_is_mansion(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    const int32_t type = buildings[building_id].building_type;
    return type >= 0x4d && type <= 0x4f;
}

/* Complete C translation of Pharaoh.exe 0x00459EF0. */
int32_t pharaoh_building_stores_treasury_funds(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    switch (buildings[building_id].building_type) {
        case BuildingVillagePalace:
        case BuildingTownPalace:
        case BuildingTaxCollector:
        case BuildingTaxCollectorUp:
        case BuildingCourthouse:
        case BuildingVillagePalaceUp:
        case BuildingTownPalaceUp:
        case BuildingCityPalace:
            return 1;
        default:
            return 0;
    }
}

static int32_t workshop_type_accepts_input(int32_t type)
{
    if (type >= 0x6e && type <= 0x72) return 1;
    switch (type) {
    case 0x20: case 0x2f: case 0x33: case 0x35: case 0x4a: case 0x71:
    case 0xb1: case 0xb2: case 0xbb: case 0xbc: case 0xbd: case 0xc2:
    case 0xcb: case 0xcc: case 0xcd: case 0xe2: case 0xe7: case 0xe8:
    case 0xe9:
        return 1;
    default:
        return 0;
    }
}

static int16_t workshop_resource_model(int32_t resource)
{
    switch (resource) {
    case ResourceMeat: return 0x15;
    case ResourceGameMeat: return 0x16;
    case ResourceStraw: return 0x0d;
    case ResourceWeapons: return 8;
    case ResourceClay: return 5;
    case ResourceBricks: return 7;
    case ResourcePottery: return 0x18;
    case ResourceBarley: return 9;
    case ResourceBeer: return 0x13;
    case ResourceFlax: return 1;
    case ResourceLinen: return 0x10;
    case ResourceGems: return 10;
    case ResourceWood: return 4;
    case ResourceGold: return 0x0f;
    case ResourceReeds: return 0x0b;
    case ResourcePapyrus: return 0x0c;
    case ResourcePlainStone: return 3;
    case ResourceLimestone: return 6;
    case ResourceChariots: return 0x0e;
    case ResourceCopper: return 0x11;
    case ResourceSandstone: return 0x12;
    case ResourceOil: return 0x17;
    case ResourceHenna: return 0x14;
    case ResourcePaint: return 0x19;
    case ResourceLamps: return 0x1a;
    default: return -1;
    }
}

static int32_t workshop_capacity(int32_t type)
{
    switch (type) {
    case 0x20: case 0x33: return 300;
    case 0x2f: case 0x35: return 500;
    case 0x54: case 0x55: case 0x56: case 0x57:
    case 0xb8: case 0xbb: case 0xbc: case 0xbd:
        return 100000;
    default:
        return 200;
    }
}

static int32_t add_workshop_stock(
    int16_t *stock, int32_t amount, int32_t capacity)
{
    const int32_t current = *stock;
    int32_t overflow = 0;
    if (current >= capacity) return 0;
    if (capacity <= current + amount)
        overflow = current - capacity + amount;
    *stock = (int16_t)(current - (int16_t)overflow + (int16_t)amount);
    return amount - overflow;
}

/* Complete two-callee C translation of Pharaoh.exe 0x0045FE20. */
int32_t pharaoh_building_workshop_add_input(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t amount, int32_t resource,
    PharaohWorkshopInputState *state)
{
    PharaohBuildingTypeRecord *building;
    int16_t resource_model;
    int32_t capacity;

    if (building_id <= 0) return 0;
    building = &buildings[building_id];
    if (!workshop_type_accepts_input(building->building_type)) return 0;
    if (resource == ResourceGold) {
        if (!pharaoh_building_stores_treasury_funds(buildings, building_id))
            return 0;
        *state->treasury += amount;
        *state->gold_delivered += amount;
        *state->gold_delivery_total += amount;
        if (state->scenario_mode == 0 &&
            state->tutorial_scenario == state->mission_id &&
            *state->tutorial_gold_complete == 0 &&
            *state->gold_delivered > 499) {
            state->set_tutorial_flag(state->user_data, 4);
        }
        return amount;
    }
    resource_model = workshop_resource_model(resource);
    capacity = workshop_capacity(building->building_type);
    if (building->subtype == resource_model) {
        return add_workshop_stock(&building->loads_stored, amount, capacity);
    }
    if (building->secondary_resource_model == resource_model) {
        return add_workshop_stock(
            &building->secondary_input_stock, amount, capacity);
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00459FA0. */
uint8_t pharaoh_city_buildings_has_treasury(
    const PharaohBuildingTypeRecord *buildings, int32_t highest_id)
{
    int32_t id;
    for (id = 1; id <= highest_id; ++id) {
        if (buildings[id].state == BuildingStateInUse &&
            pharaoh_building_stores_treasury_funds(buildings, id) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00459FF0. */
int32_t pharaoh_building_has_special_service_kind(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    switch (buildings[building_id].building_type) {
        case BuildingPersonalMansion:
        case BuildingFamilyMansion:
        case BuildingDynastyMansion:
        case BuildingVillagePalace:
        case BuildingTownPalace:
        case BuildingTaxCollector:
        case BuildingTaxCollectorUp:
        case BuildingCourthouse:
        case BuildingVillagePalaceUp:
        case BuildingTownPalaceUp:
        case BuildingCityPalace:
            return 1;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004C52D0. */
bool pharaoh_temple_upgrade_present(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    uint32_t upgrade)
{
    const uint8_t current = buildings[building_id].temple_upgrade;
    return current == 3u || current == upgrade;
}

/* Complete C translation of Pharaoh.exe 0x004890F0. */
bool pharaoh_farm_has_water_access(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    return buildings[building_id].farm_water_access != 0u;
}

/* Complete C translation of Pharaoh.exe 0x00451BC0. */
int32_t pharaoh_quarry_image_group(int32_t resource)
{
    return resource == ResourceLimestone ? 0x1b7 : 0x133;
}

/* Complete C translation of Pharaoh.exe 0x00474380. The result is AL: every
   native caller tests only AL, and EAX above it still holds the type. */
uint8_t pharaoh_building_type_is_monument(int32_t type)
{
    switch (type) {
        case 0xb7: case 0xcf: case 0xd0: case 0xd2: case 0xd5:
        case 0xde: case 0xe1: case 0xe3: case 0xe4: case 0xe5:
        case 0xe6: case 0xea: case 0xeb: case 0xec:
            return 1;
        default:
            return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004F6000. */
int32_t pharaoh_building_subtype(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    return buildings[building_id].subtype;
}

/* Complete C translation of Pharaoh.exe 0x004E0CC0. */
void pharaoh_mausoleum_entry_tile(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    int32_t *x, int32_t *y)
{
    *x = buildings[building_id].origin_x + 22;
    *y = buildings[building_id].origin_y + 4;
}

/* Complete C translation of Pharaoh.exe 0x00541AB0. */
int32_t pharaoh_sun_temple_part_size(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    const PharaohSunTemplePartDefinition *part_definitions)
{
    return part_definitions[buildings[building_id].subtype].size;
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x00542F40. */
uint8_t pharaoh_sun_temple_access_tile(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    const PharaohSunTemplePartDefinition *part_definitions,
    int32_t *x, int32_t *y)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    const int32_t subtype = building->subtype;
    switch (part_definitions[subtype].size) {
        case 0: *x = building->x + 2; *y = building->y + 5; break;
        case 1: *x = building->x + 1; *y = building->y + 2; break;
        case 2: *x = building->x + 1; *y = building->y + 1; break;
        case 3: *x = building->x - 1; *y = building->y + 1; break;
        case 4: *x = building->x - 1; *y = building->y - 1; break;
        case 5: *x = building->x + 1; *y = building->y - 1; break;
        case 6:
            *x = building->x + (((uint16_t)subtype & 1u) == 0u ? 1 : -1);
            *y = building->y;
            break;
        case 12: *x = building->x + 1; *y = building->y + 1; break;
        default: *x = building->x; *y = building->y; break;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x004A4300. */
bool pharaoh_ship_is_docked(const PharaohWalkerQueryRecord *walkers,
    const PharaohBuildingTypeRecord *buildings, int32_t walker_id)
{
    const int32_t building_id = walkers[walker_id].building_id;
    /* Native 0x004A431F reads the dock's WORD +0xB4 (the docked ship). */
    return building_id != 0 &&
        buildings[building_id].runtime_value_b4 == walker_id;
}

/* Complete C translation of Pharaoh.exe 0x00486060. */
void pharaoh_construction_ferry_cancel(int32_t *construction_state,
    PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    *construction_state = 0;
    buildings[building_id].state = BuildingStateDeletedByPlayer;
}

/* Complete C translation of Pharaoh.exe 0x00405BA0. */
bool pharaoh_construction_cancel(PharaohConstructionCancelState *state,
    PharaohBuildingTypeRecord *buildings)
{
    const bool changed = state->current_window != WindowCity ||
        state->editor_construction_tool != 0;

    state->current_window = WindowCity;
    state->editor_construction_tool = 0;
    state->canal_connector_drag_started = 0;
    state->field_6059dc = 0;
    state->field_6059e0 = 0;
    state->monument_selections = 0;
    state->field_6059d8 = 0;
    if (state->ferry_state == FerryLinkFirstPlaced) {
        pharaoh_construction_ferry_cancel(&state->ferry_state, buildings,
            state->ferry_first_building);
    }
    if (state->ferry_state == FerryLinkExistingFirst) {
        state->ferry_state = FerryLinkNone;
    }
    state->redraw_requested = 1;
    return changed;
}

/* Complete C translation of Pharaoh.exe 0x0046A2E0. */
void pharaoh_building_repair_queue_remove(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    PharaohBuildingRepairQueueEntry repair_queue[10])
{
    const int32_t index = (int32_t)buildings[building_id].repair_queue_id - 1;
    if (index >= 0 && index < 10) {
        repair_queue[index].active = 0;
        repair_queue[index].building_id = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046A280. */
const char pharaoh_building_repair_queue_full_message[] =
    "unable to find a repair queue for this shipyard!\n";

void pharaoh_building_repair_queue_add(
    PharaohBuildingTypeRecord *buildings, int32_t building_id,
    PharaohBuildingRepairQueueEntry repair_queue[10],
    PharaohBuildingRepairDebugOutput output_debug, void *user_data)
{
    int32_t index;
    for (index = 0; index < 10; ++index) {
        if (repair_queue[index].active == 0u) {
            buildings[building_id].repair_queue_id = (uint8_t)(index + 1);
            repair_queue[index].active = 1;
            repair_queue[index].building_id = building_id;
            return;
        }
    }
    if (output_debug != 0) {
        output_debug(user_data, pharaoh_building_repair_queue_full_message);
    }
}

/* Complete C translation of Pharaoh.exe 0x004069E0. */
int32_t pharaoh_shipwright_order_rank(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    const PharaohShipwrightOrderRecord *orders)
{
    const PharaohBuildingTypeRecord *building = &buildings[building_id];
    if (building->building_type != BuildingShipwright || building->state != BuildingStateInUse ||
        building->repair_queue_id == 0u) return -1;
    return orders[building->repair_queue_id].rank;
}

/* Complete C translation of Pharaoh.exe 0x00406A30. */
int32_t pharaoh_ship_find_best_dock(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const PharaohShipwrightOrderRecord *orders, int32_t walker_id)
{
    int32_t best_id = 0;
    int32_t best_rank = 200;
    uint32_t best_distance = 100000u;

    /* The native end-address comparison visits building ids 1..3998. */
    for (int32_t id = 1; id < PHARAOH_BUILDING_RECORD_COUNT - 1; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        const int32_t rank = pharaoh_shipwright_order_rank(buildings, id,
            orders);
        uint32_t dx;
        uint32_t dy;
        uint32_t distance;

        if (building->state != BuildingStateInUse || building->building_type != BuildingShipwright ||
            building->num_workers == 0 || rank < 0 || rank > best_rank)
            continue;
        dx = (uint32_t)(int32_t)building->x -
            (uint32_t)(int32_t)walkers[walker_id].x;
        dy = (uint32_t)(int32_t)building->y -
            (uint32_t)(int32_t)walkers[walker_id].y;
        distance = dx * dx + dy * dy;
        if (rank < best_rank || (int32_t)distance < (int32_t)best_distance) {
            best_id = id;
            best_rank = rank;
            best_distance = distance;
        }
    }
    return best_id;
}

/* Complete C translation of Pharaoh.exe 0x004A45D0. */
void pharaoh_transport_assign_dock(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const PharaohShipwrightOrderRecord *orders, int16_t *slot_walkers,
    int32_t selected_walker_id, int32_t walker_id,
    PharaohBuildingTileResolver resolve_tile, void *resolve_context)
{
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const int32_t building_id = pharaoh_ship_find_best_dock(buildings,
        walkers, orders, selected_walker_id);
    int16_t destination_x;
    int16_t destination_y;

    if (building_id <= 0) {
        if (walker->type == WalkerTypeTransport || walker->type == WalkerTypeWarship)
            walker->action_state = TransportShipActionWaitingAtBuilding; /* WarshipActionWaitingAtWharf */
        return;
    }
    if (walker->type == WalkerTypeTransport) walker->action_state = TransportShipActionSailingToDock;
    else if (walker->type == WalkerTypeWarship) walker->action_state = WarshipActionReturningToDock;
    resolve_tile(resolve_context, buildings[building_id].x,
        buildings[building_id].y, buildings[building_id].size,
        &destination_x, &destination_y);
    walker->source_x = walker->x;
    walker->source_y = walker->y;
    walker->direction = walker->previous_direction;
    walker->entertainment_building_id = (int16_t)building_id;
    walker->destination_x = destination_x;
    walker->destination_y = destination_y;
    pharaoh_walker_detach_slot_link(walkers, slot_walkers, walker_id);
}

/* Complete C translation of Pharaoh.exe 0x0040C630. */
void pharaoh_building_toggle_orders_view(PharaohBuildingTypeRecord *buildings,
    int32_t building_id, uint8_t *redraw_requested)
{
    if (buildings[building_id].orders_view == 1)
        buildings[building_id].orders_view = 16;
    else if (buildings[building_id].orders_view == 16)
        buildings[building_id].orders_view = 1;
    *redraw_requested = 1;
}

#define DEFINE_SERVICE_NEED(name, excluded, field) \
int32_t name(const PharaohBuildingTypeRecord *buildings, int32_t id, \
    int32_t enabled) \
{ \
    const PharaohBuildingTypeRecord *building = &buildings[id]; \
    if (building->building_type == (excluded) || building->house_size == 0 || \
        enabled == 0) return 0; \
    return 10 - building->field / 10; \
}

/* Complete C translations of Pharaoh.exe 0x004343A0 and
 * 0x00434510..0x00434750. */
DEFINE_SERVICE_NEED(pharaoh_building_service_need_004343a0, 0xb4, house_water_service)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_00434510, 0x33, house_school_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_00434570, 0x35, house_library_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_004345d0, 0x31, house_dentist_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_00434630, 0x31, house_physician_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_00434690, 0x2e, house_apothecary_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_004346f0, 0x2f, house_mortuary_access)
DEFINE_SERVICE_NEED(pharaoh_building_service_need_00434750, 0xb8, house_courthouse_access)

/* Complete C translations of Pharaoh.exe 0x004340E0 and 0x00434250. */
int32_t pharaoh_building_service_need_004340e0(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    int32_t first_enabled, int32_t second_enabled)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    if (b->building_type == BuildingBooth || b->building_type == BuildingJugglerSchool || b->house_size == 0 ||
        first_enabled + second_enabled == 0) return 0;
    return 10 - b->house_booth_access / 10;
}

int32_t pharaoh_building_service_need_00434250(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    int32_t first_enabled, int32_t second_enabled)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    if (b->building_type == BuildingSenetHouse || b->building_type == BuildingBullfightSchool || b->house_size == 0 ||
        first_enabled + second_enabled == 0) return 0;
    return 10 - b->house_senet_access / 10;
}

/* Complete C translation of Pharaoh.exe 0x004E5A30. */
int32_t pharaoh_building_obelisk_part_number(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    const int32_t parts = b->building_type == BuildingSmallObelisk ? 10 : 18;
    int32_t result = (b->pyramid_work_phase - 0x21) * parts / 0x42 + 1;
    return result < parts ? result : parts;
}

/* Complete C translation of Pharaoh.exe 0x0046F1C0. */
int32_t pharaoh_building_house_tax_income(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    if (b->house_size == 0) return 0;
    return (b->house_tax_income + 5000) / 10000;
}

/* Complete C translations of Pharaoh.exe 0x004C0ED0 and 0x004C5120. */
int32_t pharaoh_building_type_group_index(int32_t type)
{
    switch (type) {
    case 0x3c: case 0x41: return 0;
    case 0x3d: case 0x42: return 1;
    case 0x3e: case 0x43: return 2;
    case 0x3f: case 0x44: return 3;
    case 0x40: case 0x45: return 4;
    default: return -1;
    }
}

int32_t pharaoh_building_group_index(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].building_type) {
    case BuildingTempleOsiris: case BuildingTempleComplexOsiris: return 0;
    case BuildingTempleRa: case BuildingTempleComplexRa: return 1;
    case BuildingTemplePtah: case BuildingTempleComplexPtah: return 2;
    case BuildingTempleSeth: case BuildingTempleComplexSeth: return 3;
    case BuildingTempleBast: case BuildingTempleComplexBast: return 4;
    default: return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434A60. */
int32_t pharaoh_building_type_in_list(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    const int32_t *types)
{
    while (*types != 0) {
        if (buildings[id].building_type == *types) return 1;
        ++types;
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0046D0F0. */
int32_t pharaoh_building_main_part_id(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    return pharaoh_building_follow_link(buildings, id);
}

/* Complete C translation of Pharaoh.exe 0x004EA9C0: the wild animals that
   attack (crocodile, hyena, hippo 82..84 and asp, jackal, scorpion
   102..104). The native result is AL. */
uint8_t WalkerTypeIsDangerousAnimal(int32_t type)
{
    switch (type) {
    case 0x52: case 0x53: case 0x54: case 0x66: case 0x67: case 0x68: return 1;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004EADA0: the boats (fishing
   boat 25, transport 77, warship 78, enemy transport and warship 92/93,
   Egyptian warship and transport 100/101). The native result is AL. */
uint8_t WalkerTypeIsBoat(int32_t type)
{
    switch (type) {
    case 0x19: case 0x4d: case 0x4e: case 0x5c: case 0x5d: case 100: case 0x65: return 1;
    default: return 0;
    }
}
/* Complete C translation of Pharaoh.exe 0x0046FDE0: the tools and building
   types that may be placed on the floodplain. The native result is AL. */
uint8_t BuildingTypeAllowedOnFloodplain(int32_t type)
{
    switch (type) {
    case 5: case 8: case 9: case 0x5a: case 100: case 101: case 102:
    case 103: case 104: case 105: case 196: case 224: return 1;
    default: return 0;
    }
}




/* Complete one-callee C translation of Pharaoh.exe 0x00459240. */
uint32_t pharaoh_building_resource_is_permitted(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    const int16_t *resource_permissions)
{
    /* Native signed-WORD condition(type<106 && type>114) cannot hold;
       BL is zero before the farm query. Both switch destinations then reach
       the same resource flag. Preserve the real child call and flag width. */
    (void)pharaoh_building_is_farm(buildings, building_id);
    return resource_permissions[buildings[building_id].resource_id] != 0;
}

/* Complete C translations of Pharaoh.exe 0x00489880 (the food farms: grain,
   lettuce, pomegranates, chickpeas, figs) and 0x00488080 (all eight farm
   types). The native results are AL. */
uint8_t BuildingIsFoodFarm(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].building_type) {
    case BuildingGrainFarm: case BuildingLettuceFarm: case BuildingPomegranatesFarm: case BuildingChickpeasFarm: case BuildingFigFarm: return 1;
    default: return 0;
    }
}

uint8_t BuildingIsCropFarm(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].building_type) {
    case BuildingBarleyFarm: case BuildingFlaxFarm: case BuildingGrainFarm: case BuildingLettuceFarm: case BuildingPomegranatesFarm: case BuildingChickpeasFarm:
    case BuildingFigFarm: case BuildingHennaFarm: return 1;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434060. */
int32_t pharaoh_building_service_status_00434060(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    int32_t first_enabled, int32_t second_enabled)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    uint8_t status;
    if (b->building_type == BuildingScribalSchool || b->building_type == BuildingLibrary || b->house_size == 0 ||
        first_enabled + second_enabled == 0) return 0;
    status = b->house_education_level;
    if (status == 1) return 8;
    if (status == 2) return 5;
    if (status == 3) return 2;
    return 0;
}

/* Complete C translations of Pharaoh.exe 0x00434150 and 0x004341D0. */
int32_t pharaoh_building_service_need_00434150(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    int32_t first_enabled, int32_t second_enabled, int32_t third_enabled)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    if (b->building_type == BuildingBandstand || b->building_type == BuildingConservatory || b->building_type == BuildingJugglerSchool ||
        b->house_size == 0 ||
        first_enabled + second_enabled + third_enabled == 0) return 0;
    return 10 - b->house_bandstand_access / 10;
}

int32_t pharaoh_building_service_need_004341d0(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    int32_t first_enabled, int32_t second_enabled, int32_t third_enabled)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    if (b->building_type == BuildingPavilion || b->building_type == BuildingConservatory || b->building_type == BuildingDanceSchool ||
        b->house_size == 0 ||
        first_enabled + second_enabled + third_enabled == 0) return 0;
    return 10 - b->house_pavilion_access / 10;
}

/* Complete logical-byte translation of Pharaoh.exe 0x004696B0. */
uint8_t pharaoh_building_type_is_not_monument_group_004696b0(
    const PharaohBuildingTypeRecord *buildings, int32_t id)
{
    switch (buildings[id].building_type) {
    case BuildingPyramid: case BuildingSmallObelisk: case BuildingSphinx: case BuildingSunTemple: case BuildingPyramidEntryTile: case BuildingMortuaryTemple:
    case BuildingCauseway: case BuildingValleyTemple: case BuildingMausoleum: case BuildingAlexandriaLibrary: case BuildingCaesareum: case BuildingLighthouse:
    case BuildingSmallRoyalTomb: case BuildingAbuSimbel: case BuildingMediumRoyalTomb: case BuildingLargeRoyalTomb: case BuildingGrandRoyalTomb: return 0;
    default: return 1;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046F190. */
int32_t pharaoh_building_count_active_type_b6(
    const PharaohBuildingTypeRecord *buildings, int32_t highest_id)
{
    int32_t id, count = 0;
    for (id = 1; id <= highest_id; ++id)
        if (buildings[id].state == BuildingStateInUse && buildings[id].building_type == BuildingWarshipWharf) ++count;
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004E8E80. */
void pharaoh_building_adjust_active_rating_004e8e80(
    PharaohBuildingTypeRecord *buildings, int8_t delta)
{
    int32_t id;
    for (id = 1; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *b = &buildings[id];
        if (b->state == BuildingStateInUse && b->house_size != 0) {
            int32_t value = (int8_t)(uint8_t)(
                (uint8_t)b->house_sentiment + (uint8_t)delta);
            if (value < 0) value = 0;
            if (value > 100) value = 100;
            b->house_sentiment = (int8_t)value;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004EA280: occupied houses whose
   level (type - 10) is at least the given level. Like the native loop it
   also reads id 4000, the record-sized cells right after the pool
   (0x0089B5D8), so the pool must be followed by that native memory. */
int32_t LevelMapGetHouseCountForLevel(
    const PharaohBuildingTypeRecord *buildings, int32_t threshold)
{
    int32_t count=0;
    for(int32_t id=1;id<=PHARAOH_BUILDING_RECORD_COUNT;++id){
        const PharaohBuildingTypeRecord *b=buildings+id;
        if(b->state!=BuildingStateUnused && b->house_size!=0 && b->house_population!=0 &&
            threshold<=(int32_t)b->building_type-10) ++count;
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x00487E60. */
int32_t pharaoh_building_lift_has_water(
    const PharaohBuildingTypeRecord *buildings, int32_t id,
    const uint32_t *terrain, const int32_t first_offsets[4],
    const int32_t second_offsets[4])
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    const uint8_t orientation = b->industry_orientation;
    const int32_t grid_offset = b->grid_offset;
    return (terrain[grid_offset + first_offsets[orientation]] & 4u) != 0 ||
        (terrain[grid_offset + second_offsets[orientation]] & 4u) != 0;
}

/* Complete C translation of Pharaoh.exe 0x00453AF0. */
int32_t pharaoh_house_check_desirability(
    const PharaohBuildingTypeRecord *buildings,
    const PharaohHouseModel *house_models, int32_t id)
{
    const PharaohBuildingTypeRecord *b = &buildings[id];
    const int32_t level = b->subtype;
    const int32_t desirability = b->house_desirability;
    const int32_t evolve = level > 0x12 ? 1000 :
        house_models[level].evolve_desirability;
    if (desirability <= house_models[level].devolve_desirability) return -1;
    return evolve <= desirability;
}

/* Complete C translation of Pharaoh.exe 0x00468530. */
void pharaoh_entertainer_update_show_days(
    const PharaohWalkerQueryRecord *walkers,
    PharaohBuildingTypeRecord *buildings, int32_t walker_id)
{
    const PharaohWalkerQueryRecord *w = &walkers[walker_id];
    PharaohBuildingTypeRecord *b = &buildings[w->entertainment_building_id];
    if (w->type == WalkerTypeJuggler) b->runtime_value_a7 = 0x20;
    else if (w->type == WalkerTypeMusician) b->runtime_value_a8 = 0x20;
    else if (w->type == WalkerTypeDancer) b->venue_show_days_a9 = 0x20;
}

/* Complete C translation of Pharaoh.exe 0x004B55F0. */
int32_t pharaoh_formation_legion_at_building(
    const int16_t *building_id_grid,
    const PharaohBuildingTypeRecord *buildings, int32_t grid_offset)
{
    const int32_t id = building_id_grid[grid_offset];
    if (id <= 0 || buildings[id].state != BuildingStateInUse) return 0;
    if (buildings[id].building_type != BuildingFortGround && buildings[id].building_type != BuildingFort) return 0;
    return buildings[id].formation_id;
}

/* Complete C translation of Pharaoh.exe 0x00452200. */
/* Pharaoh.exe 0x00452200. Each royal tomb job object keeps a material-request
   flag at +0x4C. The native scan marks the tombs that a tomb walker is still
   serving, but it writes those marks into the same array that holds the
   requested flags and tests a second array that is never set. Every flag that
   was requested or is still served is therefore cleared: in effect all four. */
void pharaoh_game_tick_update_tomb_material_requests(
    const PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    uint8_t *small_royal_tomb_request, uint8_t *medium_royal_tomb_request,
    uint8_t *large_royal_tomb_request, uint8_t *grand_royal_tomb_request)
{
    enum {
        WalkerTombWorker = 85,
        SmallRoyalTomb = 229, MediumRoyalTomb = 234,
        LargeRoyalTomb = 235, GrandRoyalTomb = 236
    };
    static const int16_t building_types[4] = {
        SmallRoyalTomb, MediumRoyalTomb, LargeRoyalTomb, GrandRoyalTomb
    };
    uint8_t *const request[4] = {
        small_royal_tomb_request, medium_royal_tomb_request,
        large_royal_tomb_request, grand_royal_tomb_request
    };
    uint8_t marked[4] = { 0, 0, 0, 0 };
    const uint8_t unmarked[4] = { 0, 0, 0, 0 }; /* native [esp+0..3], never set */

    for (int32_t i = 0; i < 4; ++i) if (*request[i] != 0) marked[i] = 1;
    for (int32_t i = 0; i < PHARAOH_WALKER_RECORD_COUNT; ++i) {
        const PharaohWalkerQueryRecord *const walker = &walkers[i];
        if (walker->type != WalkerTombWorker ||
            (walker->action_state != LaborerActionGoingToStorage && walker->action_state != LaborerActionAtStorage &&
             walker->action_state != LaborerActionHaulingToTomb)) {
            continue;
        }
        const int16_t references[2] = {
            walker->related_building_id_5c,
            walker->entertainment_building_id
        };
        for (int32_t reference = 0; reference < 2; ++reference) {
            const int16_t type = buildings[references[reference]].building_type;
            for (int32_t tomb = 0; tomb < 4; ++tomb) {
                if (type == building_types[tomb]) marked[tomb] = 1;
            }
        }
    }
    for (int32_t i = 0; i < 4; ++i)
        if (marked[i] != 0 && unmarked[i] == 0) *request[i] = 0;
}

static int32_t market_food_slot(int32_t resource)
{
    switch (resource) {
    case ResourceGrain: return 0; case ResourceMeat: return 1; case ResourceLettuce: return 2; case ResourceChickpeas: return 3;
    case ResourcePomegranates: return 4; case ResourceFigs: return 5; case ResourceFish: return 6; case ResourceGameMeat: return 7;
    case ResourceBeer: return 8; case ResourcePottery: return 9; case ResourceLinen: return 10; case ResourceLuxuryGoods: return 11;
    default: return -1;
    }
}

/* Complete C translation of Pharaoh.exe 0x004578B0. */
int32_t pharaoh_building_market_max_food_stock(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id,
    const int32_t *resource_ids, int32_t resource_count)
{
    int32_t result = 0;
    if (building_id < 1 ||
        (buildings[building_id].building_type != BuildingBazaar &&
         buildings[building_id].building_type != BuildingBazaarUp)) return 0;
    for (int32_t i = 0; i < resource_count; ++i) {
        if (resource_ids[i] != 0) {
            const int32_t slot = market_food_slot(resource_ids[i]);
            const int32_t value = buildings[building_id].resource_stock[slot];
            if (value > result) result = value;
        }
    }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004579D0. */
int32_t pharaoh_building_market_max_goods_stock(
    const PharaohBuildingTypeRecord *buildings, int32_t building_id)
{
    int32_t result = 0;
    const uint8_t *record;
    if (building_id < 1 ||
        (buildings[building_id].building_type != BuildingBazaar &&
         buildings[building_id].building_type != BuildingBazaarUp)) return 0;
    record = (const uint8_t *)&buildings[building_id];
    for (int32_t offset = 0x66; offset <= 0x6c; offset += 2) {
        const int32_t value = *(const int16_t *)(record + offset);
        if (value > result) result = value;
    }
    return result;
}

/* Complete C translation of Pharaoh.exe 0x004599A0. */
void pharaoh_house_service_decay_tax_collector(
    PharaohBuildingTypeRecord *buildings, int32_t highest_id)
{
    for (int32_t id = 1; id <= highest_id; ++id) {
        if (buildings[id].state == BuildingStateInUse &&
            buildings[id].tax_collector_service != 0) {
            --buildings[id].tax_collector_service;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004583F0. */
void pharaoh_house_population_rebuild_list(
    const PharaohBuildingTypeRecord *buildings, int32_t highest_id,
    int16_t *house_ids, int32_t *house_count)
{
    int32_t count = 0;
    *house_count = 0;
    for (int32_t id = 1; id <= highest_id; ++id) {
        if (buildings[id].state == BuildingStateInUse && buildings[id].house_size != 0) {
            house_ids[count++] = (int16_t)id;
        }
    }
    *house_count = count;
}

/* Complete C translation of Pharaoh.exe 0x00458C30. */
int32_t pharaoh_house_population_closest_with_room(
    const PharaohBuildingTypeRecord *buildings, int32_t highest_id,
    int32_t x, int32_t y, int32_t *distance_x, int32_t *distance_y)
{
    int32_t closest_id = 0;
    int32_t closest_distance = 1000;
    for (int32_t id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        int32_t dx;
        int32_t dy;
        int32_t distance;
        if (building->state != BuildingStateInUse || building->house_size == 0 ||
            building->distance_from_entry <= 0 ||
            building->house_population_room <= 0 ||
            building->immigrant_walker_id != 0) continue;
        dx = building->x < x ? x - building->x : building->x - x;
        *distance_x = dx;
        dy = building->y < y ? y - building->y : building->y - y;
        *distance_y = dy;
        distance = dx < dy ? dy : dx;
        if (distance < closest_distance) {
            closest_distance = distance;
            closest_id = id;
        }
    }
    return closest_id;
}

/* Complete C translation of Pharaoh.exe 0x00458E20. */
int32_t pharaoh_house_population_add(
    PharaohBuildingTypeRecord *buildings,
    const PharaohHouseModel *house_models,
    PharaohHousePopulationPlayerMetrics *player, int32_t requested)
{
    int32_t added = 0;
    int32_t id = player->last_used_house_add;
    for (int32_t attempt = 1; attempt < 4000; ++attempt) {
        PharaohBuildingTypeRecord *building;
        int32_t capacity;
        int16_t population;
        if (requested <= added) return added;
        if (++id > 3999) id = 1;
        building = &buildings[id];
        population = building->house_population;
        if (building->state != BuildingStateInUse || building->house_size == 0 ||
            building->distance_from_entry <= 0 || population <= 0) continue;
        player->last_used_house_add = id;
        capacity = house_models[building->subtype].max_people;
        if (building->house_is_merged != 0) capacity *= 4;
        if (capacity > population) {
            ++added;
            building->house_population = population + 1;
            building->house_population_room =
                (int16_t)(capacity - (population + 1));
        }
    }
    return added;
}

/* Complete C translation of Pharaoh.exe 0x00458F00. */
int32_t pharaoh_house_population_remove(
    PharaohBuildingTypeRecord *buildings,
    PharaohHousePopulationPlayerMetrics *player, int32_t requested)
{
    int32_t removed = 0;
    int32_t id = player->last_used_house_remove;
    for (int32_t attempt = 1; attempt < 16000; ++attempt) {
        PharaohBuildingTypeRecord *building;
        if (requested <= removed) return removed;
        if (++id > 3999) id = 1;
        building = &buildings[id];
        if (building->state != BuildingStateInUse || building->house_size == 0) continue;
        player->last_used_house_remove = (int16_t)id;
        if (building->house_population > 0) {
            ++removed;
            --building->house_population;
        }
    }
    return removed;
}

/* Complete C translation of Pharaoh.exe 0x00458F80. */
int32_t pharaoh_house_population_calculate_types(
    const PharaohBuildingTypeRecord *buildings, int32_t highest_id,
    PharaohHousePopulationPlayerMetrics *player)
{
    int32_t total = 0;
    player->people_in_huts_and_shanties = 0;
    player->people_in_manors_and_up = 0;
    player->people_in_huts = 0;
    player->people_in_residences_and_up = 0;
    for (int32_t id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        const uint8_t state = building->state;
        const int32_t population = building->house_population;
        const int16_t level = building->subtype;
        if (state == 0 || state == 5 || state == 2 || state == 6 ||
            building->house_size == 0) continue;
        total += population;
        if (level < 2) player->people_in_huts += population;
        if (level < 4) player->people_in_huts_and_shanties += population;
        if (level > 9) player->people_in_residences_and_up += population;
        if (level > 13) player->people_in_manors_and_up += population;
    }
    return total;
}




/* Complete C translation of Pharaoh.exe 0x004558B0. */
void pharaoh_buildings_decay_houses_covered(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id)
{
    int32_t id;
    for (id = 1; id <= highest_id; ++id) {
        PharaohBuildingTypeRecord *building = &buildings[id];
        if (building->state == BuildingStateUnused || building->building_type == BuildingMudTower ||
            building->building_type == BuildingBrickTower || building->building_type == BuildingTower)
            continue;
        if (building->houses_covered < 2) building->houses_covered = 0;
        else --building->houses_covered;
    }
}

/* Complete C translation of Pharaoh.exe 0x00455CC0. */
void pharaoh_bazaar_update_supply(
    PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id, const PharaohHouseModel *house_models,
    int32_t bazaar_id, int32_t radius, int32_t *distance_x, int32_t *distance_y)
{
    int32_t id;

    for (id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *house = &buildings[id];
        int32_t dx;
        int32_t dy;
        int32_t level;
        int32_t amount;

        if (house->state != BuildingStateInUse || house->house_size == 0u ||
            house->house_population == 0) continue;
        /* The native reads the bazaar's position for each house it measures
           and leaves both distances in the shared scratch cells. */
        dx = house->x - buildings[bazaar_id].x;
        if (dx < 0) dx = -dx;
        *distance_x = dx;
        dy = house->y - buildings[bazaar_id].y;
        if (dy < 0) dy = -dy;
        *distance_y = dy;
        if ((dx > dy ? dx : dy) > radius) continue;

        level = house->subtype;
        if (level < 19) ++level;
        amount = house_models[level].beer;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaar_id].bazaar_beer_supply = 10;
        amount = house_models[level].pottery;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaar_id].bazaar_pottery_supply = 10;
        amount = house_models[level].linen;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaar_id].bazaar_linen_supply = 10;
        amount = house_models[level].jewelry;
        if (house->size > 1u) amount <<= 2;
        if (amount != 0) buildings[bazaar_id].bazaar_jewelry_supply = 10;
    }
}

/* Complete C translation of Pharaoh.exe 0x0046E7C0. */
void pharaoh_city_ratings_prosperity_cap(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t highest_id, const PharaohHouseModel *house_models,
    int32_t *prosperity_cap)
{
    uint32_t weighted_total = 0;
    int32_t population = 0;
    int32_t id;

    for (id = 1; id <= highest_id; ++id) {
        const PharaohBuildingTypeRecord *building = &buildings[id];
        if (building->state != BuildingStateUnused && building->house_size != 0) {
            const int32_t house_population = building->house_population;
            weighted_total += (uint32_t)house_models[building->subtype].prosperity *
                (uint32_t)house_population;
            population += house_population;
        }
    }
    *prosperity_cap = population > 0 ?
        (int32_t)weighted_total / population : 0;
}

static int32_t house_expansion_neighbour_matches(
    const PharaohHouseExpansionRecord *buildings, int32_t tile_building_id,
    int32_t house_id)
{
    const PharaohHouseExpansionRecord *house = &buildings[house_id];
    const PharaohHouseExpansionRecord *other;
    if (tile_building_id == house_id) return 1;
    other = &buildings[tile_building_id];
    return other->state == BuildingStateInUse && other->house_size != 0 &&
        other->subtype <= house->subtype;
}

/* Complete C translation of Pharaoh.exe 0x0046B480. */
uint32_t pharaoh_building_house_can_expand(
    PharaohHouseExpansionRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const uint32_t *terrain, const int16_t *building_ids,
    const int32_t direction_offsets[4], const int32_t *tile_offsets,
    const int32_t expansion_deltas[8], int32_t building_id,
    int32_t tile_count, int32_t *expansion_x, int32_t *expansion_y)
{
    PharaohHouseExpansionRecord *house = &buildings[building_id];
    int32_t pass;
    for (pass = 0; pass < 3; ++pass) {
        int32_t direction;
        for (direction = 0; direction < 4; ++direction) {
            const int32_t base = house->grid_offset + direction_offsets[direction];
            int32_t count = 0;
            int32_t index;
            for (index = 0; index < tile_count; ++index) {
                const int32_t tile = base + tile_offsets[index];
                const uint32_t flags = terrain[tile];
                if (pass == 0) {
                    if ((flags & 8u) != 0 &&
                        house_expansion_neighbour_matches(buildings,
                            building_ids[tile], building_id)) ++count;
                } else {
                    const uint32_t blocked = flags & 0xeefed77fu;
                    if (blocked == 0) ++count;
                    if ((blocked & 8u) != 0) {
                        if (house_expansion_neighbour_matches(buildings,
                                building_ids[tile], building_id)) ++count;
                    } else if (pass == 2 && (blocked & 0x20u) != 0) {
                        ++count;
                    }
                }
            }
            if (count == tile_count) {
                *expansion_x = house->x + expansion_deltas[direction * 2];
                *expansion_y = house->y + expansion_deltas[direction * 2 + 1];
                return 1;
            }
        }
    }
    house->no_space_to_expand = 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x0046B9E0. */
int32_t pharaoh_building_house_collect_expansion_stock(
    PharaohHouseExpansionRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const uint32_t *terrain, const int16_t *building_ids,
    const int32_t *tile_offsets, int32_t map_origin,
    int32_t expansion_x, int32_t expansion_y,
    int32_t building_id, int32_t tile_count,
    uint32_t stock_totals[12])
{
    int32_t population = 0;
    const int32_t base = map_origin + expansion_y * 228 + expansion_x;
    int32_t slot;
    int32_t index;

    for (slot = 0; slot < 12; ++slot) stock_totals[slot] = 0;
    for (index = 0; index < tile_count; ++index) {
        const int32_t tile = base + tile_offsets[index];
        int32_t donor_id;
        PharaohHouseExpansionRecord *donor;
        if ((terrain[tile] & TerrainFlagBuilding) == 0) continue;
        donor_id = building_ids[tile];
        if (donor_id == building_id) continue;
        donor = &buildings[donor_id];
        if (donor->house_size == 0) continue;
        population += donor->house_population;
        for (slot = 0; slot < 12; ++slot)
            stock_totals[slot] += (uint32_t)(int32_t)donor->inventory[slot];
        donor->house_population = 0;
        donor->state = 5;
    }
    return population;
}

/* Complete C translation of Pharaoh.exe 0x0046B740. */
void pharaoh_building_house_repair_map_position(
    PharaohHouseExpansionRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int16_t *building_ids, int32_t building_id,
    int32_t grid_start, int32_t grid_width, int32_t grid_height,
    int32_t grid_border_size, uint32_t *repair_attempts,
    uint32_t *repair_failures)
{
    PharaohHouseExpansionRecord *house = &buildings[building_id];
    int32_t tile = house->grid_offset;
    int32_t row;

    house->no_space_to_expand = 0;
    if (tile == grid_start + house->y * 228 + house->x &&
        building_ids[tile] == building_id) return;

    ++*repair_attempts;
    tile = grid_start;
    for (row = 0; row < grid_height; ++row) {
        int32_t column;
        for (column = 0; column < grid_width; ++column, ++tile) {
            if (building_ids[tile] == building_id) {
                const int32_t relative = tile - grid_start;
                house->grid_offset = tile;
                house->x = (int16_t)(relative % 228);
                house->y = (int16_t)(relative / 228);
                return;
            }
        }
        tile += grid_border_size;
    }
    house->state = 4;
    ++*repair_failures;
}

static int32_t building_coordinate_difference(int32_t a, int32_t b)
{
    if (a > b) return (int32_t)((uint32_t)a - (uint32_t)b);
    if (a < b) return (int32_t)((uint32_t)b - (uint32_t)a);
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00469A50, adapted from the
 * complete prior LostTomb owner ActorCivic51.c. */
int32_t pharaoh_building_maintenance_get_closest_burning_ruin(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const int16_t *burning_building_ids, int32_t burning_building_count,
    int32_t x, int32_t y, PharaohFireSearchState *search)
{
    int32_t unassigned = 0;
    int32_t assigned = 0;
    int32_t assigned_distance = 10000;
    int32_t index;

    search->best_unassigned_distance = 10000;
    search->search_remaining = 0;
    if (burning_building_count <= 0) return 0;
    search->search_remaining = burning_building_count;
    for (index = 0; index < burning_building_count; ++index) {
        const int32_t building_id = burning_building_ids[index];
        const PharaohBuildingTypeRecord *building = &buildings[building_id];
        int32_t dx, dy, distance;
        if (building->state != BuildingStateInUse || building->building_type != BuildingBurningRuin ||
            building->ruin_has_plague != 0 ||
            building->distance_from_entry == 0) continue;
        dx = building_coordinate_difference(x, building->x);
        dy = building_coordinate_difference(y, building->y);
        search->distance_x = dx;
        search->distance_y = dy;
        distance = dx >= dy ? dx : dy;
        if (building->walker_id4 != 0) {
            if (distance < assigned_distance) {
                assigned_distance = distance;
                assigned = building_id;
            }
        } else if (distance < search->best_unassigned_distance) {
            search->best_unassigned_distance = distance;
            unassigned = building_id;
        }
    }
    if (unassigned == 0 && assigned_distance < 3) return assigned;
    return unassigned;
}

/* Complete C translation of Pharaoh.exe 0x005150A0, reused from the complete
 * prior LostTomb owner CleanGeneratedLeaves65.c. */
uint32_t pharaoh_building_advisor_option_category(uint32_t building_type)
{
    switch (building_type) {
    case BuildingBandstand:
    case BuildingTemplePtah: return 13;
    case BuildingBooth:
    case BuildingSenetHouse:
    case BuildingMonuments:
    case BuildingLibrary:
    case BuildingFortGround:
    case BuildingPoliceStation:
    case BuildingTriumphalArch: return 8;
    case BuildingPavilion:
    case BuildingConservatory:
    case BuildingDanceSchool:
    case BuildingJugglerSchool:
    case BuildingBullfightSchool:
    case BuildingPlaza: return 10;
    case BuildingGardens:
    case BuildingFortCharioteers:
    case BuildingSmallStatue:
    case BuildingDentist:
    case BuildingFort:
    case BuildingMudTower: return 6;
    case BuildingFortArchers:
    case BuildingFortInfantry:
    case BuildingApothecary: return 9;
    case BuildingDistributionCenter:
    case BuildingScribalSchool:
    case BuildingWaterCrossings: return 11;
    default: return 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004F3000, reused from the complete
 * prior LostTomb Laborer54.c owner. */
int32_t pharaoh_laborer_pyramid_set_layout_target(
    PharaohWalkerQueryRecord walkers[PHARAOH_WALKER_RECORD_COUNT],
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t walker_id, int32_t building_id, int32_t pyramid_style,
    const int32_t *mastaba_first_part_by_size,
    const int32_t *pyramid_first_part_by_size)
{
    const int32_t root_id = building_id - buildings[building_id].subtype;
    const uint8_t size = buildings[root_id].pyramid_size_variant;
    /* The tables hold one layout row per size: 0x80 bytes for the mastaba
       (style 5), 0x3C0 bytes for the pyramid. The first DWORD is the part. */
    const int32_t part = pyramid_style == 5 ?
        mastaba_first_part_by_size[size * (0x80 / 4)] :
        pyramid_first_part_by_size[size * (0x3c0 / 4)];
    const int32_t target_id = root_id + part;
    PharaohWalkerQueryRecord *walker = &walkers[walker_id];
    const PharaohBuildingTypeRecord *target = &buildings[target_id];
    walker->destination_x = target->road_access_x;
    walker->destination_y = target->road_access_y;
    walker->destination_grid_offset = target->grid_offset;
    walker->roam_length = 0;
    return target_id;
}

