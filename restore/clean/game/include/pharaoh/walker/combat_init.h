#ifndef PHARAOH_WALKER_COMBAT_INIT_H
#define PHARAOH_WALKER_COMBAT_INIT_H

#include <stdint.h>

#include "pharaoh/walker/record_queries.h"

typedef struct PharaohWalkerCombatInitContext {
    PharaohWalkerQueryRecord *walkers;
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC, stride 0x38 */
    uint8_t *players;                              /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;                /* 0x00EAAC28 */
} PharaohWalkerCombatInitContext;

/* Complete typed C translation of Pharaoh.exe 0x00446650: fill a walker's
   combat block from its type properties and count it for the player
   (DWORD +0x49A0). */
void pharaoh_walker_init_combat(PharaohWalkerCombatInitContext *c, int32_t walker_id);

#endif
