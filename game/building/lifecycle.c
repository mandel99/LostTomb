#include "pharaoh/building/lifecycle.h"
#include "pharaoh/map/terrain_flags.h"

#include <string.h>

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/monuments/stages.h"
#include "pharaoh/population/age_counts.h"
#include "pharaoh/ui/window_state_actions.h"
#include "pharaoh/walker/walker_type_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/building_state_ids.h"

enum {
    TOOL_UNDO_BUILD = 9
};

_Static_assert(sizeof(PharaohLifecycleWalker) == sizeof(PharaohWalkerQueryRecord) &&
    sizeof(PharaohLifecycleBuilding) == sizeof(PharaohBuildingTypeRecord),
    "lifecycle views cover the shared records");

static PharaohLifecycleCity *current_city(const PharaohLifecycleContext *c)
{
    return &c->cities[*c->current_player];
}

/* 0x004F6950 (__thiscall): remove the first occurrence of value. The
   native returns its result in AL only. */
uint8_t pharaoh_dynamic_queue_remove_value(PharaohDynamicQueueHeader *queue, int32_t value)
{
    int32_t index = queue->head;
    int32_t scanned = 0;

    if (queue->count > 0) {
        do {
            if (queue->items[index] == value) {
                break;
            }
            ++index;
            pharaoh_dynamic_queue_wrap_index(queue, &index);
            ++scanned;
        } while (scanned < queue->count);
    }
    if (scanned == queue->count) {
        return 0;
    }
    for (; scanned < queue->count - 1; ++scanned) {
        int32_t next = index + 1;
        pharaoh_dynamic_queue_wrap_index(queue, &next);
        queue->items[index] = queue->items[next];
        ++index;
        pharaoh_dynamic_queue_wrap_index(queue, &index);
    }
    --queue->tail;
    --queue->count;
    pharaoh_dynamic_queue_wrap_index(queue, &queue->tail);
    return 1;
}

/* 0x004A43A0: AL result. */
__declspec(noinline) uint8_t pharaoh_walker_leave_dock_queue(PharaohLifecycleContext *c, int32_t walker_id)
{
    const uint8_t queue_id =
        c->buildings[c->walkers[walker_id].destination_building].dock_queue_id;
    if (queue_id == 0 || queue_id >= 10) {
        return 0;
    }
    (void)pharaoh_dynamic_queue_remove_value(&c->dock_queues[queue_id].queue, walker_id);
    return 1;
}

static int32_t workshop_resource_for_kind(int16_t kind)
{
    switch (kind) {
    case 1: return 0x10;  case 3: return 0x18;  case 4: return 0x14;  case 5: return 0x0b;
    case 6: return 0x19;  case 7: return 0x0c;  case 8: return 0x0a;  case 9: return 0x0e;
    case 10: return 0x12; case 11: return 0x16; case 12: return 0x17; case 13: return 0x09;
    case 14: return 0x1c; case 15: return 0x15; case 16: return 0x11; case 17: return 0x1d;
    case 18: return 0x1e; case 20: return 0x20; case 21: return 0x02; case 22: return 0x08;
    case 23: return 0x1f; case 24: return 0x0d; case 25: return 0x21; case 26: return 0x22;
    default: return -1;
    }
}

static int is_industry_target(int16_t type)
{
    if (type >= BuildingBrewery && type <= BuildingPotter) {
        return 1;
    }
    switch (type) {
    case BuildingSenetHouse: case BuildingMortuary: case BuildingScribalSchool: case BuildingLibrary: case BuildingShipwright: case BuildingJeweler: case BuildingCarpentersGuild: case BuildingBricklayersGuild:
    case BuildingVillagePalaceUp: case BuildingTownPalaceUp: case BuildingCityPalace: case BuildingCattleRanch: case BuildingPapyrusMaker: case BuildingBrickworks: case BuildingChariotMaker: case BuildingZoo:
    case BuildingArtisansGuild: case BuildingLampMaker: case BuildingPaintMaker:
        return 1;
    default:
        return 0;
    }
}

