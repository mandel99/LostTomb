#ifndef PHARAOH_RANDOM_DESTINATION_LIVE_H
#define PHARAOH_RANDOM_DESTINATION_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/map/terrain_queries.h"
typedef struct PharaohRandomDestinationContext {
    PharaohWalkerQueryRecord *walkers;
    PharaohRandomGeneratorContext random;
    const uint32_t *terrain;
    const PharaohMapRingActorSearch *search;
} PharaohRandomDestinationContext;
uint32_t pharaoh_walker_random_destination_live(const PharaohRandomDestinationContext *,int32_t,uint32_t); /* 004ECA70 */
#include "pharaoh/walker/create.h"
#include "pharaoh/building/lifecycle.h"
typedef struct PharaohFloodEffectsContext {
    const int32_t *suppressed;      /* 0x00605A3C */
    const int32_t *current_walker;  /* 0x00D056F8 */
    const uint8_t *scenario_flag;   /* 0x00784CB1 */
    const int16_t *spawn_x;         /* 0x00784B74, 8 entries */
    const int16_t *spawn_y;         /* 0x00784B84, 8 entries */
    PharaohRandomGeneratorContext random;
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    PharaohWalkerCreateContext *create;
    PharaohLifecycleContext *lifecycle;
    PharaohWalkerQueryRecord *walkers;
} PharaohFloodEffectsContext;
void pharaoh_flood_spawn_effects_live(const PharaohFloodEffectsContext *,int32_t,int32_t,int32_t); /* 004BBD40 */
#include "pharaoh/runtime/digital_sound_stream.h"
typedef struct PharaohLocustEventContext {
    int32_t *countdown,*ambient_flag;
    const int32_t *current_month,*map_width,*highest_building,*current_player;
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    PharaohRandomGeneratorContext random;
    PharaohWalkerCreateContext *create;
    PharaohWalkerTileChainContext *tile_chain;
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *sound_ops;
    void *user_data;
    int32_t (*previous_flood_month)(void *); /* 004BECF0: native flood object binding */
} PharaohLocustEventContext;
void pharaoh_locust_event_start_live(const PharaohLocustEventContext *); /* 004E7700 */
#endif
