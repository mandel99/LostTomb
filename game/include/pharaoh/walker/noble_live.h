#ifndef PHARAOH_NOBLE_LIVE_H
#define PHARAOH_NOBLE_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohNobleLive {
    void *user_data;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *walk_image; /* 0x00F56324 */
    const int32_t *corpse_image; /* 0x00F5632C */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohNobleLive;
void pharaoh_walker_noble_action_live(const PharaohNobleLive *c); /* 0x00496F20 */
#endif
