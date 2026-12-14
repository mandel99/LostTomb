/* Combat fields of a newly created fighting walker. */
#include "walker/CombatInit.h"

#include <stddef.h>
#include <string.h>

#include "core/PercentageAdjust.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(WalkerTypeProperties) == 0x38, "native walker property stride");

_Static_assert(offsetof(WalkerRecord, unusedCombatCell) == 0x124 &&
    offsetof(WalkerRecord, marchTilesMoved) == 0x134 &&
    offsetof(WalkerRecord, hunterBuildingId) == 0x138 &&
    offsetof(WalkerRecord, fastRunTileLimit) == 0x140 &&
    offsetof(WalkerRecord, framesPerImage) == 0x144 &&
    offsetof(WalkerRecord, frameTick) == 0x148 &&
    offsetof(WalkerRecord, combatAttack) == 0x150 &&
    offsetof(WalkerRecord, movementPhase) == 0x154 &&
    offsetof(WalkerRecord, combatAttackBonus) == 0x158 &&
    offsetof(CityRecord, boatsOut) == 0x49a0,
    "combat init fields keep the native offsets");

void WalkerInitCombat(WalkerCombatInitContext *c, int32_t walkerId)
{
    WalkerRecord *w = &c->walkers[walkerId];
    CityRecord *player =
        c->players + *c->currentPlayer;

    w->unusedCombatCell = 0;
    w->hitPoints = c->properties[w->type].maximumDamage;
    w->maximumHitPoints = c->properties[w->type].maximumDamage;
    w->hasLegionAboard = 0;
    w->hunterBuildingId = 0;
    w->marchTilesMoved = 0;
    w->movementSpeed = c->properties[w->type].speed;
    w->fastRunTileLimit = c->properties[w->type].fastRunTileLimit;
    w->framesPerImage = c->properties[w->type].modelColumnM;
    w->frameTick = c->properties[w->type].modelColumnN;
    w->combatAttack = c->properties[w->type].attack;
    w->movementPhase = 0;
    w->combatAttackBonus = AdjustByPercentage(c->properties[w->type].attack, 20);
    player->boatsOut = (int32_t)((uint32_t)player->boatsOut + 1u);
}
