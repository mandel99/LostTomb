/* Combat fields of a newly created fighting walker. */
#include "pharaoh/walker/combat_init.h"

#include <stddef.h>
#include <string.h>

#include "pharaoh/core/percentage_adjust.h"

_Static_assert(sizeof(PharaohWalkerTypeProperties) == 0x38, "native walker property stride");

static void set_dword(PharaohWalkerQueryRecord *w, size_t offset, int32_t v)
{
    memcpy((uint8_t *)w + offset, &v, sizeof v);
}

void pharaoh_walker_init_combat(PharaohWalkerCombatInitContext *c, int32_t walker_id)
{
    PharaohWalkerQueryRecord *w = &c->walkers[walker_id];
    int32_t count;

    set_dword(w, 0x124, 0);
    w->hit_points = c->properties[w->type].maximum_damage;
    w->maximum_hit_points = c->properties[w->type].maximum_damage;
    ((uint8_t *)w)[0x130] = 0;
    set_dword(w, 0x138, 0);
    set_dword(w, 0x134, 0);
    w->movement_speed = c->properties[w->type].speed;
    set_dword(w, 0x140, c->properties[w->type].fast_run_tile_limit);
    set_dword(w, 0x144, c->properties[w->type].model_column_m);
    set_dword(w, 0x148, c->properties[w->type].model_column_n);
    set_dword(w, 0x150, c->properties[w->type].attack);
    ((uint8_t *)w)[0x154] = 0;
    set_dword(w, 0x158, pharaoh_adjust_by_percentage(c->properties[w->type].attack, 0x14));
    memcpy(&count, c->players + (size_t)*c->current_player * 0x49d8u + 0x49a0u, sizeof count);
    ++count;
    memcpy(c->players + (size_t)*c->current_player * 0x49d8u + 0x49a0u, &count, sizeof count);
}
