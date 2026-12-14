#include "walker/BedouinLive.h"
#include "map/TerrainFlags.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
_Static_assert(sizeof(NativeLegionRecord)==0x90 && offsetof(NativeLegionRecord,herdKind)==0x69 &&
    offsetof(WalkerQueryRecord,crossCountrySetup.speedMultiplier)==0x59 && offsetof(WalkerQueryRecord,attackDirection)==0x13 &&
    offsetof(WalkerQueryRecord,combatDelay)==0x6a,"bedouin fields");

enum { BedouinFrames = 12, BedouinAttack = 5, BedouinCorpse = 4, };

void WalkerBedouinActionLive(const BedouinLive *c)
{
    int32_t id = *c->currentWalker, direction, frame;
    WalkerQueryRecord *w = &c->walkers[id];
    if ((c->terrain[w->gridOffset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->removeWalker(c->userData, id);
        return;
    }
    if (++w->animationFrame >= BedouinFrames) w->animationFrame = 0;
    w->cartImageId = 0;
    w->crossCountrySetup.speedMultiplier = 2;
    /* Native formation byte 0x69 marks a formation whose members die. */
    if (c->formations[w->formationIndex].herdKind) w->state = WalkerStateDead;
    c->soldierTick(c->userData);
    id = *c->currentWalker;
    w = &c->walkers[id];
    if (w->actionState == BedouinAttack) direction = (int8_t)w->attackDirection;
    else if ((int8_t)w->direction >= 8) direction = (int8_t)w->previousDirection;
    else direction = (int8_t)w->direction;
    direction -= *c->orientation;
    *c->imageDirection = direction;
    if (direction < 0) { direction += 8; *c->imageDirection = direction; }
    if (w->actionState == BedouinAttack) {
        c->playSound(c->userData, id, 10, 2);
        w = &c->walkers[*c->currentWalker];
        frame = w->combatDelay;
        if (frame < 12) w->imageId = *c->imageDirection + *c->fightImage;
        else w->imageId = *c->imageDirection + ((frame - 12) / 2) * 8 + *c->fightImage;
    } else if (w->actionState == BedouinCorpse) {
        w->imageId = *c->deathImage + c->corpseOffsets[w->waitTicks / 2];
    } else if (w->direction == 11) {
        w->imageId = *c->fightImage + (w->animationFrame >> 1) * 8 + direction;
    } else {
        w->imageId = *c->walkImage + w->animationFrame * 8 + direction;
    }
}
