/* Fire, collapse and rubble branch of the city tick (0x00468B70 / 0x00469730). */
#include "pharaoh/building/lifecycle.h"
#include "pharaoh/population/house_freeze_ids.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/walker/walker_type_ids.h"

#include "pharaoh/walker/cross_country_setup.h"
#include "pharaoh/building/building_state_ids.h"
#include "pharaoh/building/building_type_ids.h"

static PharaohLifecycleCity *current_city(const PharaohLifecycleContext *c)
{
    return &c->cities[*c->current_player];
}

static const PharaohBuildingTypeRecord *records(const PharaohLifecycleContext *c)
{
    return (const PharaohBuildingTypeRecord *)(const void *)c->buildings;
}

static uint32_t rubble_image(const PharaohLifecycleContext *c, int32_t building_id)
{
    const uint32_t base = *c->rubble_image_base;
    switch (c->grids.random[c->buildings[building_id].grid_offset] & 3) {
    case 0: return base;
    case 1: return base + 9;
    case 2: return base + 0x12;
    default: return base + 0x1b;
    }
}

static void mark_rubble(PharaohLifecycleBuilding *b)
{
    b->ruin_timer = (uint16_t)((b->ruin_seed & 7) + 1);
    b->walker_id4 = 0;
    b->fire_proof = 1;
}

/* Allocate one rubble tile; image 0 selects the random rubble variant. */
static int32_t add_rubble_tile(PharaohLifecycleContext *c, int32_t x, int32_t y, uint32_t image)
{
    const int32_t id = pharaoh_building_allocate(c->allocation, *c->current_player, BuildingBurningRuin, x, y, 0, 0);
    const PharaohLifecycleBuilding *b = &c->buildings[id];
    pharaoh_map_place_surface_square(c->surface, (uint16_t)id, b->x, b->y, 1, 1,
        image ? image : rubble_image(c, id), 8);
    return id;
}

/* 0x0047C2B0: clear the tiles of a rectangle still owned by building_id. */
__declspec(noinline) void pharaoh_map_clear_building_rect(PharaohLifecycleContext *c, int32_t building_id,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    const PharaohLifecycleGrids *g = &c->grids;
    int32_t row_base;

    if (x < 0 || y < 0 || *c->map_width <= x - 1 + width || y - 1 + height >= *c->map_height) {
        *c->tiles_out_of_range = 1;
        return;
    }
    row_base = *g->grid_start + y * 0xe4;
    for (int32_t row = 0; row < height; ++row) {
        for (int32_t column = 0; column < width; ++column) {
            const int32_t tile = c->tile_rows[row].offsets[column][0] + row_base + x;
            uint32_t terrain;
            if (g->building_ids[tile] != building_id) {
                continue;
            }
            if (building_id != 0 && c->buildings[building_id].type != BuildingBurningRuin) {
                g->building_types[tile] = (uint8_t)c->buildings[building_id].type;
            }
            g->grid_ae8e7c[tile] = 0;
            g->footprint[tile] &= 0xe0;
            terrain = g->terrain[tile];
            g->building_ids[tile] = 0;
            g->grid_a9cc1c[tile] = 0;
            g->grid_adc36c[tile] = 0;
            g->edge[tile] = 0x40;
            if ((terrain & TerrainFlagWater) == 0) {
                g->terrain[tile] = (terrain & TerrainMaskKeptOnClear) | TerrainFlagRubble;
                g->images[tile] = (uint32_t)(g->random[tile] & 7) + *c->cleared_image_base;
            } else {
                g->terrain[tile] = terrain & TerrainFlagWater;
                pharaoh_map_set_water_image(c->surface, column + x, row + y, 1);
            }
        }
    }
}

static void complex_part_origin(const PharaohLifecycleContext *c, const PharaohLifecycleBuilding *b,
    int32_t selector, int32_t part, int32_t *x, int32_t *y)
{
    const PharaohLifecyclePartRect *rect = &c->part_rects[part];
    if (selector == 0) {
        *x = b->x + rect->offset_b;
        *y = b->y + rect->offset_a;
    } else if (selector == 1) {
        *x = b->x + rect->offset_a;
        *y = b->y + rect->offset_b;
    } else {
        *x = b->x;
        *y = b->y;
    }
}

