#ifndef PHARAOH_WALKER_COMBAT_RESET_H
#define PHARAOH_WALKER_COMBAT_RESET_H
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohWalkerCombatResetContext {
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC */
} PharaohWalkerCombatResetContext;
void pharaoh_walker_reset_combat(const PharaohWalkerCombatResetContext *c, int32_t walker_id); /* 0x00461F90 */
#endif
