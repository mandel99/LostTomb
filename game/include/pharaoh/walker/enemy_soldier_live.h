#ifndef PHARAOH_ENEMY_SOLDIER_LIVE_H
#define PHARAOH_ENEMY_SOLDIER_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"

/* Shared cells of the enemy and kingdom soldier actions. */
typedef struct PharaohEnemySoldierLive {
    void *user_data;
    void (*remove_walker)(void *,int32_t); /* 0x004BD250 */
    void (*soldier_tick)(void *); /* 0x004991A0 */
    void (*play_sound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const uint8_t *open_play; /* 0x00784CBD, selects the first image set */
    const int32_t (*image_groups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const uint8_t *missile_offsets; /* 0x005D058C */
    const PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohEnemySoldierLive;

void pharaoh_walker_enemy_archer_action_live(const PharaohEnemySoldierLive *c); /* 0x00497DC0, type 43 */
void pharaoh_walker_enemy_infantry_action_live(const PharaohEnemySoldierLive *c); /* 0x00497FC0, type 44 */
void pharaoh_walker_enemy_chariot_action_live(const PharaohEnemySoldierLive *c); /* 0x00498160, type 45 */
void pharaoh_walker_enemy46_action_live(const PharaohEnemySoldierLive *c); /* 0x00498370, type 46 */
void pharaoh_walker_enemy47_action_live(const PharaohEnemySoldierLive *c); /* 0x004984A0, type 47 */
void pharaoh_walker_enemy48_action_live(const PharaohEnemySoldierLive *c); /* 0x00498590, type 48 */
void pharaoh_walker_enemy49_action_live(const PharaohEnemySoldierLive *c); /* 0x004986B0, type 49 */
void pharaoh_walker_enemy50_action_live(const PharaohEnemySoldierLive *c); /* 0x00498750, type 50 */
void pharaoh_walker_enemy51_action_live(const PharaohEnemySoldierLive *c); /* 0x004987F0, type 51 */
void pharaoh_walker_enemy52_action_live(const PharaohEnemySoldierLive *c); /* 0x004988B0, type 52 */
void pharaoh_walker_enemy53_action_live(const PharaohEnemySoldierLive *c); /* 0x00498A10, type 53 */
void pharaoh_walker_kingdom_infantry_action_live(const PharaohEnemySoldierLive *c); /* 0x00498AD0, type 54 */
void pharaoh_walker_kingdom_archer_action_live(const PharaohEnemySoldierLive *c); /* 0x00498C60, type 55 */
void pharaoh_walker_kingdom_chariot_action_live(const PharaohEnemySoldierLive *c); /* 0x00498DF0, type 56 */
#endif
