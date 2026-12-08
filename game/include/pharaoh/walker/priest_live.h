#ifndef PHARAOH_PRIEST_LIVE_H
#define PHARAOH_PRIEST_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohPriestLive {
    void *user_data;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    int32_t (*god_index)(void *, int32_t building); /* 0x004C5120 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohPriestLive;
void pharaoh_walker_priest_action_live(const PharaohPriestLive *c); /* 0x00494010 */
#endif
