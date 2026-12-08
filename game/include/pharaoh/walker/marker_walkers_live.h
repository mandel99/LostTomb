#ifndef PHARAOH_MARKER_WALKERS_LIVE_H
#define PHARAOH_MARKER_WALKERS_LIVE_H
#include "pharaoh/walker/record_queries.h"

/* Map flag walker (Pharaoh.exe 0x00494800, type 36): stands on the scenario
   point selected by its resource byte (entry, exit, invasion, river, fishing
   and herd points) and shows the matching flag. */
typedef struct PharaohMapFlagLive {
    void *user_data;
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_to_tile)(void *,int32_t); /* 0x004B52F0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const uint8_t *scenario; /* 0x007848D8, scenario metadata chunk */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohMapFlagLive;
void pharaoh_walker_map_flag_action_live(const PharaohMapFlagLive *c); /* 0x00494800 */

/* Water drift walker (Pharaoh.exe 0x0049B610, type 67): an animation on the
   water that hops once to a free water tile and dies after 36 frames. */
typedef struct PharaohWaterDriftLive {
    void *user_data;
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_to_tile)(void *,int32_t); /* 0x004B52F0 */
    int32_t (*find_free_water)(void *,int32_t); /* 0x00480E90 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohWaterDriftLive;
void pharaoh_walker_water_drift_action_live(const PharaohWaterDriftLive *c); /* 0x0049B610 */

/* Formation sentry walker (Pharaoh.exe 0x00499010, type 57): a soldier drawn
   with the tower sentry images; the soldier tick 0x004991A0 drives it. */
typedef struct PharaohFormationSentryLive {
    void *user_data;
    void (*set_dead)(void *,int32_t); /* 0x004BD250 */
    void (*soldier_tick)(void *); /* 0x004991A0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohFormationSentryLive;
void pharaoh_walker_formation_sentry_action_live(const PharaohFormationSentryLive *c); /* 0x00499010 */
/* River boat walker (Pharaoh.exe 0x00494B30, type 37): a hidden boat waits at
   the boat entry point, sails at half speed to the boat exit point and starts
   over; the longer the trip, the shorter the next wait. */
typedef struct PharaohRiverBoatLive {
    void *user_data;
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*move)(void *,int32_t,int32_t); /* 0x004A5DA0 */
    int32_t (*random)(void *); /* 0x00562348 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const uint32_t *current_player; /* 0x00EAAC28 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *editor_active; /* 0x00605A3C */
    const uint8_t *scenario; /* 0x007848D8, scenario metadata chunk */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const int32_t *sail_frames; /* 0x005DC7EC, 12 entries */
    const int32_t *row_frames; /* 0x005DC81C, 24 entries */
    const int32_t *raft_frames; /* 0x005DC87C, 24 entries, -1 hides */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohRiverBoatLive;
void pharaoh_walker_river_boat_action_live(const PharaohRiverBoatLive *c); /* 0x00494B30 */
#endif
