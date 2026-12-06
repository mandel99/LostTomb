#ifndef PHARAOH_TARGET_HERD_LIVE_H
#define PHARAOH_TARGET_HERD_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/map/terrain_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/core/crt_random.h"
typedef struct PharaohWalkerTargetLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC */
    const volatile int32_t *enabled; /* 0x00D0563C */
    const volatile int32_t *distance; /* 0x00BCD5EC */
    void *user;
    int32_t (*find_target)(void *,int32_t,int32_t); /* 0x00499B50 */
} PharaohWalkerTargetLive;
int32_t pharaoh_walker_check_target_live(const PharaohWalkerTargetLive *,int32_t); /* 00497CF0 */
typedef struct PharaohHerdActionLive {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    int16_t *slot_walkers;
    const PharaohMapRingActorSearch *search;
    const uint32_t *approach_kinds; /* 0x005E4DF0, 3 */
    const uint32_t *herd_kinds; /* 0x005E4DD0, 4 */
    int32_t *search_result_y; /* [scratch] only the stubbed ring search receives it */
    PharaohRandomGeneratorContext random; /* values D3B364, pool D3B1C8, index D3B1C4 */
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    void *user;
    uint32_t (*milliseconds)(void *); /* timeGetTime, IAT 0x0056F22C */
    uint8_t (*find_meeting_tile)(void *,int32_t,int32_t,int32_t,int32_t,int16_t *,int16_t *); /* 0x004EABF0 */
} PharaohHerdActionLive;
/* Native writes AL only; upper EAX requires a native ABI adapter if consumed. */
uint8_t pharaoh_walker_herd_action_live(const PharaohHerdActionLive *,int32_t); /* 004EB000 */
#endif
