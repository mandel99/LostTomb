#include "pharaoh/scenario/scene_counts.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/scenario/scene_industry.h"
#include "pharaoh/building/building_state_ids.h"
#include <string.h>
#include "pharaoh/walker/walker_state_ids.h"

_Static_assert(offsetof(PharaohBuildingTypeRecord, immigrant_walker_id) == 0x2e &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_a6) == 0xa6 &&
    offsetof(PharaohBuildingTypeRecord, temple_upgrade) == 0xa9 &&
    offsetof(PharaohBuildingTypeRecord, runtime_value_b4) == 0xb4 &&
    offsetof(PharaohWalkerQueryRecord, state) == 0x0e &&
    offsetof(PharaohWalkerQueryRecord, entertainment_building_id) == 0x5e,
    "native count cleanup fields");

/* Literal slots in the two36-DWORD arrays, including native holes. */
static int32_t service_slot(uint16_t kind)
{
    switch (kind) {
    case BuildingGrainFarm: return 1; case BuildingCattleRanch: return 2; case BuildingLettuceFarm: return 3;
    case BuildingChickpeasFarm: return 4; case BuildingPomegranatesFarm: return 5; case BuildingFigFarm: return 6;
    case BuildingHuntingLodge: return 8; case BuildingWeaponsmith: return 10; case BuildingClayPit: return 11;
    case BuildingBrickworks: return 12; case BuildingPotter: return 13; case BuildingBarleyFarm: return 14;
    case BuildingBrewery: return 15; case BuildingFlaxFarm: return 16; case BuildingHennaFarm: return 32;
    case BuildingWeaver: return 17; case BuildingGemstoneMine: return 18; case BuildingJeweler: return 19;
    case BuildingWoodCutter: return 20; case BuildingGoldMine: return 21; case BuildingReedGatherer: return 22;
    case BuildingPapyrusMaker: return 23; case BuildingStoneQuarry: return 24; case BuildingLimestoneQuarry: return 25;
    case BuildingGraniteQuarry: return 26; case BuildingChariotMaker: return 28; case BuildingCopperMine: return 29;
    case BuildingSandstoneQuarry: return 30; case BuildingLampMaker: return 34; case BuildingPaintMaker: return 33;
    default: return 0;
    }
}

/* Complete Unit00933 C reuse, native004677C0. Counters have native wrap widths. */
void pharaoh_city_rebuild_building_counts(PharaohSceneCounts *c)
{
    uint32_t *const total = c->total_buildings, *const active = c->active_buildings;
    uint32_t *const service_total = c->service_totals;
    uint32_t *const service_active = c->service_actives;
    int32_t owner = *c->current_player;
    PharaohScenarioPlayerRuntime *p = &c->players[owner];
    memset(service_active, 0, 36 * sizeof(*service_active));
    memset(service_total, 0, 36 * sizeof(*service_total));
    p->native_value_4488 = 0;
    p->native_value_4630 = 0;
    memset(p->dock_building_ids, 0, sizeof(p->dock_building_ids));
    p->native_value_001c = 0;
    memset(total, 0, 237 * sizeof(*total));
    memset(active, 0, 237 * sizeof(*active));
    for (int32_t id = 1; id <= *c->highest_building; ++id) {
        PharaohBuildingTypeRecord *const b = &c->buildings[id];
        int32_t kind, slot, force_services = 0, linked;
        owner = *c->current_player;
        p = &c->players[owner];
        if (b->state != BuildingStateInUse && b->state != BuildingStateCreated) continue;
        kind = b->building_type;
        if (b->house_size) {
            ++total[kind];
            if (b->house_population) ++active[kind];
            continue;
        }
        if (kind == BuildingWaterLift || kind == BuildingWell || kind == BuildingWaterSupply) {
            ++total[kind];
            if (b->farm_water_access && (kind == BuildingWell || b->num_workers > 0))
                ++active[kind];
        } else if ((slot = service_slot((uint16_t)kind)) != 0) {
            ++service_total[slot];
            if (b->num_workers > 0) ++service_active[slot];
        } else if (kind == BuildingFishingWharf) {
            ++service_total[7];
            if (b->num_workers > 0) {
                ++p->native_value_4488;
                if (b->runtime_value_b4 == 0) ++p->native_value_4630;
                ++service_active[7];
            }
        } else if (kind == BuildingDock || kind == BuildingDockUp) {
            const uint32_t dock = total[BuildingDock];
            if ((int32_t)dock < 10) {
                if (b->num_workers > 0 && b->farm_water_access)
                    p->dock_building_ids[dock] = (int16_t)id;
                total[BuildingDock] = dock + 1;
            }
        } else if ((kind >= BuildingTempleComplexOsiris && kind <= BuildingTempleComplexBast) ||
                   (kind >= BuildingTempleComplexGod5 && kind <= BuildingTempleComplexGod9)) {
            if (pharaoh_building_follow_link(c->buildings, id) == id) {
                kind = b->building_type;
                ++total[kind];
                if (b->num_workers > 0) ++active[kind];
            }
        } else if (kind >= BuildingShrineOsiris && kind <= BuildingShrineGod9) {
            ++total[kind];
            if (pharaoh_map_has_road_access_nearby(c->access, b->x, b->y))
                ++active[b->building_type];
        } else {
            int32_t root;
            ++total[kind];
            if (kind == BuildingBooth) {
                root = pharaoh_building_follow_link(c->buildings, id);
                if (root != id) continue;
                if (c->buildings[root].num_workers > 0) ++active[31];
                force_services = 1;
            } else if (kind == BuildingBandstand) {
                root = pharaoh_building_follow_link(c->buildings, id);
                if (root != id) continue;
                root = pharaoh_building_follow_link(c->buildings, id);
                if (c->buildings[root].num_workers > 0) {
                    ++active[31]; ++active[30];
                }
                force_services = 1;
            } else if (kind == BuildingPavilion) {
                if (b->num_workers > 0) {
                    ++active[31]; ++active[30]; ++active[33];
                }
                force_services = 1;
            } else if (kind == BuildingSenetHouse) {
                if (b->num_workers > 0) ++active[32];
            } else if (kind == BuildingZoo) {
                if (b->num_workers > 0) ++active[226];
            } else {
                if (kind == BuildingRecruiter) p->monument_site_building_id = (uint32_t)id;
                if (b->num_workers > 0) ++active[kind];
            }
        }
        linked = b->immigrant_walker_id;
        if (linked && (c->walkers[linked].state != WalkerStateAlive ||
            c->walkers[linked].entertainment_building_id != id))
            b->immigrant_walker_id = 0;
        if (force_services ||
            pharaoh_building_is_floodplain_farm(&c->farm_query, id)) {
            uint8_t count = 0;
            if (b->runtime_value_a7) { --b->runtime_value_a7; ++count; }
            if (b->runtime_value_a8) { --b->runtime_value_a8; ++count; }
            if (b->temple_upgrade) { --b->temple_upgrade; ++count; }
            b->runtime_value_a6 = count;
        }
    }
}

