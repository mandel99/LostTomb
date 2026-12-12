#include "pharaoh/military/shipwright_demand.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/walker/walker_state_ids.h"

enum {
    FISHING_WHARF = 0x4c,
    SHIPWRIGHT = 0x4a,
    TRANSPORT_WHARF = 0xb5,
    WARSHIP_WHARF = 0xb6,
    FISHING_BOAT = 0x19,
    TRANSPORT_SHIP = 0x4d,
    WARSHIP = 0x4e,
    BOAT_ORDER_FOR_CITY = 0x1000
};

static int32_t valid_wharf_boat(PharaohBuildingTypeRecord *b,
    int32_t building_id, const PharaohWalkerQueryRecord *walkers,
    int32_t expected_type)
{
    const int32_t walker_id = b->shipwright_boat_id;
    if (walker_id <= 0) return 0;
    if (walkers[walker_id].state == WalkerStateUnused ||
        (walkers[walker_id].type != expected_type &&
         walkers[walker_id].type != WalkerTypeNone) ||
        walkers[walker_id].building_id != building_id) {
        b->shipwright_boat_id = 0;
        return 0;
    }
    return 1;
}

/* Complete C translation of Pharaoh.exe 0x00460FB0. */
uint8_t pharaoh_shipwright_boat_needed(
    PharaohBuildingTypeRecord *buildings,
    const PharaohWalkerQueryRecord *walkers, int32_t *walker_type)
{
    int32_t wharves[3] = {0, 0, 0};
    int32_t boats[3] = {0, 0, 0};
    int32_t orders[3] = {0, 0, 0};
    for (int32_t id = 1; id < PHARAOH_BUILDING_RECORD_COUNT; ++id) {
        PharaohBuildingTypeRecord *const b = &buildings[id];
        if (b->state != BuildingStateInUse || b->num_workers == 0) continue;
        if (b->building_type == FISHING_WHARF) {
            ++wharves[0];
            boats[0] += valid_wharf_boat(b, id, walkers, FISHING_BOAT);
        } else if (b->building_type == TRANSPORT_WHARF) {
            ++wharves[1];
            boats[1] += valid_wharf_boat(b, id, walkers, TRANSPORT_SHIP);
        } else if (b->building_type == WARSHIP_WHARF) {
            ++wharves[2];
            boats[2] += valid_wharf_boat(b, id, walkers, WARSHIP);
        } else if (b->building_type == SHIPWRIGHT && b->runtime_value_b4 != 0) {
            orders[0] += b->runtime_value_b4 == (BOAT_ORDER_FOR_CITY | FISHING_BOAT);
            orders[1] += b->runtime_value_b4 == (BOAT_ORDER_FOR_CITY | TRANSPORT_SHIP);
            orders[2] += b->runtime_value_b4 == (BOAT_ORDER_FOR_CITY | WARSHIP);
        }
    }
    if (orders[0] + boats[0] < wharves[0]) *walker_type = FISHING_BOAT;
    else if (orders[1] + boats[1] < wharves[1]) *walker_type = TRANSPORT_SHIP;
    else if (orders[2] + boats[2] < wharves[2]) *walker_type = WARSHIP;
    else return 0;
    return 1;
}
