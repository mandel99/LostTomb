#include "pharaoh/rendering/minimap_native_metrics.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/commerce/storage_queries.h"

#include <string.h>

static bool farm_face_is_visible(const PharaohMinimapNativeMetrics *context,
    int32_t building_id)
{
    uint8_t expected;
    if (!pharaoh_building_is_farm(context->buildings, building_id)) return true;
    switch (*context->view_orientation) {
    case 0: expected = 0x50; break;
    case 2: expected = 0x40; break;
    case 4: expected = 0x42; break;
    case 6: expected = 0x52; break;
    default: return true;
    }
    return context->map_edge[*context->current_map_cell] == expected;
}

/* Complete C translation of Pharaoh.exe 0x00433C90. */
int32_t pharaoh_minimap_fire_risk_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id)
{
    const PharaohBuildingTypeRecord *building = &context->buildings[building_id];
    if (building->building_type == BuildingFirehouse || building->building_type == BuildingBurningRuin ||
        !farm_face_is_visible(context, building_id)) return 0;
    return building->fire_risk / 100;
}

/* Complete C translation of Pharaoh.exe 0x00433D50. */
int32_t pharaoh_minimap_damage_risk_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id)
{
    const PharaohBuildingTypeRecord *building = &context->buildings[building_id];
    *context->active_sprite_image = context->map_image[*context->current_map_cell];
    if (building->building_type == BuildingArchitectPost ||
        !farm_face_is_visible(context, building_id)) return 0;
    return building->damage_risk / 100;
}

/* Complete C translation of Pharaoh.exe 0x004347B0. */
int32_t pharaoh_minimap_tax_income_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id)
{
    const PharaohBuildingTypeRecord *building = &context->buildings[building_id];
    uint32_t total = 0;
    if (building->house_size == 0) return 0;
    for (int32_t index = 0; index < 3; ++index)
        total += (uint32_t)context->active_tax_building_counts[index];
    for (int32_t index = 0; index < 2; ++index)
        total += (uint32_t)context->active_tax_building_counts_2[index];
    if (total == 0) return 0;
    return pharaoh_building_house_tax_income(context->buildings, building_id) / 25;
}

static bool delivery_walker_is_active(const PharaohMinimapNativeMetrics *context,
    int32_t walker_id)
{
    const PharaohWalkerQueryRecord *walker;
    if (walker_id == 0) return false;
    walker = &context->walkers[walker_id];
    return walker->type == WalkerTypeDeliveryMan && walker->action_state == CartPusherActionWaiting &&
        walker->reserved_066[0] != 0;
}

static bool type_uses_idle_delivery_rule(int32_t type)
{
    switch (type) {
    case 0x20: case 0x2f: case 0x33: case 0x35: case 0x4a: case 0x71:
    case 0xb1: case 0xb2: case 0xbb: case 0xbc: case 0xbd: case 0xc2:
    case 0xcb: case 0xcc: case 0xcd: case 0xe2: case 0xe7: case 0xe8:
    case 0xe9:
        return true;
    default:
        return type >= 0x6e && type <= 0x72;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434820. */
bool pharaoh_minimap_storage_delivery_missing(
    PharaohMinimapNativeMetrics *context, int32_t building_id)
{
    PharaohBuildingTypeRecord *building = &context->buildings[building_id];
    bool set_missing = false;

    if (building->house_size != 0) return false;
    if (building->building_type == BuildingWell || building->building_type == BuildingWaterSupply) {
        set_missing = building->farm_water_access == 0;
    } else if (pharaoh_building_is_farm(context->buildings, building_id) ||
        (building->building_type >= BuildingStoneQuarry && building->building_type <= BuildingClayPit)) {
        set_missing = delivery_walker_is_active(context, building->walker_id);
    } else if (type_uses_idle_delivery_rule(building->building_type)) {
        set_missing = delivery_walker_is_active(context, building->walker_id) ||
            building->loads_stored_render <= 0; /* native +0x3C */
    }
    if (set_missing) building->native_c3 = 1;
    return building->native_c3 != 0;
}

static int32_t resource_height_from_amount(int32_t amount)
{
    /* The EXE multiplies by the 0x39A3D70A single and by -9 at the process
     * x87 precision (control word 0x027F, 53 bits: binary64 rounding), and
     * 0x0056133C truncates to a QWORD whose low DWORD is used. */
    const double scaled = (double)amount * (double)0.0003125f * -9.0;
    const int32_t truncated = (int32_t)(uint32_t)(uint64_t)(int64_t)scaled;
    const int32_t level = (int32_t)(4u - (uint32_t)truncated);
    return level < 10 ? level : 9;
}

/* Complete C translation of Pharaoh.exe 0x00433AE0. The two raw stock views
 * retain the native index expression (building*0x84 + selector):
 * 0x84 int16 values are one 264-byte building record. */
int32_t pharaoh_minimap_resource_height(
    const PharaohMinimapNativeMetrics *context, int32_t building_id,
    int32_t resource, int32_t slot)
{
    const PharaohBuildingTypeRecord *building = &context->buildings[building_id];
    const uint32_t base = (uint32_t)building_id * 0x84u;
    int32_t amount;

    switch (building->building_type) {
    case BuildingBazaar: case BuildingBazaarUp:
        amount = context->stock_values_799a2e[base + (uint32_t)slot];
        break;
    case BuildingGranary: case BuildingGranaryUp:
        amount = context->stock_values_799a2e[base + (uint32_t)resource];
        break;
    case BuildingStorageYard: case BuildingStorageYardUp:
        amount = pharaoh_storageyard_resource_amount(
            context->buildings, building_id, resource);
        break;
    case BuildingStorageRoom:
        amount = pharaoh_storageyard_resource_amount(context->buildings,
            pharaoh_building_follow_link(context->buildings, building_id), resource);
        break;
    default:
        if (building->house_size == 0) return 0;
        amount = context->house_stock_values_799a2c[
            base + (uint32_t)slot] * 4;
        break;
    }
    return resource_height_from_amount(amount);
}
