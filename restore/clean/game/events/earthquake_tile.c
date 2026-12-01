/* One earthquake step on a tile. */
#include "pharaoh/events/earthquake_tile.h"

void pharaoh_earthquake_break_tile(const PharaohEarthquakeTileState *s,
    const PharaohEarthquakeTileOperations *o, int32_t x, int32_t y)
{
    const int32_t tile = *s->grid_start + y * 0xe4 + x;
    const int32_t building = s->building_ids[tile];

    if (building != 0) {
        o->destroy_by_fire(o->user_data, building, 0);
        o->destroy_linked(o->user_data, building, 1);
        o->sound(o->user_data, 0x11);
    }
    if (s->building_ids[tile] != 0) {
        s->buildings[s->building_ids[tile]].state = 5;
    }
    s->terrain[tile] = 0;
    o->set_fault_image(o->user_data, x, y, 1);
    o->refresh_gardens(o->user_data);
    o->refresh_roads(o->user_data);
    o->refresh_paved(o->user_data, 0, 0, *s->map_width - 1, *s->map_height - 1, 1);
    o->routing_citizen(o->user_data, x - 1, y - 1, x + 1, y + 1, 1);
    o->routing_noncitizen(o->user_data, x - 1, y - 1, x + 1, y + 1);
    o->routing_walls(o->user_data);
    o->spawn_dust(o->user_data, x, y, 1, 1);
}
