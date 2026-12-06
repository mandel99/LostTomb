#ifndef PHARAOH_WATER_DESTINATION_LIVE_H
#define PHARAOH_WATER_DESTINATION_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/map/terrain_queries.h"
typedef struct PharaohDirectionPair32 {int32_t x,y;} PharaohDirectionPair32;
typedef struct PharaohWaterDestinationLive {
    PharaohWalkerQueryRecord *walkers;
    PharaohRandomGeneratorContext random;
    const uint32_t *terrain;
    const int32_t *directions; /* 0x005E4E0C, eight entries */
    const PharaohDirectionPair32 *coordinates; /* 0x005E4E30, eight pairs; native reads low WORD */
    const PharaohMapRingActorSearch *search;
    void *user;
    uint32_t (*other_destination)(void *,int32_t); /* 0x004EC990, full EAX */
} PharaohWaterDestinationLive;
uint32_t pharaoh_walker_water_destination_live(const PharaohWaterDestinationLive *,int32_t,uint32_t); /*004EC4A0*/
#endif