static bool is_farm(void *user_data, int32_t id)
{
    const PharaohSceneCounts *c = user_data;
    return (uint8_t)pharaoh_building_is_farm(c->buildings, id) != 0;
}

static bool has_floodplain(void *user_data, int32_t id)
{
    PharaohSceneCounts *c = user_data;
    const PharaohBuildingTypeRecord *b = &c->buildings[id];
    /* Same native894A0->89470->blocking-tile chain, actual city coordinates. */
    return (uint8_t)pharaoh_region_has_active_occupant(c->occupancy,
        b->x, b->y, 3, 3) != 0;
}

static void counts(void *user_data)
{
    PharaohSceneCounts *c = user_data;
    c->occupancy->grid_origin = (uint32_t)c->initialize->geometry->grid_start;
    c->occupancy->terrain = c->roads->terrain;
    c->occupancy->last_origin = c->roads->scan_tile;
    c->access->grid_start = c->initialize->geometry->grid_start;
    c->access->players = (const uint8_t *)(const void *)c->initialize->players;
    c->access->current_player =
        (const uint32_t *)(const void *)c->initialize->current_player;
    pharaoh_city_rebuild_building_counts(c);
    c->roads->scan_tile = c->occupancy->last_origin;
}

static void roads(void *user_data)
{
    PharaohSceneCounts *c = user_data;
    pharaoh_city_rebuild_road_networks(c->roads);
}

void pharaoh_saved_game_bind_count_steps(
    PharaohSavedGameInitializeOperations *ops, PharaohSceneCounts *c)
{
    c->initialize->operations = ops;
    c->roads->geometry = c->initialize->geometry;
    c->roads->players = c->initialize->players;
    c->roads->current_player = c->initialize->current_player;
    c->access->buildings = c->buildings;
    c->access->terrain = c->roads->terrain;
    c->access->regions = c->roads->regions;
    c->farm_query.is_farm = is_farm;
    c->farm_query.is_on_floodplain = has_floodplain;
    c->farm_query.user_data = c;
    ops->step[PHARAOH_INIT_BUILDING_COUNTS] =
        (PharaohSavedGameStepBinding){c, counts};
    ops->step[PHARAOH_INIT_ROAD_NETWORK] =
        (PharaohSavedGameStepBinding){c, roads};
}