static int walker_has_no_home_cleanup(uint8_t type)
{
    switch (type) {
    case WalkerTypeExplosion: case WalkerTypeStandardBearer: case WalkerTypeArrow: case WalkerTypeJavelin: case WalkerTypeBolt: case WalkerTypeSpear: case WalkerTypeSeagulls: case WalkerTypeBirds:
    case WalkerTypeCrocodile: case WalkerTypeAntelope: case WalkerTypeHippo: case WalkerTypeHyena: case WalkerTypeLion: case WalkerTypeScorpion: case WalkerTypeAsp: case WalkerTypeMummy:
    case WalkerTypeDeliveryBoy: case WalkerTypeScribe:
        return 1;
    default:
        return 0;
    }
}

/* Walker-type specific cleanup before the shared tail; returns when done. */
static void release_walker_links(PharaohLifecycleContext *c, int32_t id)
{
    PharaohLifecycleWalker *w = &c->walkers[id];
    PharaohLifecycleCity *city = current_city(c);
    const uint8_t type = w->type;
    int32_t home;

    if (type == WalkerTypeKingdomSoldier) {
        ++current_city(c)->rescued_count;
    }
    if (type == WalkerTypeEnemyWarship || type == WalkerTypeEgyptianWarship) {
        --city->boats_out;
    }
    if ((type == WalkerTypeEnemyTransport || type == WalkerTypeEgyptianTransport || type == WalkerTypeTransport) && w->formation_slot != 0) {
        c->formations[w->formation_slot].mounted_walker = 0;
    }
    if (type == WalkerTypeCitizen || type == WalkerTypeBazaarBuyer) {
        if (w->home_building != 0) {
            c->buildings[w->home_building].walker_id2 = 0;
        }
        return;
    }
    if (type == WalkerTypeWarship || type == WalkerTypeTransport) {
        (void)pharaoh_walker_leave_dock_queue(c, id);
        return;
    }
    if (type == WalkerTypeBallista) {
        c->buildings[w->home_building].walker_id4 = 0;
        return;
    }
    if (walker_has_no_home_cleanup(type)) {
        return;
    }
    if (type == WalkerTypeLumberjack || type == WalkerTypeReedGatherer ||
        (type == WalkerTypeHunter && c->buildings[w->home_building].recruit_count != 0)) {
        --c->buildings[w->home_building].recruit_count;
        return;
    }
    if (type == WalkerTypePlaguedCitizen) {
        city->priests_out = city->priests_out < 1 ? 0 : city->priests_out - 1;
        return;
    }
    if (type >= WalkerTypeJuggler && type <= WalkerTypeDancer) {
        c->buildings[w->home_building].supply_9e[type - WalkerTypeJuggler] = 0;
        return;
    }
    if (type == WalkerTypeLaborer) {
        const int16_t building = w->destination_building;
        if (pharaoh_building_is_floodplain_farm(c->industry, building) != 0) {
            c->buildings[building].runtime_value_b4 = 0;
        }
        return;
    }
    home = w->home_building;
    if (type == WalkerTypeDocker) {
        for (int32_t slot = 0; slot < 3; ++slot) {
            if (c->buildings[home].worker_slots[slot] == id) {
                c->buildings[home].worker_slots[slot] = 0;
            }
        }
        return;
    }
    if (home == 0) {
        return;
    }
    if (c->buildings[home].walker_id == id) {
        c->buildings[home].walker_id = 0;
    } else if (c->buildings[home].walker_id_b6 == id) {
        c->buildings[home].walker_id_b6 = 0;
    }
    if (type != WalkerTypeDeliveryMan && type != WalkerTypeWarehouseman) {
        return;
    }
    {
        /* Native reads the global current walker, not the deleted one, here. */
        const PharaohLifecycleWalker *current = &c->walkers[*c->current_walker_id];
        PharaohLifecycleBuilding *target = &c->buildings[w->destination_building];
        if (is_industry_target(target->type) && current->cargo != 0) {
            const int32_t resource = workshop_resource_for_kind(
                c->buildings[current->destination_building].second_resource);
            if (target->type == BuildingBrickworks && (int32_t)w->resource == resource) {
                --target->carts_matching;
            } else {
                --target->carts_pending;
            }
            return;
        }
        target = &c->buildings[current->destination_building];
        if (target->type == BuildingGranary && current->cargo != 0) {
            --target->carts_pending;
            target->carts_matching = (int16_t)(target->carts_matching - current->cargo);
        }
    }
}

