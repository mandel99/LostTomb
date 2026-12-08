#ifndef PHARAOH_FESTIVAL_PRIEST_LIVE_H
#define PHARAOH_FESTIVAL_PRIEST_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"

typedef struct PharaohFestivalPriestLive {
    void *user_data;
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*temple_god)(void *,int32_t); /* 0x004C5120 */
    PharaohCrtRandom *crt_random; /* 0x00604950 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *festival_x; /* city 0x00EA6010 of the current player */
    const int32_t *festival_y; /* city 0x00EA6014 of the current player */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    const int32_t *walker_type_speeds; /* 0x007090EC, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFestivalPriestLive;
void pharaoh_walker_festival_priest_action_live(const PharaohFestivalPriestLive *c); /* 0x004ACEB0 */
#endif
