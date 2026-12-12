#include "pharaoh/walker/entertainer_destination.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include <stddef.h>
#include "pharaoh/building/building_state_ids.h"

_Static_assert(sizeof(PharaohBuildingTypeRecord) == 0x108, "building stride");
_Static_assert(offsetof(PharaohBuildingTypeRecord, num_workers) == 0x40, "workers offset");
_Static_assert(offsetof(PharaohWalkerQueryRecord, entertainment_building_id) == 0x5e, "target offset");

static int is_eligible(const PharaohBuildingTypeRecord *b, int16_t first,
    int16_t second, int16_t third)
{
    return b->state == BuildingStateInUse && b->num_workers > 0 && b->building_type != BuildingNone &&
        (b->building_type == first || b->building_type == second || b->building_type == third);
}
static int32_t venue_tile(const PharaohEntertainerDestinationContext *c,
    const PharaohBuildingTypeRecord *b)
{
    return (int32_t)((uint32_t)*c->grid_origin + (uint32_t)b->road_access_x +
        (uint32_t)b->road_access_y * 228u);
}
/* The show-day bytes follow the bazaar supplies (+0xA7..+0xA9). */
static uint8_t show_days(const PharaohBuildingTypeRecord *b, uint8_t type,
    int first_pass)
{
    if (type == WalkerTypeJuggler || (first_pass && (type == WalkerTypeSenetPlayer || type == WalkerTypeZookeeper))) return b->runtime_value_a7;
    if (type == WalkerTypeMusician) return b->runtime_value_a8;
    if (type == WalkerTypeDancer) return b->venue_show_days_a9;
    return 0;
}
/* 0x00467450 */
int32_t pharaoh_entertainer_determine_destination(const PharaohEntertainerDestinationContext *c,
    int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    int16_t first = 0, second = 0, third = 0;
    int32_t id, count, chosen, best = 1000, best_id = 0, distance, tile;
    const PharaohBuildingTypeRecord *b;
    *c->small_list_count = 0;
    /* Dispatch mapping from Ghidra + legacy; the jump table bytes are not in the pack. */
    switch (w->type) {
    case WalkerTypeJuggler: first = 0x1f; /* fall through */
    case WalkerTypeMusician: second = 0x1e; /* fall through */
    case WalkerTypeDancer: third = 0x21; break;
    case WalkerTypeSenetPlayer: first = 0x20; break;
    case WalkerTypeZookeeper: first = 0xe2; break;
    default: return 0;
    }
    *c->candidate_count = 0;
    for (id = 1; id <= *c->highest_building_id; ++id) {
        b = &c->buildings[id];
        if (!is_eligible(b, first, second, third)) continue;
        if (pharaoh_building_follow_link(c->buildings, id) != id) continue;
        if (show_days(b, w->type, 1) != 0) continue;
        tile = venue_tile(c, b);
        count = *c->candidate_count;
        c->candidate_buildings[count] = id;
        c->candidate_tiles[count] = tile;
        *c->candidate_count = count + 1;
    }
    count = *c->candidate_count;
    if (count != 0) {
        if (count < 1) return 0;
        chosen = c->add_route_to_closest(c->user_data, walker_id, c->candidate_tiles, count);
        /* Native EAX reads 0x00972530 + 4*chosen: building, not tile. */
        return chosen > 0 ? c->candidate_buildings[chosen - 1] : 0;
    }
    pharaoh_map_routing_entertainer_distances(c->routing, w->x, w->y);
    for (id = 1; id <= *c->highest_building_id; ++id) {
        b = &c->buildings[id];
        if (!is_eligible(b, first, second, third)) continue;
        if (pharaoh_building_follow_link(c->buildings, id) != id) continue;
        distance = c->routing->distance[venue_tile(c, b)];
        distance = (int32_t)((uint32_t)distance + show_days(b, w->type, 0));
        /* Native does not exclude distance zero, and ties keep the first ID. */
        if (distance < best) { best = distance; best_id = id; }
    }
    if (best >= 1000) return 0;
    w->entertainment_building_id = (int16_t)best_id;
    b = &c->buildings[best_id];
    w->destination_x = b->road_access_x;
    w->destination_y = b->road_access_y;
    return best_id;
}