/* 0x004B4980 */
__declspec(noinline) void pharaoh_walker_delete(PharaohLifecycleContext *c, int32_t walker_id)
{
    PharaohLifecycleWalker *w = &c->walkers[walker_id];

    release_walker_links(c, walker_id);
    if (w->route_slot != 0) {
        PharaohLifecycleRoute *route = &c->routes[w->route_slot];
        route->trader_active = 0;
        for (int32_t slot = 0; slot < 3; ++slot) {
            if (route->trader_walkers[slot] == walker_id) {
                route->trader_walkers[slot] = 0;
                break;
            }
        }
    }
    if (w->boat_slot != 0) {
        c->boat_slots[w->boat_slot].active = 0;
    }
    if (w->immigrant_home != 0) {
        c->buildings[w->home_building].immigrant_walker_id = 0;
    }
    pharaoh_walker_detach_slot_link((PharaohWalkerQueryRecord *)(void *)c->walkers,
        c->slot_walkers, walker_id);
    pharaoh_walker_detach_from_tile(c->tile_chain, walker_id);
    memset(w, 0, sizeof(*w));
}

/* 0x004F4AE0 */
__declspec(noinline) void pharaoh_monument_unlink(PharaohLifecycleContext *c, int32_t building_id)
{
    PharaohLifecycleCity *city;
    int32_t slot = 0;

    if (c->buildings[building_id].monument_link != 0) {
        return;
    }
    city = current_city(c);
    while (city->monument_ids[slot] != building_id) {
        if (++slot > 2) {
            return;
        }
    }
    current_city(c)->monument_state[slot] = 0;
    if (c->buildings[building_id].type == BuildingSmallObelisk || c->buildings[building_id].type == BuildingLargeObelisk) {
        pharaoh_scene_load_obelisk_library(c->monument_assets, slot);
    }
    pharaoh_city_clear_monument_building_id(current_city(c)->monument_ids, building_id, slot);
}

/* 0x004E5830 */
__declspec(noinline) void pharaoh_monument_unlink_thunk(PharaohLifecycleContext *c, int32_t building_id)
{
    pharaoh_monument_unlink(c, building_id);
}

/* 0x004B82E0 */
__declspec(noinline) void pharaoh_formation_clear(PharaohLifecycleContext *c, int32_t formation_id)
{
    PharaohLifecycleFormation *formation;

    if (formation_id <= 0) {
        return;
    }
    formation = &c->formations[formation_id];
    if (formation->in_use == 0) {
        return;
    }
    if (formation->walker_slot_40 != 0) {
        pharaoh_walker_delete(c, formation->walker_slot_40);
    }
    pharaoh_memory_fill_bytes((uint32_t *)(void *)formation, sizeof(*formation), 0);
    pharaoh_formation_calculate_legion_totals((PharaohFormationTotalsRecord *)(void *)c->formations,
        (const PharaohWalkerQueryRecord *)(const void *)c->walkers, c->legion_count,
        c->last_legion_id, c->kind13_count);
}