static int32_t view_orientation_of(const PharaohLifecycleContext *c, const PharaohLifecycleBuilding *b)
{
    const int32_t o = (int32_t)b->orientation + *c->view_orientation;
    return o > 7 ? o - 8 : o;
}

/* 0x004C04A0: turn a four-part complex into rubble tiles. */
__declspec(noinline) void pharaoh_building_complex_to_rubble(PharaohLifecycleContext *c, int32_t building_id)
{
    PharaohLifecycleBuilding *b = &c->buildings[building_id];
    int32_t o;

    *c->building_tool_pending = 0;
    b->fire_risk = 0;
    b->damage_risk = 0;
    b->native_43 = 0;
    b->distance_from_entry = 0;
    pharaoh_building_release_links(c, building_id);
    pharaoh_city_undo_gatehouse_remove(c->undo, building_id);
    b->type = BuildingBurningRuin;
    b->walker_id4 = 0;
    b->ruin_timer = (uint16_t)((b->ruin_seed & 7) + 1);
    o = view_orientation_of(c, b);
    b->fire_proof = 1;
    b->size = 1;
    for (int32_t k = 0; k < 4; ++k) {
        const int32_t part = c->complex_parts[o][k];
        int32_t px, py;
        complex_part_origin(c, b, o, part, &px, &py);
        for (int32_t i = 0; i < c->part_rects[part].size; ++i) {
            const int32_t id = add_rubble_tile(c, c->square_offsets[i][0] + px,
                py + c->square_offsets[i][1], 0);
            mark_rubble(&c->buildings[id]);
        }
    }
}

/* 0x004C03D0: native selects part offsets by the raw orientation byte. */
__declspec(noinline) void pharaoh_building_complex_clear_parts(PharaohLifecycleContext *c, int32_t building_id)
{
    const PharaohLifecycleBuilding *b = &c->buildings[building_id];
    const int32_t o = view_orientation_of(c, b);
    for (int32_t k = 0; k < 4; ++k) {
        const int32_t part = c->complex_parts[o][k];
        int32_t px, py;
        complex_part_origin(c, b, b->orientation, part, &px, &py);
        pharaoh_map_clear_building_rect(c, building_id, px, py,
            c->part_rects[part].size, c->part_rects[part].size);
    }
}

/* 0x0046D100 */
__declspec(noinline) void pharaoh_building_destroy_by_fire(PharaohLifecycleContext *c, int32_t building_id, uint8_t origin)
{
    PharaohLifecycleBuilding *b = &c->buildings[building_id];
    int water_network, small_house;
    int32_t area;
    int16_t type;

    if (b->type == BuildingGatehouseUp) {
        pharaoh_building_complex_to_rubble(c, building_id);
        return;
    }
    b->fire_risk = 0;
    b->damage_risk = 0;
    *c->building_tool_pending = 0;
    if (b->house_size != 0 && b->house_population != 0) {
        pharaoh_city_population_remove_people(c, (int32_t)*c->current_player, b->house_population);
    }
    b->house_population = 0;
    b->house_size = 0;
    b->native_43 = 0;
    b->distance_from_entry = 0;
    pharaoh_building_release_links(c, building_id);
    type = b->type;
    if (type == BuildingBooth || type == BuildingBandstand || type == BuildingPavilion || type == BuildingFestivalSquare) {
        const int32_t main = pharaoh_building_main_part_id(records(c), building_id);
        if (main > 0 && main == building_id) {
            pharaoh_city_undo_venue_remove(c->undo, main, c->buildings[main].type);
        }
    }
    type = b->type;
    water_network = type == BuildingDock || type == BuildingFishingWharf || type == BuildingShipwright || type == BuildingTransportWharf ||
        type == BuildingWarshipWharf || type == BuildingDockUp;
    /* house_size was cleared above, so this native small-house test is always false. */
    small_house = b->house_size != 0 && b->subtype <= 1;
    switch (b->size) {
    case 2: area = 4; break;
    case 3: area = 9; break;
    case 4: area = 16; break;
    case 5: area = 25; break;
    case 6: area = 36; break;
    default: area = 0; break;
    }
    pharaoh_map_clear_building_tiles(c->tiles, building_id, b->x, b->y);
    if ((c->grids.terrain[b->grid_offset] & TerrainFlagWater) == 0) {
        b->type = BuildingBurningRuin;
        mark_rubble(b);
        b->size = 1;
        b->fire_origin = origin;
        pharaoh_map_place_surface_square(c->surface, (uint16_t)building_id, b->x, b->y, 1, 1,
            small_house ? *c->house_rubble_image_base : rubble_image(c, building_id), 8);
    } else {
        b->state = BuildingStateDeletedByGame;
    }
    for (int32_t i = 1; i < area; ++i) {
        const int32_t px = c->square_offsets[i][0] + b->x;
        const int32_t py = b->y + c->square_offsets[i][1];
        if ((c->grids.terrain[*c->grids.grid_start + py * 0xe4 + px] & TerrainFlagWater) == 0) {
            const int32_t id = add_rubble_tile(c, px, py,
                small_house ? *c->house_rubble_image_base : 0);
            mark_rubble(&c->buildings[id]);
            c->buildings[id].fire_origin = origin;
        }
    }
    if (water_network) {
        pharaoh_map_routing_initialize_water(c->routing);
    }
}

