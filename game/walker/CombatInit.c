/* Combat fields of a newly created fighting walker. */
#include "walker/CombatInit.h"

#include <stddef.h>
#include <string.h>

#include "core/PercentageAdjust.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(WalkerTypeProperties) == 0x38, "native walker property stride");

_Static_assert(offsetof(WalkerQueryRecord, transportState124) == 0x124 &&
    offsetof(WalkerQueryRecord, combatActionCounter134) == 0x134 &&
    offsetof(WalkerQueryRecord, hunterBuildingId) == 0x138 &&
    offsetof(WalkerQueryRecord, fastRunTileLimit) == 0x140 &&
    offsetof(WalkerQueryRecord, combatProperty144) == 0x144 &&
    offsetof(WalkerQueryRecord, frameTick) == 0x148 &&
    offsetof(WalkerQueryRecord, combatAttack) == 0x150 &&
    offsetof(WalkerQueryRecord, transportState154) == 0x154 &&
    offsetof(WalkerQueryRecord, combatAttackBonus) == 0x158 &&
    offsetof(ScenarioPlayerRuntime, boatsOut) == 0x49a0,
    "combat init fields keep the native offsets");

void WalkerInitCombat(WalkerCombatInitContext *c, int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    ScenarioPlayerRuntime *player =
        (ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer;

    w->transportState124 = 0;
    w->hitPoints = c->properties[w->type].maximumDamage;
    w->maximumHitPoints = c->properties[w->type].maximumDamage;
    w->transportState130 = 0;
    w->hunterBuildingId = 0;
    w->combatActionCounter134 = 0;
    w->movementSpeed = c->properties[w->type].speed;
    w->fastRunTileLimit = c->properties[w->type].fastRunTileLimit;
    w->combatProperty144 = c->properties[w->type].modelColumnM;
    w->frameTick = c->properties[w->type].modelColumnN;
    w->combatAttack = c->properties[w->type].attack;
    w->transportState154 = 0;
    w->combatAttackBonus = AdjustByPercentage(c->properties[w->type].attack, 20);
    player->boatsOut = (int32_t)((uint32_t)player->boatsOut + 1u);
}