/* 0x004C0920: clear a 13x13 oriented monument footprint and refresh the area. */
__declspec(noinline) void pharaoh_monument_area_clear(PharaohLifecycleContext *c, int32_t building_id)
{
    const PharaohLifecycleGrids *g = &c->grids;
    const PharaohLifecycleBuilding *b = &c->buildings[building_id];
    const uint32_t orientation = b->orientation;
    const int32_t x0 = b->x + g->corner_offsets[(int32_t)orientation >> 1][0];
    const int32_t y0 = b->y + g->corner_offsets[(int32_t)orientation >> 1][1];
    const PharaohLifecycleMaskCell *cell = g->mask;
    int32_t row_x = x0, row_y = y0;
    int32_t x1 = 0, y1 = 0;

    /* The mask table holds 91 cells: 7 rows of 13 (native stops past 0x005E00CB). */
    for (int32_t row = 0; row < 7; ++row) {
        int32_t down = y0, across = x0;
        for (int32_t column = 0; column < 13; ++column, ++cell, --down, ++across) {
            int32_t tx, ty, tile;
            if (orientation == 0) {
                x1 = x0 + 13; y1 = y0 + 7; ty = row_y; tx = across;
            } else if (orientation == 2) {
                x1 = x0 - 7; y1 = y0 - 13; tx = row_x; ty = down;
            } else if (orientation == 4) {
                x1 = x0 - 13; y1 = y0 - 7;
                ty = row_x + (y0 - x0); tx = (x0 - y0) + down;
            } else {
                x1 = x0 + 7; y1 = y0 + 13;
                ty = across + (y0 - x0); tx = row_y + (x0 - y0);
            }
            tile = *g->grid_start + ty * 0xe4 + tx;
            if (cell->used == 0) {
                continue;
            }
            if (building_id != 0) {
                if (g->building_ids[tile] != building_id &&
                    pharaoh_building_follow_link((const PharaohBuildingTypeRecord *)(const void *)c->buildings,
                        g->building_ids[tile]) != building_id) {
                    continue;
                }
                if (b->type != BuildingBurningRuin) {
                    g->building_types[tile] = (uint8_t)b->type;
                }
            }
            {
                const uint32_t terrain = g->terrain[tile];
                g->footprint[tile] &= 0xe0;
                g->building_ids[tile] = 0;
                g->grid_a9cc1c[tile] = 0;
                g->edge[tile] = (uint8_t)((g->edge[tile] & 0xc0) | 0x40);
                g->grid_adc36c[tile] = 0;
                g->terrain[tile] = terrain & ~(uint32_t)TerrainFlagBuilding;
                g->grid_ae8e7c[tile] = 0;
                if ((terrain & TerrainFlagWater) == 0 || (terrain & TerrainFlagFloodplain) != 0) {
                    g->images[tile] = (uint32_t)(g->random[tile] & 7) + *g->land_image_base;
                    g->terrain[tile] = terrain & (TerrainMaskKeptOnClear|(uint32_t)TerrainFlagWater);
                } else {
                    g->terrain[tile] = terrain & TerrainFlagWater;
                    pharaoh_map_set_water_image(c->surface, tx, ty, 1);
                }
            }
        }
        --row_x;
        ++row_y;
    }
    pharaoh_map_refresh_road_region(c->surface, x0, y0, x1, y1);
    pharaoh_map_refresh_empty_region(c->surface, x0, y0, x1, y1, 0, 0);
    pharaoh_map_refresh_meadow(c->surface, x0, y0, x1, y1);
    pharaoh_map_refresh_floodplain(c->surface, x0, y0, x1, y1);
    pharaoh_map_refresh_water(c->surface, x0, y0, x1, y1, 1);
    pharaoh_map_refresh_marshland(c->surface, x0, y0, x1, y1);
    pharaoh_map_refresh_rubble(c->surface, x0, y0, x1, y1);
    *c->redraw_requested = 1;
}

static void refresh_after_monument(PharaohLifecycleContext *c)
{
    pharaoh_map_refresh_all_tiles(c->surface);
    *c->redraw_requested = 1;
}

