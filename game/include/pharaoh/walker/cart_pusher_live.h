#ifndef PHARAOH_CART_PUSHER_LIVE_H
#define PHARAOH_CART_PUSHER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Cart pusher walker (Pharaoh.exe 0x0048B620): waits at its producer until a
   destination accepts the load, pushes the cart there, unloads into the storage
   yard, granary, workshop or recruiter and walks home. */
typedef struct PharaohCartPusherLive {
    void *user_data;
    void (*melee)(void *,int32_t); /* 0x004B17D0 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    void (*cart_image)(void *,int32_t); /* 0x0048B4A0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    uint32_t (*choose_destination)(void *,int32_t,int32_t); /* 0x0048AE50 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*follow_link)(void *,int32_t); /* 0x00475B50, result unused */
    int32_t (*storage_deliver)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045B2A0 */
    int32_t (*granary_add)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0045E220 */
    int32_t (*workshop_add)(void *,int32_t,int32_t,int32_t); /* 0x0045FE20 */
    int32_t (*recruiter_add)(void *,int32_t,int32_t,int32_t); /* 0x00460890 */
    void (*finish)(void *,int32_t,int32_t,int32_t); /* 0x0048AEF0 */
    uint8_t (*is_farm)(void *,int32_t); /* 0x00488030, this=00BCA350 */
    uint8_t (*farm_occupied)(void *,int32_t); /* 0x004894A0, this=00BCA350 */
    uint8_t (*queued_for_ferry)(void *,int32_t); /* 0x004A35E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *flood_state; /* 0x00D386D4 */
    int32_t *understaffed; /* 0x00D05628 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const uint8_t *road_networks; /* 0x00A76AEC, per tile */
    const uint8_t *land_routing; /* 0x00EE0C50, per tile */
    const uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohCartPusherLive;
void pharaoh_walker_cart_pusher_action_live(const PharaohCartPusherLive *c); /* 0x0048B620 */
#endif
