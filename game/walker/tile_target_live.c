#include "pharaoh/walker/tile_target_live.h"
#include "pharaoh/walker/walker_state_ids.h"

enum { Corpse = 4 };

/* First walker on the tile that is alive, not a corpse, of a targetable type that
   differs from the searcher's, and not a boat. The targetable flag is the DWORD
   just before the type's 56-byte stats entry. */
int32_t pharaoh_walker_tile_target_live(const PharaohTileTargetLive *c, int32_t grid_offset, int32_t self_id)
{
    int32_t id = c->walker_grid[grid_offset];
    while (id != 0) {
        const PharaohWalkerQueryRecord *w = &c->walkers[id];
        if (self_id != id && w->state != WalkerStateUnused && w->action_state != Corpse &&
            pharaoh_walker_type_stats_row(c->walker_type_stats, w->type)->category != 0 &&
            c->walkers[self_id].type != w->type && !c->is_boat(c->user_data, w->type))
            return id;
        id = c->walkers[id].next_walker_id_on_same_tile;
    }
    return 0;
}