/* 0x0046AC50: detach every global reference to a building before it is wiped. */
__declspec(noinline) void pharaoh_building_release_links(PharaohLifecycleContext *c, int32_t building_id)
{
    PharaohLifecycleBuilding *b = &c->buildings[building_id];
    PharaohLifecycleCity *city;
    int32_t type;
    int16_t expected = -1;

    if (b->storage_slot != 0) {
        const uint8_t slot = b->storage_slot;
        b->storage_slot = 0;
        c->storage_slots[slot].active = 0;
    }
    if (b->ferry_slot != 0) {
        const uint8_t slot = b->ferry_slot;
        b->ferry_slot = 0;
        c->ferry_slots[slot].active = 0;
    }
    if (b->dock_queue_id != 0) {
        pharaoh_building_repair_queue_remove((const PharaohBuildingTypeRecord *)(const void *)c->buildings,
            building_id, c->repair_queue);
        b->dock_queue_id = 0;
    }
    city = current_city(c);
    type = b->type;
    switch (type) {
    case BuildingDistributionCenter:
        if (b->grid_offset == city->senate_grid) {
            city->senate_grid = 0; city->senate_x = 0; city->senate_y = 0; city->senate_id = 0;
        }
        return;
    case BuildingFort:
        pharaoh_formation_clear(c, b->formation_id);
        return;
    case BuildingShipwright:
        pharaoh_building_repair_queue_remove((const PharaohBuildingTypeRecord *)(const void *)c->buildings,
            building_id, c->repair_queue);
        return;
    case BuildingPersonalMansion: case BuildingFamilyMansion: case BuildingDynastyMansion:
        city->dock_id = 0;
        return;
    case BuildingMilitaryAcademy:
        city->shipyard_id = 0;
        return;
    case BuildingRecruiter:
        if (b->grid_offset == city->mansion_grid) {
            city->mansion_grid = 0; city->mansion_x = 0; city->mansion_y = 0; city->mansion_id = 0;
        }
        return;
    case BuildingFerryLanding:
        if (b->linked_ferry > 0) {
            c->buildings[b->linked_ferry].linked_ferry = -1;
            pharaoh_ferry_queues_release(c->ferry, building_id);
        }
        return;
    case BuildingRoadblock: case BuildingPyramidEntryTile:
        pharaoh_map_refresh_road_region(c->surface, b->x, b->y, b->x, b->y);
        pharaoh_map_update_channel_images(c->surface, b->x, b->y, b->x, b->y);
        return;
    case BuildingWarshipWharf:
        --*c->dock_count;
        return;
    case BuildingVillagePalaceUp: case BuildingTownPalaceUp: case BuildingCityPalace:
        if (b->grid_offset == city->palace_grid_offset) {
            city->palace_grid_offset = 0; city->palace_x = 0; city->palace_y = 0;
            city->palace_placed = 0;
        }
        return;
    case BuildingFestivalSquare:
        city->festival_square_x = -1; city->festival_square_y = -1; city->festival_square_placed = 0;
        *c->obelisk_state = 0;
        return;
    case BuildingSphinx:
        city->sphinx_stage_before_delete = city->sphinx_stage;
        city->sphinx_stage = 0;
        /* fall through */
    case BuildingPyramid: case BuildingSunTemple: case BuildingMausoleum: case BuildingAlexandriaLibrary: case BuildingCaesareum:
        pharaoh_monument_unlink(c, building_id);
        return;
    case BuildingLighthouse: expected = 1; break;
    case BuildingSmallRoyalTomb: expected = 0xa6; break;
    case BuildingAbuSimbel: expected = 0x0f; break;
    case BuildingMediumRoyalTomb: expected = 0x9d; break;
    case BuildingLargeRoyalTomb: expected = 0x1b4; break;
    case BuildingGrandRoyalTomb: expected = 0x200; break;
    default:
        if (type == BuildingSmallObelisk || type == BuildingLargeObelisk) {
            pharaoh_monument_unlink_thunk(c, building_id);
            return;
        }
        if (type >= BuildingTempleComplexOsiris && type <= BuildingTempleComplexBast) {
            city->temple_complex_enabled = 0;
            city->temple_complex_upgrades = 0;
            pharaoh_monument_area_clear(c,
                pharaoh_building_follow_link((const PharaohBuildingTypeRecord *)(const void *)c->buildings,
                    building_id));
            current_city(c)->palace_id = 0;
        }
        return;
    }
    pharaoh_monument_unlink(c, building_id);
    if (b->subtype == expected) {
        refresh_after_monument(c);
    }
}

