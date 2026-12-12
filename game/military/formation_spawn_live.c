#include "pharaoh/military/formation_spawn_live.h"
#include "pharaoh/military/army_update.h"
#include "pharaoh/scenario/player_record.h"
#include <stddef.h>
#include <string.h>
_Static_assert(sizeof(PharaohFormationCountRecord) == 0x90 &&
    offsetof(PharaohArmyFormation, x) == 0x2e && offsetof(PharaohArmyFormation, y) == 0x30,
    "formation stride");
void pharaoh_formation_spawn_members(const PharaohFormationSpawnContext *c, int32_t count,
    int32_t formation_id, int32_t fallback_x, int32_t fallback_y)
{
    const PharaohFormationCountRecord *f = &c->formations[formation_id];
    int16_t building_id = f->fields.building_id;
    if (count > 0) {
        const PharaohBuildingTypeRecord *b = &c->buildings[building_id];
        do {
            const PharaohScenarioPlayerRuntime *p =
                (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
            const PharaohArmyFormation *formation = (const PharaohArmyFormation *)(const void *)f;
            int32_t x = p->kingdom_entry_x, y = p->kingdom_entry_y;
            if (!pharaoh_legion_citizen_route_no_ferry(c->route, x, y,
                    formation->x, formation->y)) {
                p = (const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player;
                x = p->kingdom_exit_x; y = p->kingdom_exit_y;
                if (!pharaoh_legion_citizen_route_no_ferry(c->route, x, y,
                        formation->x, formation->y)) {
                    x = fallback_x; y = fallback_y;
                }
            }
            int32_t id = pharaoh_walker_create(c->create, b->player, f->fields.type, x, y, 0);
            --count;
            c->walkers[id].formation_id_60 = (int16_t)formation_id;
            c->walkers[id].formation_at_rest = 1;
            c->walkers[id].action_state = 0x10;
        } while (count != 0);
    }
    pharaoh_formation_calculate_figures(c->counts);
}