static void destroy_chain_part(PharaohLifecycleContext *c, int32_t id, int32_t burn)
{
    PharaohLifecycleBuilding *b = &c->buildings[id];
    if (burn == 0) {
        pharaoh_map_clear_building_rect(c, id, b->x, b->y, b->size, b->size);
        b->state = BuildingStateRubble;
    } else {
        pharaoh_building_destroy_by_fire(c, id, 0);
    }
}

/* 0x004695D0: walk both part chains, at most 0x20D links each. */
__declspec(noinline) void pharaoh_building_destroy_linked_parts(PharaohLifecycleContext *c, int32_t building_id, int32_t burn)
{
    int32_t id = building_id;
    for (int32_t n = 0; n < 0x20d; ++n) {
        id = c->buildings[id].monument_link;
        if (id < 1) {
            break;
        }
        destroy_chain_part(c, id, burn);
    }
    id = building_id;
    for (int32_t n = 0; n < 0x20d; ++n) {
        id = c->buildings[id].next_part;
        if (id < 1) {
            return;
        }
        destroy_chain_part(c, id, burn);
    }
}

/* 0x00468B20 */
__declspec(noinline) void pharaoh_building_burn_complex(PharaohLifecycleContext *c, int32_t building_id)
{
    int32_t id = pharaoh_building_follow_link(records(c), building_id);
    for (;;) {
        c->buildings[id].ruin_timer = 1;
        c->buildings[id].fire_risk = 1000;
        pharaoh_building_destroy_by_fire(c, id, 0);
        if (c->buildings[id].next_part < 1) {
            break;
        }
        id = c->buildings[id].next_part;
    }
}

/* 0x0048C0E0: dust walkers flying out of a collapsed building. */
__declspec(noinline) void pharaoh_building_spawn_dust(PharaohLifecycleContext *c, int32_t x, int32_t y, int32_t size, uint8_t collapse)
{
    const int32_t center = c->dust_center[size];
    const int32_t pixel = c->dust_pixel[size];
    const int32_t count = collapse ? 16 : 4;

    for (int32_t i = 0; i < count; ++i) {
        const int32_t id = pharaoh_walker_create(c->walker_create, (uint8_t)*c->current_player,
            WalkerTypeExplosion, center + x, y + center, 0);
        if (id != 0) {
            PharaohLifecycleWalker *w = &c->walkers[id];
            w->cross_x = (int16_t)(w->cross_x + pixel);
            w->cross_y = (int16_t)(w->cross_y + pixel);
            w->destination_x = (int16_t)(w->destination_x + c->dust_offsets[i].dx);
            w->destination_y = (int16_t)(w->destination_y + c->dust_offsets[i].dy);
            pharaoh_walker_cross_country_setup((PharaohWalkerQueryRecord *)(void *)w, w->cross_x,
                w->cross_y, pixel + w->destination_x * 15, pixel + w->destination_y * 15, 0);
            w->cross_axis = c->dust_flags[i].direction;
            w->cross_short = (uint32_t)(c->dust_flags[i].direction < 3);
        }
    }
    if (collapse) {
        pharaoh_sound_effect_request(c->sound, c->sound_operations, 0x11);
    }
}

static void post_disaster(PharaohLifecycleContext *c, int32_t *cooldown, int32_t message,
    const PharaohLifecycleBuilding *b, int32_t *counter)
{
    if (*cooldown < 1) {
        *c->messages->ui->popup = 1;
        *cooldown = 12;
    }
    pharaoh_city_message_post(c->messages, message, (uint32_t)b->type,
        (uint32_t)b->grid_offset, NULL, 0);
    ++*counter;
}

