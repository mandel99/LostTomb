#ifndef PHARAOH_RENDERING_MINIMAP_WALKERS_H
#define PHARAOH_RENDERING_MINIMAP_WALKERS_H
#include "pharaoh/military/army_update.h"
#include "pharaoh/rendering/minimap.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohMinimapWalkers {
    const PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohArmyFormation *formations; /* 0x00BCB9C8 */
    const int32_t *overlay; /* 0x00E94E0C */
    void *user_data;
    int32_t (*walker_matches_overlay)(void *,int32_t walker); /*004387D0*/
} PharaohMinimapWalkers;

int32_t pharaoh_minimap_walker_land_kind(const PharaohMinimapWalkers *,int32_t walker);
int32_t pharaoh_minimap_walker_other_kind(const PharaohMinimapWalkers *,int32_t walker);
void pharaoh_minimap_bind_walkers(PharaohMinimap *,PharaohMinimapWalkers *);
void pharaoh_minimap_bind_pixel_pair(PharaohMinimap *,PharaohGraphicsPrimitives *);
#endif