/* 0x0046AC10 */
__declspec(noinline) void pharaoh_building_delete(PharaohLifecycleContext *c, int32_t building_id)
{
    pharaoh_building_release_links(c, building_id);
    pharaoh_memory_fill_bytes((uint32_t *)(void *)&c->buildings[building_id],
        sizeof(PharaohLifecycleBuilding), 0);
    if (*c->building_tool == TOOL_UNDO_BUILD) {
        pharaoh_game_undo_finish_build(*c->placement_cursor, c->undo_cursor, c->undo_ticks,
            c->undo_ready, c->redraw_requested);
    }
}

/* 0x004E9170 */
__declspec(noinline) void pharaoh_city_population_remove_people(PharaohLifecycleContext *c, int32_t player, int32_t people)
{
    PharaohLifecycleCity *city = &c->cities[player];
    int32_t total = 0;

    city->homeless_removed = (int32_t)((uint32_t)city->homeless_removed + (uint32_t)people);
    pharaoh_population_remove_from_census(city->people_at_age, people, c->random_pool,
        *c->random_pool_index);
    city->population = 0;
    for (int32_t age = 0; age < PHARAOH_CENSUS_AGE_COUNT; ++age) {
        total = (int32_t)((uint32_t)city->population + (uint32_t)(int32_t)city->people_at_age[age]);
        city->population = total;
    }
    if (city->highest_population < total) {
        city->highest_population = total;
    }
}

static int is_monument_removal(int16_t type)
{
    return type == BuildingAlexandriaLibrary || type == BuildingAbuSimbel || type == BuildingCaesareum || type == BuildingLighthouse || type == BuildingSmallRoyalTomb ||
        type == BuildingMediumRoyalTomb || type == BuildingLargeRoyalTomb || type == BuildingGrandRoyalTomb;
}

/* Removed buildings in state 2 or 6. Sets the canal/routing refresh flags. */
static void remove_building(PharaohLifecycleContext *c, int32_t id, int *canals, int *routing,
    int *floods)
{
    PharaohLifecycleBuilding *b = &c->buildings[id];
    const int16_t type = b->type;

    if (type == BuildingMudTower || type == BuildingBrickTower || type == BuildingTower || type == BuildingMudGatehouse || type == BuildingBrickGatehouse ||
        type == BuildingMudGatehouseUp || type == BuildingBrickGatehouseUp) {
        *canals = 1;
    }
    if (type == BuildingGatehouse || type == BuildingGatehouseUp) {
        pharaoh_city_undo_gatehouse_remove(c->undo, id);
        pharaoh_building_delete(c, id);
        *canals = 1;
        *routing = 1;
        return;
    }
    if (type == BuildingFestivalSquare || type == BuildingBandstand || type == BuildingBooth || type == BuildingPavilion) {
        if (pharaoh_building_follow_link((const PharaohBuildingTypeRecord *)(const void *)c->buildings, id) == id) {
            pharaoh_city_undo_venue_remove(c->undo, id, type);
            *routing = 1;
        }
        pharaoh_building_delete(c, id);
        return;
    }
    if (type == BuildingPyramid) {
        *floods = 1;
    }
    switch (type) {
    case BuildingAlexandriaLibrary: pharaoh_library_remove_tiles(c->monument_tiles, c->monument_parts->library, id); break;
    case BuildingAbuSimbel: pharaoh_abu_simbel_remove_tiles(c->monument_tiles, c->monument_parts->abu_simbel, id); break;
    case BuildingCaesareum: pharaoh_caesareum_remove_tiles(c->monument_tiles, c->monument_parts->caesareum, id); break;
    case BuildingLighthouse: pharaoh_lighthouse_remove_tiles(c->monument_tiles, c->monument_parts->lighthouse, id); break;
    case BuildingSmallRoyalTomb: pharaoh_small_royal_tomb_clear_tiles(c->monument_tiles, id); break;
    case BuildingMediumRoyalTomb: pharaoh_medium_royal_tomb_clear_tiles(c->monument_tiles, id); break;
    case BuildingLargeRoyalTomb: pharaoh_large_royal_tomb_clear_tiles(c->monument_tiles, id); break;
    case BuildingGrandRoyalTomb: pharaoh_grand_royal_tomb_clear_tiles(c->monument_tiles, id); break;
    default: pharaoh_map_clear_building_tiles(c->tiles, id, b->x, b->y); break;
    }
    *routing = 1;
    if ((*c->building_tool == TOOL_UNDO_BUILD && b->type == BuildingAbuSimbel) ||
        (b->type != BuildingAbuSimbel && is_monument_removal(b->type))) {
        *c->building_tool_pending = 0;
    }
    pharaoh_building_delete(c, id);
}

