#pragma once
#include "walker/RecordQueries.h"
#include "military/LegionOrders.h"
#include "military/FormationRecord.h"

/* Shared cells of the enemy and kingdom soldier actions. */
typedef struct EnemySoldierLive {
    void *userData;
    void (*removeWalker)(void *,int32_t); /* 0x004BD250 */
    void (*soldierTick)(void *); /* 0x004991A0 */
    void (*playSound)(void *,int32_t,int32_t,int32_t); /* 0x0053B4A0 */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const uint8_t *openPlay; /* 0x00784CBD, selects the first image set */
    const int32_t (*imageGroups)[2]; /* 0x00F55BB4, stride 8 */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const uint8_t *missileOffsets; /* 0x005D058C */
    const FormationRecord *formations; /* 0x00BCB9C8 */
    WalkerRecord *walkers; /* 0x00BCD5F8 */
} EnemySoldierLive;

void WalkerEnemyArcherActionLive(const EnemySoldierLive *c); /* 0x00497DC0, type 43 */
void WalkerEnemyInfantryActionLive(const EnemySoldierLive *c); /* 0x00497FC0, type 44 */
void WalkerEnemyChariotActionLive(const EnemySoldierLive *c); /* 0x00498160, type 45 */
void WalkerEnemySkirmisherActionLive(const EnemySoldierLive *c); /* 0x00498370, type 46 */
void WalkerEnemyHeavyArcherActionLive(const EnemySoldierLive *c); /* 0x004984A0, type 47 */
void WalkerEnemyHeavyInfantryActionLive(const EnemySoldierLive *c); /* 0x00498590, type 48 */
void WalkerBarbarianInfantryActionLive(const EnemySoldierLive *c); /* 0x004986B0, type 49 */
void WalkerBarbarianChariotActionLive(const EnemySoldierLive *c); /* 0x00498750, type 50 */
void WalkerBarbarianArcherActionLive(const EnemySoldierLive *c); /* 0x004987F0, type 51 */
void WalkerBarbarianHeavyArcherActionLive(const EnemySoldierLive *c); /* 0x004988B0, type 52 */
void WalkerEnemyEliteInfantryActionLive(const EnemySoldierLive *c); /* 0x00498A10, type 53 */
void WalkerKingdomInfantryActionLive(const EnemySoldierLive *c); /* 0x00498AD0, type 54 */
void WalkerKingdomArcherActionLive(const EnemySoldierLive *c); /* 0x00498C60, type 55 */
void WalkerKingdomChariotActionLive(const EnemySoldierLive *c); /* 0x00498DF0, type 56 */
