#ifndef PHARAOH_NAVAL_WALKERS_LIVE_H
#define PHARAOH_NAVAL_WALKERS_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/ring_queue.h"

/* Transport ship walker (Pharaoh.exe 0x004A4FD0): dispatches the transport sailing
   helpers by action state and draws the hull, sinking and wreck frames. */
typedef struct PharaohTransportShipLive {
    void *user_data;
    void (*flood_move_to_dry)(void *,void *,int32_t); /* 0x004BE4A0, receiver first */
    void (*water_tile_next_to)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    int32_t (*scale_to_percent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    void (*assign_dock)(void *,int32_t); /* 0x004A45D0 */
    void (*sink)(void *,int32_t); /* 0x004A46F0 */
    void (*wait_at_building)(void *,int32_t,int32_t,int32_t *); /* 0x004A4770 */
    void (*move_to_dock)(void *,int32_t,int32_t *); /* 0x004A4950 */
    void (*evade)(void *,int32_t,int32_t *); /* 0x004A4A80 */
    void (*sail_to_dock)(void *,int32_t,int32_t *); /* 0x004A4C40 */
    void (*sail_to_legion)(void *,int32_t,int32_t *); /* 0x004A4D00 */
    void (*sail_to_landing)(void *,int32_t,int32_t *); /* 0x004A4E10 */
    void (*docked)(void *,int32_t); /* 0x004A4F60 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    int32_t (*sweep_has_passed)(void *,int32_t,int32_t); /* 0x0047A1C0 */
    void *flood_world; /* 0x00D05720 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const uint8_t *exit_point_x; /* 0x00784C8C */
    const uint8_t *exit_point_y; /* 0x00784C8E */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *selected_transport; /* 0x00D05700 */
    const int32_t *selected_transport_active; /* 0x00D05708 */
    const int32_t *sail_image; /* 0x00F55DFC */
    const int32_t *sink_image; /* 0x00F55E04 */
    const int32_t *idle_image; /* 0x00F55E0C */
    const int32_t *wreck_image; /* 0x00F56E14 */
    const int32_t *marker_image; /* 0x00F56B2C */
    const int32_t *swept_sail_image; /* 0x00F571A4 */
    const int32_t *swept_sink_image; /* 0x00F571AC */
    const int32_t *swept_idle_image; /* 0x00F571B4 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohTransportShipLive;
void pharaoh_walker_transport_ship_action_live(const PharaohTransportShipLive *c); /* 0x004A4FD0 */

/* Warship walker (Pharaoh.exe 0x004A7030): sails off when recalled by an event,
   counts as a soldier, dispatches the warship helpers by action state and draws
   without storing the shared image direction. */
typedef struct PharaohWarshipLive {
    void *user_data;
    void (*remove_route)(void *,int32_t); /* 0x004B3250 */
    void (*water_tile_next_to)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    int32_t (*scale_to_percent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    void (*assign_dock)(void *,int32_t); /* 0x004A45D0 */
    void (*sink)(void *,int32_t); /* 0x004AD340 */
    void (*wait_at_wharf)(void *,int32_t,int32_t *); /* 0x004A58E0 */
    void (*fire_at_enemy)(void *,int32_t); /* 0x004A6BF0 */
    void (*sail_to_destination)(void *,int32_t,int32_t *); /* 0x004A6890 */
    void (*move_to_attack)(void *,int32_t,int32_t *); /* 0x004A6160 */
    void (*patrol)(void *,int32_t,int32_t *); /* 0x004A6300 */
    void (*evade)(void *,int32_t,int32_t *); /* 0x004A6970 */
    void (*return_to_dock)(void *,int32_t,int32_t *); /* 0x004A6B40 */
    void (*face_enemy)(void *,int32_t); /* 0x004A6CC0 */
    void (*attack_ship)(void *,int32_t,int32_t *); /* 0x004A6D40 */
    void (*move_ticks)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    void (*refresh_route)(void *,int32_t); /* 0x004B3340 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const uint8_t *exit_point_x; /* 0x00784C8C */
    const uint8_t *exit_point_y; /* 0x00784C8E */
    const int32_t *orientation; /* 0x00BCA2E0 */
    const int32_t *selected_warship; /* 0x00D05704 */
    const int32_t *selected_warship_active; /* 0x00D0570C */
    const int32_t *sail_image; /* 0x00F56154 */
    const int32_t *sink_image; /* 0x00F5615C */
    const int32_t *idle_image; /* 0x00F56164 */
    const int32_t *wreck_image; /* 0x00F56E14 */
    const int32_t *marker_image; /* 0x00F56B2C */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWarshipLive;
void pharaoh_walker_warship_action_live(const PharaohWarshipLive *c); /* 0x004A7030 */

/* Ferry walker (Pharaoh.exe 0x004A3B70): shuttles queued walkers between its two
   linked landings, waiting longer when the landing is short of laborers. */
typedef struct PharaohFerryLive {
    void *user_data;
    int32_t (*scale_to_percent)(void *,int32_t,int32_t); /* 0x004CDE60 */
    int32_t (*passenger_count)(void *,int32_t); /* 0x004A34B0 */
    int32_t (*queue_size)(void *,const PharaohFerryQueueRecord *); /* 0x004F6630, receiver first */
    void (*board_passengers)(void *,int32_t,int32_t,int32_t); /* 0x004A36E0 */
    void (*water_tile_next_to)(void *,int32_t,int32_t,int32_t); /* 0x004806C0 */
    void (*unload)(void *,int32_t,int32_t); /* 0x004A38A0 */
    void (*wait_schedule)(void *,int32_t,int32_t); /* 0x004A3B00 */
    void (*corpse_tick)(void *,int32_t); /* 0x004B1D50 */
    int32_t (*sweep_has_passed)(void *,int32_t,int32_t); /* 0x0047A1C0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *labor_models; /* 0x00705EB8, 40-byte entries, laborers first */
    PharaohFerryQueueRecord *ferry_queues; /* 0x00EAAF68 */
    PharaohFerryPathRecord *paths; /* 0x009784D8, index walker +0x11C */
    const int32_t *sail_image; /* 0x00F5613C */
    const int32_t *sink_image; /* 0x00F56144 */
    const int32_t *idle_image; /* 0x00F5614C */
    const int32_t *wreck_image; /* 0x00F56E14 */
    const int32_t *swept_sail_image; /* 0x00F571BC */
    const int32_t *swept_sink_image; /* 0x00F571C4 */
    const int32_t *swept_idle_image; /* 0x00F571CC */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFerryLive;
void pharaoh_walker_ferry_action_live(const PharaohFerryLive *c); /* 0x004A3B70 */
#endif