/* 0x004525F0 */
__declspec(noinline) void pharaoh_building_update_lifecycle(PharaohLifecycleContext *c)
{
    int canals = 0, routing = 0, floods = 0;

    if (*c->highest_building_id <= 0) {
        return;
    }
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        PharaohLifecycleBuilding *b = &c->buildings[id];
        if (b->state == BuildingStateCreated) {
            b->state = BuildingStateInUse;
        }
        if (b->state == BuildingStateInUse && b->house_size != 0) {
            continue;
        }
        if (b->state == BuildingStateUndo || b->state == BuildingStateDeletedByPlayer) {
            remove_building(c, id, &canals, &routing, &floods);
        } else if (b->state == BuildingStateRubble) {
            if (b->house_size != 0) {
                pharaoh_city_population_remove_people(c, (int32_t)*c->current_player,
                    b->house_population);
            }
            pharaoh_building_delete(c, id);
        } else if (b->state == BuildingStateDeletedByGame) {
            pharaoh_building_delete(c, id);
        }
    }
    if (floods) {
        *c->flood_revalidation = 1;
        pharaoh_map_revalidate_water_images(c->surface);
    }
    if (canals) {
        pharaoh_map_refresh_canals(c->surface);
    }
    if (routing) {
        pharaoh_map_routing_initialize_citizen(c->routing);
        pharaoh_map_routing_initialize_noncitizen(c->routing);
    }
}

/* 0x004528B0: per-house evolve dispatch and twice-monthly consumption. */
__declspec(noinline) void pharaoh_house_tick_evolve(PharaohLifecycleContext *c)
{
    pharaoh_city_houses_reset_demands((PharaohScenarioPlayerRuntime *)(void *)current_city(c));
    *c->routing_dirty = 0;
    for (*c->house_cursor = 1; *c->house_cursor < 4000; ++*c->house_cursor) {
        const int32_t id = *c->house_cursor;
        const PharaohLifecycleBuilding *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || b->type < BuildingHouseCrudeHut || b->type > BuildingHousePalatialEstate) {
            continue;
        }
        pharaoh_building_house_repair_map_position(c->expansion, c->grids.building_ids, id,
            *c->grids.grid_start, c->grid_width, c->grid_height, c->grid_border,
            c->repair_attempts, c->repair_failures);
        *c->house_tick_scratch = 0;
        c->evolve_by_type[c->buildings[id].type](c->evolve_user_data);
        if (*c->game_day == 0) {
            pharaoh_house_consume_goods(c->consumption, *c->house_cursor);
        }
        if (*c->game_day == 7) {
            pharaoh_house_consume_goods(c->consumption, *c->house_cursor);
        }
    }
    if (*c->routing_dirty != 0) {
        pharaoh_map_routing_initialize_citizen(c->routing);
        pharaoh_map_routing_initialize_noncitizen(c->routing);
    }
}

