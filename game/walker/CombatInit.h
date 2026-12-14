#pragma once

#include <stdint.h>

#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct WalkerCombatInitContext {
    WalkerQueryRecord *walkers;
    const WalkerTypeProperties *properties; /* 0x007090CC, stride 0x38 */
    CityRecord *players;                              /* 0x00EA1870 */
    const uint32_t *currentPlayer;                /* 0x00EAAC28 */
} WalkerCombatInitContext;

/* Complete typed C translation of Pharaoh.exe 0x00446650: fill a walker's
   combat block from its type properties and count it for the player
   (DWORD +0x49A0). */
void WalkerInitCombat(WalkerCombatInitContext *c, int32_t walkerId);
