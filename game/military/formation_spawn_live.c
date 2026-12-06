#include "pharaoh/military/formation_spawn_live.h"
#include <stddef.h>
#include <string.h>
_Static_assert(sizeof(PharaohFormationCountRecord) == 0x90, "formation stride");
static int16_t read_i16(const void *p, size_t offset)
{
    int16_t value;
    memcpy(&value, (const uint8_t *)p + offset, sizeof(value));
    return value;
}
void pharaoh_formation_spawn_members(const PharaohFormationSpawnContext *c, int32_t count,
    int32_t formation_id, int32_t fallback_x, int32_t fallback_y)
{
    const PharaohFormationCountRecord *f = &c->formations[formation_id];
    int16_t building_id = read_i16(f, 6);
    if (count > 0) {
        const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
        do {
            const uint8_t *p = c->players + (size_t)*c->current_player * 0x49d8u;
            int32_t x = read_i16(p, 0x2778), y = read_i16(p, 0x277a);
            if (!pharaoh_legion_citizen_route_no_ferry(c->route, x, y,
                    read_i16(f, 0x2e), read_i16(f, 0x30))) {
                p = c->players + (size_t)*c->current_player * 0x49d8u;
                x = read_i16(p, 0x2780); y = read_i16(p, 0x2782);
                if (!pharaoh_legion_citizen_route_no_ferry(c->route, x, y,
                        read_i16(f, 0x2e), read_i16(f, 0x30))) {
                    x = fallback_x; y = fallback_y;
                }
            }
            int32_t id = pharaoh_walker_create(c->create, b->player, f->fields.type, x, y, 0);
            --count;
            c->walkers[id].formation_id_60 = (int16_t)formation_id;
            c->walkers[id].reserved_062[1] = 1; /* +0x63 */
            c->walkers[id].action_state = 0x10;
        } while (count != 0);
    }
    pharaoh_formation_calculate_figures(c->counts);
}
