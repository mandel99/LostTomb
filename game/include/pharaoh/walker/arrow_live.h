#ifndef PHARAOH_ARROW_LIVE_H
#define PHARAOH_ARROW_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"
#include "pharaoh/building/type_queries.h"

/* Arrow walkers: the player arrow (Pharaoh.exe 0x0049AC00, type 61) hits
   invaders found by 0x004B56D0; the enemy arrow (0x0049A5A0, type 59) hits the
   player walkers found by 0x004B5770 and marks the hit formation. */
typedef struct PharaohArrowLive {
    void *user_data;
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*find_invader)(void *,int32_t); /* 0x004B56D0 */
    int32_t (*find_player_walker)(void *,int32_t); /* 0x004B5770 */
    int32_t (*facing_away)(void *,int32_t,int32_t); /* 0x004B1D10 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*contact_loss)(void *,int32_t); /* 0x004B7AB0, takes a formation */
    void (*play_sound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohArrowLive;
void pharaoh_walker_arrow_action_live(const PharaohArrowLive *c); /* 0x0049AC00 */
void pharaoh_walker_enemy_arrow_action_live(const PharaohArrowLive *c); /* 0x0049A5A0 */
/* Player javelin walker (Pharaoh.exe 0x0049A880, type 60): thrown by player
   soldiers and warships at invaders; a kill raises the thrower's formation
   strength unless the victim is an animal. */
typedef struct PharaohJavelinLive {
    void *user_data;
    int32_t (*move_cross_country)(void *,int32_t,int32_t); /* 0x004B3FF0 */
    int32_t (*find_invader)(void *,int32_t); /* 0x004B56D0 */
    void (*die)(void *,int32_t); /* 0x004B5050 */
    void (*contact_loss)(void *,int32_t); /* 0x004B7AB0, takes a formation */
    uint8_t (*is_dangerous_animal)(void *,int32_t); /* 0x004EA9C0 */
    uint8_t (*is_herd_animal)(void *,int32_t); /* 0x004EA9A0 */
    void (*play_sound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohJavelinLive;
void pharaoh_walker_javelin_action_live(const PharaohJavelinLive *c); /* 0x0049A880 */
/* Tower ballista walker (Pharaoh.exe 0x0049AEB0, type 62): sits on its
   building's corner tile for the view orientation, aims at the nearest enemy
   in range and throws a type 60 javelin on the tenth tick of each shot. */
typedef struct PharaohBallistaLive {
    void *user_data;
    void (*detach_from_tile)(void *,int32_t); /* 0x004B5420 */
    void (*attach_to_tile)(void *,int32_t); /* 0x004B52F0 */
    int32_t (*find_target)(void *,int32_t,int32_t); /* 0x00499B50 */
    int32_t (*target_direction)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x0051CD80 */
    int32_t (*create_projectile)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x004B45C0 */
    void (*play_sound)(void *,int32_t); /* 0x0047D350 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *grid_origin; /* 0x00BCA2D8 */
    const int32_t *result_x; /* 0x00D3B4E4 */
    const int32_t *result_y; /* 0x00D3B4E0 */
    const int32_t *walker_type_stats; /* 0x007090D0, 56-byte entries */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohBallistaLive;
void pharaoh_walker_ballista_action_live(const PharaohBallistaLive *c); /* 0x0049AEB0 */
#endif