static int can_damage(const PharaohLifecycleContext *c, int32_t id, const PharaohLifecycleBuilding *b)
{
    const int16_t t = b->type;
    if (b->state != BuildingStateInUse || t == BuildingBurningRuin || b->ruin_timer != 0 || t == BuildingStorageRoom) {
        return 0;
    }
    if ((t == BuildingSenetHouse || t == BuildingZoo || t == BuildingSphinx || (t >= BuildingTempleComplexOsiris && t <= BuildingTempleComplexBast)) && b->monument_link != 0) {
        return 0;
    }
    return pharaoh_building_follow_link(records(c), id) == id;
}

/* 0x00468B70: accumulate fire/damage risk; start fires and collapses. */
void BuildingUpdateRisks(PharaohLifecycleContext *c)
{
    enum { MESSAGE_GAP = 0x3a99, MESSAGE_FIRE = 0x6f, MESSAGE_COLLAPSE = 0x70 };
    PharaohLifecycleCity *city = current_city(c);
    int routing = 0;
    uint32_t phase;

    city->fire_risk_total_4414 = 0;
    city->damage_risk_total_4418 = 0;
    if (*c->houses_frozen == HousesFrozen) {
        return;
    }
    pharaoh_random_generator_advance(c->random);
    phase = c->random->values->seed_1 & 7u;
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        PharaohLifecycleBuilding *b = &c->buildings[id];
        const PharaohBuildingModelRecord *model;
        uint8_t seed;
        if (!can_damage(c, id, b)) {
            continue;
        }
        model = &c->models[b->type];
        seed = c->grids.random[b->grid_offset];
        b->damage_risk = (int16_t)((int16_t)model->damage_risk_increment + b->damage_risk);
        if (b->ruin_timer != 0) { /* unreachable: the filter requires a zero timer */
            b->damage_risk = (int16_t)((int16_t)model->damage_risk_increment * 10 + b->damage_risk);
        }
        if (b->house_size != 0 && b->subtype < 2) {
            b->damage_risk = 0;
        }
        if ((c->grids.terrain[b->grid_offset] & TerrainFlagFloodplain) != 0) {
            b->damage_risk = 0;
        }
        if (b->damage_risk < 1000) {
            int16_t factor;
            pharaoh_random_generator_advance(c->random);
            factor = (int16_t)(c->random->values->random_1_15_bit % 5u + 1u);
            if ((((uint32_t)seed + (uint32_t)id) & 7u) != phase) {
                continue;
            }
            if (b->house_size == 0) {
                if (*c->difficulty == 2 && model->fire_risk_increment != 0) {
                    b->fire_risk = (int16_t)(b->fire_risk + 3);
                }
                b->fire_risk = (int16_t)(b->fire_risk + (int16_t)model->fire_risk_increment * factor);
                if (model->fire_risk_increment == 0) {
                    b->fire_risk = 0;
                }
            } else if (b->house_population < 1) {
                b->fire_risk = 0;
            } else {
                b->fire_risk = (int16_t)(b->fire_risk + (int16_t)model->fire_risk_increment * factor);
            }
            if (b->fire_risk > 999) {
                const int32_t tick = *c->game_tick;
                int32_t last = *c->last_fire_message_tick;
                int16_t type;
                b->ruin_timer = 1;
                if (tick - last < MESSAGE_GAP) {
                    *c->message_flag = 0;
                } else {
                    *c->last_fire_message_tick = tick;
                    last = tick;
                }
                if (c->tutorial->flags[0] == 0) {
                    pharaoh_tutorial_set_flag(c->tutorial, 0);
                } else {
                    if (tick - last < MESSAGE_GAP) {
                        *c->message_flag = 0;
                    } else {
                        *c->last_fire_message_tick = tick;
                    }
                    post_disaster(c, c->fire_message_cooldown, MESSAGE_FIRE, b, c->fire_count);
                }
                type = b->type;
                if (type == BuildingBooth || type == BuildingBandstand || type == BuildingPavilion || type == BuildingFestivalSquare ||
                    (type > BuildingTempleComplexOsiris - 1 && type < BuildingTempleComplexBast + 1)) {
                    pharaoh_building_burn_complex(c, id);
                } else {
                    b->ruin_timer = 1;
                    pharaoh_building_destroy_by_fire(c, id, 0);
                    pharaoh_building_destroy_linked_parts(c, id, 1);
                }
            }
        } else {
            const int32_t tick = *c->game_tick;
            if (tick - *c->last_collapse_message_tick < MESSAGE_GAP) {
                *c->message_flag = 0;
            } else {
                *c->last_collapse_message_tick = tick;
            }
            if (c->tutorial->flags[3] == 0) {
                pharaoh_tutorial_set_flag(c->tutorial, 3);
            } else {
                post_disaster(c, c->collapse_message_cooldown, MESSAGE_COLLAPSE, b, c->collapse_count);
            }
            b->state = BuildingStateRubble;
            *c->building_tool_pending = 0;
            if (b->type == BuildingGatehouseUp) {
                pharaoh_building_complex_clear_parts(c, id);
            } else {
                pharaoh_map_clear_building_rect(c, id, b->x, b->y, b->size, b->size);
            }
            pharaoh_building_spawn_dust(c, b->x, b->y, b->size, 1);
            pharaoh_building_destroy_linked_parts(c, id, 0);
            routing = 1;
        }
    }
    if (routing) {
        pharaoh_map_routing_initialize_citizen(c->routing);
        pharaoh_map_routing_initialize_noncitizen(c->routing);
    }
}

