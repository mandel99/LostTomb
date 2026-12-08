#ifndef PHARAOH_BEDOUIN_LIVE_H
#define PHARAOH_BEDOUIN_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/military/legion_orders.h"

typedef struct PharaohBedouinLive {
    void *user_data;
    void (*remove_walker)(void *,int32_t); /* 0x004BD250 */
    void (*soldier_tick)(void *); /* 0x004991A0 */
    void (*play_sound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F56E24 */
    const int32_t *death_image; /* 0x00F56E2C */
    const int32_t *fight_image; /* 0x00F56E34 */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const PharaohNativeLegionRecord *formations; /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohBedouinLive;
void pharaoh_walker_bedouin_action_live(const PharaohBedouinLive *c); /* 0x004AF7C0 */
#endif
