#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/runtime/display_mode_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/percentage_scale.h"

/* Complete one-callee C translation of Pharaoh.exe 0x0045CE90. */
int32_t pharaoh_granary_resource_to_send(
    const PharaohGranaryDispatchBuilding buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBuildingModelRecord models[PHARAOH_BUILDING_MODEL_RECORD_COUNT],
    const PharaohBuildingStorageRecord storage[PHARAOH_BUILDING_STORAGE_COUNT],
    int32_t building_id, int32_t wanted)
{
    const PharaohGranaryDispatchBuilding *building = &buildings[building_id];
    const uint8_t *modes = storage[building->storage_id].resource_state;
    int32_t resource;
    if (pharaoh_scale_value_to_percent(building->num_workers,
        models[building->building_type].laborers).value < 50) {
        return -1;
    }
    if (wanted != 0) {
        for (resource = 1; resource <= 8; ++resource) {
            if (modes[resource] == 2u) return 0;
        }
    }
    for (resource = 1; resource <= 8; ++resource) {
        if (modes[resource] == 3u &&
            building->resource_stored[resource] != 0) {
            return resource;
        }
    }
    return -1;
}

/* Complete one-callee C translation of Pharaoh.exe 0x0046B0E0. */
void pharaoh_building_storage_clear_all(
    PharaohBuildingStorageRecord storage[PHARAOH_BUILDING_STORAGE_COUNT])
{
    pharaoh_memory_fill_bytes((uint32_t *)(void *)storage,
        (uint32_t)(sizeof(*storage) * PHARAOH_BUILDING_STORAGE_COUNT), 0);
}

