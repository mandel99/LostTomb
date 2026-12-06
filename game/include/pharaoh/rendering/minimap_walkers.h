#ifndef PHARAOH_RENDERING_MINIMAP_WALKERS_H
#define PHARAOH_RENDERING_MINIMAP_WALKERS_H
#include "pharaoh/military/army_update.h"
#include "pharaoh/rendering/minimap.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohMinimapWalkers {
    const PharaohWalkerQueryRecord *walkers;
    const PharaohArmyFormation *formations;
    const int32_t *overlay;
    void *user_data;
    int32_t (*walker_matches_overlay)(void *,int32_t walker); /*004387D0*/
} PharaohMinimapWalkers;

int32_t pharaoh_minimap_walker_land_kind(const PharaohMinimapWalkers *,int32_t walker);
int32_t pharaoh_minimap_walker_other_kind(const PharaohMinimapWalkers *,int32_t walker);
void pharaoh_minimap_bind_walkers(PharaohMinimap *,PharaohMinimapWalkers *);
void pharaoh_minimap_bind_pixel_pair(PharaohMinimap *,PharaohGraphicsPrimitives *);
#endif
