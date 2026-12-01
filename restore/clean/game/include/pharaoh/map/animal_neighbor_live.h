#ifndef PHARAOH_ANIMAL_NEIGHBOR_LIVE_H
#define PHARAOH_ANIMAL_NEIGHBOR_LIVE_H
#include "pharaoh/map/animal_routing.h"
typedef struct PharaohAnimalNeighborLive {
    const PharaohAnimalRoutingContext *routing;
    void (*divide_fault)(void);
} PharaohAnimalNeighborLive;
/* Direct native caller 004EB43E tests AL only. */
uint8_t pharaoh_map_animal_neighbor_live(const PharaohAnimalNeighborLive *,int32_t,int32_t,int32_t,int32_t,int32_t *,int32_t *); /* 0x004EABF0 */
#endif