/* Complete C translation of Pharaoh.exe 0x004611D0. */
void pharaoh_storage_choose_wanted(int32_t first_percent,
    int32_t second_percent, int32_t count, uint8_t *first_slot,
    uint8_t *second_slot, uint32_t *action)
{
    if (count == 0) {
        *first_slot = 0;
        *second_slot = 0;
        *action = 0;
    } else if (count == 1) {
        *second_slot = 1;
        if (first_percent < 50) {
            *first_slot = 1;
            *action = 2;
        } else if (first_percent < 100) {
            *first_slot = 0;
            *action = 1;
        } else {
            *first_slot = 0;
            *action = 0;
        }
    } else {
        if (first_percent > 100 && second_percent > 100) {
            *action = 0;
            *second_slot = 0;
            *first_slot = 0;
        }
        if (first_percent < 50 && second_percent > 100) {
            *action = 2;
            *second_slot = 1;
            *first_slot = 1;
        }
        if (first_percent < 100) {
            if (second_percent > 100) {
                *action = 1;
                *second_slot = 1;
                *first_slot = 0;
            }
            if (second_percent < 100) {
                *action = 2;
                *second_slot = 0;
                *first_slot = 1;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x0045D570. */
int32_t pharaoh_storageyard_get_space_info(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id)
{
    int32_t step;
    int32_t unfinished = 0;
    int32_t total = 0;

    for (step = 0; step < 8; ++step) {
        building_id = buildings[building_id].next_storage_building_id;
        if (building_id < 1) return 0;
        if (buildings[building_id].subtype == 0) ++unfinished;
        else total += buildings[building_id].storage_link_amount;
    }
    if (unfinished > 0) return 0;
    return total < 3200 ? 2 : 1;
}

/* Complete C translation of Pharaoh.exe 0x0045D510. The root record links
 * to at most eight storage-bay building records through native offset 0x3a. */
int32_t pharaoh_storageyard_resource_amount(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t building_id, int32_t resource)
{
    int32_t slot;
    int32_t total = 0;
    for (slot = 0; slot < 8; ++slot) {
        building_id = buildings[building_id].next_storage_building_id;
        if (building_id < 1) return 0;
        if (buildings[building_id].subtype != 0 &&
            buildings[building_id].subtype == resource) {
            total += buildings[building_id].loads_stored_render;
        }
    }
    return total;
}

/* Complete C translation of Pharaoh.exe 0x0045BB30. */
int32_t pharaoh_storage_count_wanted(int32_t first, int32_t second)
{
    return (first != 0) + (second != 0);
}

/* Complete full-EAX zero-callee C translation of Pharaoh.exe 0x00496550. */
uint32_t pharaoh_buyer_food_loads_granary(
    const PharaohBazaarStockRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t actor, int32_t resource, int32_t bazaar_id, int32_t source_id,
    int32_t committed, int32_t category)
{
    const int32_t limit = category == 0 ? 800 : 600;
    const int32_t need = limit - buildings[bazaar_id].resource_amounts[category]
        - committed;
    int32_t stock;
    uint32_t capacity;
    uint32_t loads;
    (void)actor;
    if (need < 1) return 0;
    capacity = (uint32_t)(need / 100 + 1);
    stock = buildings[source_id].resource_amounts[resource];
    if (stock >= 800) loads = 8;
    else if (stock >= 100) loads = (uint32_t)(stock / 100);
    else loads = stock > 0 ? 1u : 0u;
    if ((int32_t)capacity < (int32_t)loads) loads = capacity;
    return (int32_t)loads > 0 ? loads : 0;
}

static uint32_t storageyard_load_count(int32_t need, int32_t stock,
    int32_t maximum_loads)
{
    int32_t capacity;
    int32_t loads;
    if (need < 1) return 0;
    capacity = need / 100 + 1;
    if (stock >= maximum_loads * 100) loads = maximum_loads;
    else if (stock >= 100) loads = stock / 100;
    else loads = stock > 0 ? 1 : 0;
    if (capacity < loads) loads = capacity;
    return loads > 0 ? (uint32_t)loads : 0u;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004963B0. */
uint32_t pharaoh_buyer_goods_loads_storageyard(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBazaarStockRecord bazaars[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t resource, int32_t bazaar_id, int32_t source_id,
    int32_t committed, int32_t category)
{
    const int32_t need = 400 - bazaars[bazaar_id].resource_amounts[category]
        - committed;
    const int32_t stock = pharaoh_storageyard_resource_amount(
        buildings, source_id, resource);
    return storageyard_load_count(need, stock, 4);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00496460. */
uint32_t pharaoh_buyer_food_loads_storageyard(
    const PharaohBuildingTypeRecord buildings[PHARAOH_BUILDING_RECORD_COUNT],
    const PharaohBazaarStockRecord bazaars[PHARAOH_BUILDING_RECORD_COUNT],
    int32_t resource, int32_t bazaar_id, int32_t source_id,
    int32_t committed, int32_t category)
{
    const int32_t stock = pharaoh_storageyard_resource_amount(
        buildings, source_id, resource);
    const int32_t limit = category == 0 ? 800 : 600;
    const int32_t need = limit - bazaars[bazaar_id].resource_amounts[category]
        - committed;
    return storageyard_load_count(need, stock, 8);
}

/* Complete C translation of Pharaoh.exe 0x0045B490. */
int32_t pharaoh_storage_image_level(int32_t amount)
{
    if (amount == 400) return 3;
    if (amount >= 300 && amount < 400) return 2;
    if (amount >= 200 && amount < 300) return 1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00502780. */
int32_t pharaoh_storage_orders_visible_rows(int32_t display_mode)
{
    if (display_mode == DisplayMode640x480) return 15;
    if (display_mode == DisplayMode800x600) return 21;
    if (display_mode == DisplayMode1024x768) return 24;
    return 10;
}

/* Complete C translation of Pharaoh.exe 0x0040C6B0. */
void pharaoh_storage_orders_scroll(uint32_t direction, int32_t display_mode,
    int32_t resource_count, int32_t *scroll, uint8_t *redraw_requested)
{
    int32_t visible_rows;

    if (direction == 0u) {
        --*scroll;
        if (*scroll < 1) {
            *scroll = 1;
            *redraw_requested = 1;
            return;
        }
    } else {
        ++*scroll;
        visible_rows = pharaoh_storage_orders_visible_rows(display_mode);
        if (resource_count < visible_rows - 1 + *scroll) {
            visible_rows = pharaoh_storage_orders_visible_rows(display_mode);
            *scroll = resource_count - visible_rows + 1;
        }
    }
    *redraw_requested = 1;
}

/* Complete C translation of Pharaoh.exe 0x00406460. */
void pharaoh_storage_orders_adjust_limit(PharaohStorageLimitState *state)
{
    int32_t visible_rows;
    int32_t resource;
    int32_t limit_index;
    int32_t limit;
    uint8_t policy;
    int16_t *limits;
    bool redraw_first;

    if (*state->orders_scroll == 0) {
        *state->orders_scroll = 1;
    } else {
        visible_rows = pharaoh_storage_orders_visible_rows(
            state->display_mode);
        if (visible_rows < *state->orders_scroll) {
            visible_rows = pharaoh_storage_orders_visible_rows(
                state->display_mode);
            *state->orders_scroll =
                state->storage_resource_count - visible_rows + 1;
        }
    }

    if (state->building_type == BuildingStorageYard || state->building_type == BuildingStorageYardUp) {
        resource = state->storage_resources[
            *state->orders_scroll + state->row - 1];
    } else {
        resource = state->food_resources[state->row];
    }

    if (state->action != 0u && state->action != 1u) {
        *state->redraw_requested = 1;
        return;
    }

    policy = state->accept_modes[
        state->owner * PHARAOH_STORAGE_ACCEPT_MODE_STRIDE + resource];
    limit_index = state->owner * PHARAOH_STORAGE_RESOURCE_SLOTS + resource;
    limits = policy == 0u ? state->policy_zero_limits :
        state->policy_other_limits;
    limit = limits[limit_index];
    redraw_first = policy == 0u;

    if (state->action == 1u) {
        limit -= 800;
        if (limit < 800) {
            limit = 800;
            redraw_first = true;
        }
    } else {
        limit += 800;
        if (limit > 3200) limit = 3200;
    }

    if (redraw_first) {
        *state->redraw_requested = 1;
        limits[limit_index] = (int16_t)limit;
    } else {
        limits[limit_index] = (int16_t)limit;
        *state->redraw_requested = 1;
    }
}