/* 0x00455430: wells, farm irrigation and fountain water access. */
__declspec(noinline) void pharaoh_city_update_water_access(PharaohLifecycleContext *c)
{
    enum { WELL = 0x5c, MAX_WELLS = 499, WELL_RADIUS = 2, TERRAIN_IRRIGATION = 0x1000000 };

    *c->well_count = 0;
    if (*c->highest_building_id <= 0) {
        return;
    }
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        PharaohLifecycleBuilding *b = &c->buildings[id];
        if (b->state != BuildingStateInUse) {
            continue;
        }
        if (b->type == WELL) {
            c->well_list[*c->well_count] = (int16_t)id;
            if (++*c->well_count > MAX_WELLS) {
                *c->well_count = MAX_WELLS;
            }
        } else if (b->house_size == 0) {
            if ((uint8_t)pharaoh_building_is_farm(
                    (const PharaohBuildingTypeRecord *)(const void *)c->buildings, id) != 0) {
                if (pharaoh_map_terrain_any_tile_in_square_with(c->terrain, b->x, b->y, b->size,
                        TERRAIN_IRRIGATION) != 0) {
                    b->has_water_access = 1;
                } else {
                    b->has_water_access = 0;
                }
            }
        } else {
            b->has_water_access = 0;
            b->has_well_access = 0;
            if (b->has_fountain != 0) {
                b->has_water_access = 1;
            }
        }
    }
    if (*c->well_count > 0) {
        *c->well_index = 0;
        for (int32_t index = 0; index < *c->well_count; index = *c->well_index) {
            *c->well_index = index + 1;
            pharaoh_map_mark_well_access(c->map_leaf, c->well_list[index], WELL_RADIUS);
        }
    }
}

static int32_t workshop_capacity(int16_t type)
{
    switch (type) {
    case 0x20: case 0x33: return 300;
    case 0x2f: case 0x35: return 500;
    case 0x54: case 0x55: case 0x56: case 0x57: case 0xb8: case 0xbb: case 0xbc: case 0xbd:
        return 100000;
    default: return 200;
    }
}

/* 0x0045E6E0: per-resource free space and stock in connected workshops. */
__declspec(noinline) void pharaoh_city_workshop_stock_rebuild(PharaohLifecycleContext *c, int32_t player)
{
    PharaohLifecycleCity *city = &c->cities[player];

    for (int32_t resource = 0; resource < 27; ++resource) {
        city->workshop_stock[resource] = 0;
        city->workshop_space[resource] = 0;
    }
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        PharaohLifecycleBuilding *b = &c->buildings[id];
        int32_t space;
        if (b->state != BuildingStateInUse || !is_industry_target(b->type)) {
            continue;
        }
        b->has_road_access = 0;
        if (pharaoh_map_has_road_access(c->road_access, b->x, b->y, b->size) == 0) {
            continue;
        }
        b->has_road_access = 1;
        space = workshop_capacity(b->type) - b->stock;
        city->workshop_space[b->subtype] += space < 0 ? 0 : space;
        city->workshop_stock[b->subtype] += b->stock;
        if (b->second_resource != 0) {
            space = workshop_capacity(b->type) - b->second_stock;
            city->workshop_space[b->second_resource] += space < 0 ? 0 : space;
            city->workshop_stock[b->second_resource] += b->second_stock;
        }
    }
}

/* 0x0045E6C0 */
__declspec(noinline) void pharaoh_city_workshop_stock_update(PharaohLifecycleContext *c)
{
    if (((const uint8_t *)(const void *)&c->cities[1])[2] != 0) {
        pharaoh_city_workshop_stock_rebuild(c, 1);
    }
}