static int32_t flammable_neighbour(const PharaohLifecycleContext *c, int32_t grid, int32_t direction)
{
    const int32_t id = c->grids.building_ids[c->neighbour_offsets[direction] + grid];
    if (id != 0 && c->buildings[id].fire_proof == 0 &&
        pharaoh_building_type_is_not_monument_group_004696b0(records(c), id) != 0) {
        return id;
    }
    return 0;
}

/* 0x00469730: age burning ruins and let fire spread to neighbours. */
void FireManagerProcessBurningBuildings(PharaohLifecycleContext *c)
{
    int routing = 0;

    *c->burning_scratch = 0;
    *c->burning_count = 0;
    *c->burning_total = 0;
    for (int32_t id = 1; id <= *c->highest_building_id; ++id) {
        PharaohLifecycleBuilding *b = &c->buildings[id];
        uint16_t timer;
        if (b->state != BuildingStateInUse || b->type != BuildingBurningRuin) {
            continue;
        }
        if ((int16_t)b->ruin_timer < 0) {
            b->ruin_timer = 0;
        }
        timer = (uint16_t)(b->ruin_timer + 1);
        b->ruin_timer = timer;
        if ((int16_t)timer >= 0x21) {
            b->state = BuildingStateRubble;
            *c->building_tool_pending = 0;
            pharaoh_map_clear_building_rect(c, id, b->x, b->y, b->size, b->size);
            routing = 1;
            continue;
        }
        if (b->fire_origin != 0) {
            continue;
        }
        {
            const int32_t slot = *c->burning_count;
            c->burning_list[slot] = (int16_t)id;
            ++*c->burning_total;
            *c->burning_count = slot + 1 > 499 ? 499 : slot + 1;
        }
        if (((*c->difficulty == 2) ? (timer & 3u) : (timer & 7u)) != 0) {
            continue;
        }
        pharaoh_random_generator_advance(c->random);
        if ((b->ruin_seed & 3u) == (c->random->values->seed_1 & 3u)) {
            const int32_t d = *c->spread_direction;
            const int32_t left = d - 1 < 0 ? 7 : d - 1;
            const int32_t right = d + 1 > 7 ? 0 : d + 1;
            int32_t target = flammable_neighbour(c, b->grid_offset, d);
            if (!target) {
                target = flammable_neighbour(c, b->grid_offset, left);
            }
            if (!target) {
                target = flammable_neighbour(c, b->grid_offset, right);
            }
            if (target) {
                pharaoh_building_destroy_by_fire(c, target, 0);
                pharaoh_building_destroy_linked_parts(c, target, 1);
                pharaoh_sound_effect_request(c->sound, c->sound_operations, 0x12);
                routing = 1;
            }
        }
    }
    if (routing) {
        pharaoh_map_routing_initialize_citizen(c->routing);
        pharaoh_map_routing_initialize_noncitizen(c->routing);
    }
}
