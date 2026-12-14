#include "walker/TileTargetLive.h"
#include "walker/WalkerStateIds.h"

enum { Corpse = 4 };

/* First walker on the tile that is alive, not a corpse, of a targetable type that
   differs from the searcher's, and not a boat. The targetable flag is the DWORD
   just before the type's 56-byte stats entry. */
int32_t WalkerTileTargetLive(const TileTargetLive *c, int32_t gridOffset, int32_t selfId)
{
    int32_t id = c->walkerGrid[gridOffset];
    while (id != 0) {
        const WalkerQueryRecord *w = &c->walkers[id];
        if (selfId != id && w->state != WalkerStateUnused && w->actionState != Corpse &&
            WalkerTypeStatsRow(c->walkerTypeStats, w->type)->category != 0 &&
            c->walkers[selfId].type != w->type && !c->isBoat(c->userData, w->type))
            return id;
        id = c->walkers[id].nextWalkerIdOnSameTile;
    }
    return 0;
}
