#include "walker/CombatReset.h"
#include "core/PercentageAdjust.h"
#include <string.h>
_Static_assert(sizeof(WalkerTypeProperties) == 0x38, "properties stride");
_Static_assert(offsetof(WalkerTypeProperties, speed) == 0x20, "speed offset");
/* 0x00461F90: no player counter update, unlike 0x00446650. */
void WalkerResetCombat(const WalkerCombatResetContext *c, int32_t walkerId)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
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
}
