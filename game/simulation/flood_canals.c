/* Canal filling from the flood lists and the flood prediction message. */
#include "pharaoh/simulation/flood_canals.h"

#include "pharaoh/core/memory_fill.h"
#include "pharaoh/simulation/flood_simulation.h"
#include "pharaoh/ui/message_ids.h"
#include "pharaoh/simulation/flood_state_ids.h"

enum {
    TERRAIN_WATER_BLOCK = 0x4,
    TERRAIN_CANAL = 0x100,
    TERRAIN_MARK_BYTE3 = 0x01000000,
    WATER_LIFT = 0x5a,
    CANAL_BUILDING = 0x8a,
    QUEUE_SIZE = 1000,
    FILL_STEPS = 0xcb10,
    GRID = 0xe4,
    FLOOD_LISTS = 30
};

static int canal_unvisited(const PharaohFloodCanalContext *c, int32_t tile)
{
    return (c->terrain[tile] & TERRAIN_CANAL) != 0 && c->visited[tile] == 0;
}

/* Mark the 5x5 area centred on `tile` (terrain byte 3 bit 0). */
static void mark_area(PharaohFloodCanalContext *c, int32_t tile)
{
    *c->mark_cursor = tile - (2 * GRID + 2);
    for (int32_t row = 0; row < 5; ++row) {
        for (int32_t col = 0; col < 5; ++col) {
            c->terrain[*c->mark_cursor + col] |= TERRAIN_MARK_BYTE3;
        }
        *c->mark_cursor += GRID;
    }
}

/* 0x00468590: breadth-first fill of connected canal tiles from `tile`. A tile
   blocked by terrain bit 4 repeats until the native step limit, as natively. */
void pharaoh_canal_flood_fill(PharaohFloodCanalContext *c, int32_t tile)
{
    int32_t threshold;
    int32_t step = 1;
    int more;

    if ((c->terrain[tile] & TERRAIN_CANAL) == 0) {
        return;
    }
    threshold = *c->canal_image_base + 0x30;
    pharaoh_memory_fill_bytes((uint32_t *)(void *)c->queue, 4000, 0);
    *c->queue_head = 0;
    *c->queue_tail = 0;
    do {
        if ((c->terrain[tile] & TERRAIN_WATER_BLOCK) == 0) {
            const int32_t id = c->building_ids[tile];
            int32_t next = -1;

            if ((id == 0 || c->buildings[id].building_type == CANAL_BUILDING) &&
                    threshold <= (int32_t)c->tile_images[tile] &&
                    (c->footprint_flags[tile] & 0x80) == 0) {
                c->tile_images[tile] -= 0x30;
            }
            c->visited[tile] = 1;
            for (int32_t k = 0; k < 4; ++k) {
                const int32_t neighbor = tile + c->neighbor_offsets[k];
                const int32_t nid = c->building_ids[neighbor];

                if (nid != 0 && c->buildings[nid].building_type == WATER_LIFT) {
                    uint8_t *flag = &c->buildings[nid].farm_water_access;
                    if (*flag == 0) {
                        *flag = 2;
                        pharaoh_map_update_water_lift_image(c->surface, c->footprint_map,
                            c->water_lift, nid);
                    }
                } else if (canal_unvisited(c, neighbor)) {
                    mark_area(c, neighbor);
                    if (next == -1) {
                        next = neighbor;
                    } else {
                        c->queue[(*c->queue_tail)++] = neighbor;
                        if (*c->queue_tail > QUEUE_SIZE - 1) {
                            *c->queue_tail = 0;
                        }
                    }
                }
            }
            if (next == -1) {
                if (*c->queue_head == *c->queue_tail) {
                    return;
                }
                next = c->queue[(*c->queue_head)++];
                if (*c->queue_head > QUEUE_SIZE - 1) {
                    *c->queue_head = 0;
                }
            }
            tile = next;
            if (tile < 0) {
                return;
            }
        }
        more = step < FILL_STEPS;
        ++step;
    } while (more);
}

/* 0x004BECC0 */
void pharaoh_fill_canal_at(PharaohFloodCanalContext *c, const PharaohFloodTile *t)
{
    if (canal_unvisited(c, t->grid_offset)) {
        pharaoh_canal_flood_fill(c, t->grid_offset);
    }
}

static void fill_list(PharaohFloodCanalContext *c, const PharaohFloodList *list)
{
    if (list->count == 0) {
        return;
    }
    for (const PharaohFloodSortedLink *link = list->head_link; link != NULL;) {
        const PharaohFloodTile *item = link->item;
        link = link->next;
        if (item == NULL) {
            break;
        }
        pharaoh_fill_canal_at(c, item);
    }
}

/* 0x004BEB90: fill canals from the current flood list and the next two. */
void pharaoh_floods_fill_canals(PharaohFloodCanalContext *c)
{
    PharaohFloodWorld *w = c->world;
    const int32_t current = w->current_list;

    fill_list(c, &w->lists[current < FLOOD_LISTS ? current : FLOOD_LISTS - 1]);
    if (w->current_list + 1 < FLOOD_LISTS) {
        fill_list(c, &w->lists[w->current_list + 1]);
    }
    if (w->current_list + 2 < FLOOD_LISTS) {
        fill_list(c, &w->lists[w->current_list + 2]);
    }
}

/* 0x004BE640: announce the predicted flood quality when the flood state is 5. */
void FloodManagerFloodPredictionNotification(PharaohFloodCanalContext *c)
{
    const PharaohFloodWorld *w = c->world;
    const PharaohFloodPlayer *p = &c->players[*c->current_player];
    int32_t message;

    if (w->state != FloodStateEnded || w->has_floodplain == 0) {
        return;
    }
    *c->event54_popup = 1;
    switch ((FloodManagerGetFloodQuality(
                &w->settings,
                c->buildings, p->osiris_complex_building, p->osiris_complex_count) + 0x13) / 0x14) {
    case 0: message = MessageNilometerPredictionNoInundation; break;
    case 1: message = c->gods_enabled[0] == 0 ? MessageNilometerPredictionPoor : MessageNilometerPredictionPoorOsiris; break;
    case 2: message = c->gods_enabled[0] == 0 ? MessageNilometerPredictionMediocre : MessageNilometerPredictionMediocreOsiris; break;
    case 3: message = MessageNilometerPredictionGood; break;
    case 4: message = MessageNilometerPredictionExcellent; break;
    case 5: message = MessageNilometerPredictionPerfect; break;
    default: return;
    }
    pharaoh_city_message_post(c->messages, message, 0, 0, NULL, 0);
}
