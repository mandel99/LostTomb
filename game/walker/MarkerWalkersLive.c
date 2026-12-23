#include "assets/ImageGroups.h"
#include "walker/MarkerWalkersLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "commerce/ResourceIds.h"
#include "map/TerrainFlags.h"
#include "scenario/PlayerRecord.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
#include "scenario/ScenarioMetadata.h"

enum {  GridWidth = 228 };

/* Map flag group indexes (0x00F55BB4 + index * 8). */
enum {
    FlagAnimationGroup = 408, /* 0x00F56874 */
    PointFlagGroup = 409,     /* 0x00F5687C */
    HerdFlagGroup = 396,      /* 0x00F56814 */
    RiverFlagGroup = 446,     /* 0x00F569A4 */
    OtherFlagGroup = 348,     /* 0x00F56694 */
    FishingFlagGroup = 713    /* 0x00F571FC */
};

_Static_assert(offsetof(ScenarioMetadata, earthquakeX) == 0x388 &&
    offsetof(ScenarioMetadata, riverEntryX) == 0x3b4 &&
    offsetof(ScenarioMetadata, fishingPointX) == 0x29c &&
    offsetof(ScenarioMetadata, shortEntryX) == 0x28c &&
    offsetof(ScenarioMetadata, wideEntryX) == 0x3e8 &&
    offsetof(ScenarioMetadata, seaLandingX) == 0x4ec &&
    offsetof(ScenarioMetadata, invasionPointX) == 0x2e8 &&
    offsetof(ScenarioMetadata, scenarioFlag) == 0x3d9, "marker scenario points");
/* The flags read the low byte of each scenario point coordinate. */
static uint8_t Low(int32_t coordinate)
{
    return (uint8_t)coordinate;
}

static int32_t Group(const int32_t (*groups)[2], int32_t index)
{
    return groups[index][0];
}

static void PlaceOnTile(WalkerRecord *w, int32_t gridOrigin)
{
    w->gridOffset = gridOrigin + w->x + w->y * GridWidth;
    w->crossCountryX = (int16_t)(w->crossCountryX + 7);
    w->crossCountryY = (int16_t)(w->crossCountryY + 7);
}

void WalkerMapFlagActionLive(const MapFlagLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerRecord *w = &c->walkers[id];
    const ScenarioMetadata *m = (const ScenarioMetadata *)(const void *)c->scenario;
    const uint32_t r = w->resourceId;
    int32_t image;

    if (++w->animationFrame >= 8) w->animationFrame = 0;
    w->imageId = w->animationFrame + Group(c->imageGroups, FlagAnimationGroup);
    c->detachFromTile(c->userData, id);
    w = &c->walkers[id];
    if (r == 1) {
        w->x = Low(m->earthquakeX); w->y = Low(m->earthquakeY);
        image = Group(c->imageGroups, PointFlagGroup);
    } else if (r == 2) {
        w->x = Low(m->landEntryX); w->y = Low(m->landEntryY);
        image = Group(c->imageGroups, PointFlagGroup) + 2;
    } else if (r == 3) {
        w->x = Low(m->landExitX); w->y = Low(m->landExitY);
        image = Group(c->imageGroups, PointFlagGroup) + 3;
    } else if (r == 12) {
        w->x = Low(m->riverEntryX); w->y = Low(m->riverEntryY);
        image = Group(c->imageGroups, PointFlagGroup) + 4;
    } else if (r == 13) {
        w->x = Low(m->riverExitX); w->y = Low(m->riverExitY);
        image = Group(c->imageGroups, PointFlagGroup) + 5;
    } else if (r >= 14 && r <= 21) {
        w->x = Low(m->fishingPointX[r - 14]); w->y = Low(m->fishingPointY[r - 14]);
        image = Group(c->imageGroups, FishingFlagGroup) + 7;
    } else if (r >= 22 && r <= 25) {
        w->x = Low(m->shortEntryX[r - 22]); w->y = Low(m->shortEntryY[r - 22]);
        image = Group(c->imageGroups, HerdFlagGroup) + 1;
    } else if (r >= 26 && r <= 29) {
        w->x = Low(m->wideEntryX[r - 26]); w->y = Low(m->wideEntryY[r - 26]);
        image = Group(c->imageGroups, HerdFlagGroup) + 5;
    } else if (r >= 30 && r <= 32) {
        w->x = Low(m->seaLandingX[r - 30]); w->y = Low(m->seaLandingY[r - 30]);
        image = Group(c->imageGroups, RiverFlagGroup);
    } else {
        /* Every other subtype reads the invasion rows as natively, out of their
           range included (subtype 50 is the first invasion point). */
        w->x = Low(m->invasionPointX[(int32_t)r - 50]); w->y = Low(m->invasionPointY[(int32_t)r - 50]);
        image = (int32_t)r - 50 < 8 ? Group(c->imageGroups, PointFlagGroup) + 1
                                    : Group(c->imageGroups, OtherFlagGroup);
    }
    w->cartImageId = image;
    w->crossCountryX = (int16_t)(w->x * 15);
    w->crossCountryY = (int16_t)(w->y * 15);
    PlaceOnTile(w, *c->gridOrigin);
    c->attachToTile(c->userData, id);
}

void WalkerWaterDriftActionLive(const WaterDriftLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerRecord *w = &c->walkers[id];

    w->isGhost = 0;
    w->heightAdjustedTicks = 0;
    w->isBoat = 1;
    if (++w->animationFrame >= 36) w->state = WalkerStateDead;
    if (w->waitTicks < 1000) {
        c->detachFromTile(c->userData, id);
        if (c->findFreeWater(c->userData, *c->currentWalker)) {
            w = &c->walkers[*c->currentWalker];
            w->x = (int16_t)*c->resultX;
            w->y = (int16_t)*c->resultY;
            w->crossCountryX = (int16_t)(w->x * 15);
            w->crossCountryY = (int16_t)(w->y * 15);
            PlaceOnTile(w, *c->gridOrigin);
        }
        c->attachToTile(c->userData, *c->currentWalker);
        w = &c->walkers[*c->currentWalker];
        w->waitTicks = 1000;
    }
    w->imageId = w->animationFrame + Group(c->imageGroups, ImageGroupWaterDrift); /* 0x00F56DBC */
}

void WalkerFormationSentryActionLive(const FormationSentryLive *c)
{
    const int32_t id = *c->currentWalker;
    WalkerRecord *w = &c->walkers[id];
    int32_t d, base;

    if ((c->terrain[w->gridOffset] & TerrainMaskWaterFloodplain) == TerrainMaskWaterFloodplain) {
        c->setDead(c->userData, id);
        return;
    }
    ++(c->players + *c->currentPlayer)->kingdomSoldiersPresent;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    w->cartImageId = 0;
    w->crossCountrySetup.speedMultiplier = 1;
    c->soldierTick(c->userData);
    w = &c->walkers[*c->currentWalker];
    if (w->actionState == WalkerActionFighting) d = (int8_t)w->attackDirection;
    else if ((int8_t)w->direction >= 8) d = (int8_t)w->previousDirection;
    else d = (int8_t)w->direction;
    d -= *c->orientation;
    *c->imageDirection = d;
    if (d < 0) {
        d += 8;
        *c->imageDirection = d;
    }
    base = Group(c->imageGroups, ImageGroupInfantryWalkAlternate); /* 0x00F563BC, tower sentry */
    if (w->direction == 11) w->imageId = base + (w->combatDelay - 12) / 2 * 8 + d;
    if (w->actionState == WalkerActionFighting) {
        w->imageId = w->combatDelay < 12 ? base + d : base + (w->combatDelay - 12) / 2 * 8 + d;
    } else if (w->actionState == SoldierActionDeployed) {
        w->imageId = Group(c->imageGroups, ImageGroupChariotWalk) + d; /* 0x00F55F04 */
    } else if (w->actionState == WalkerActionDying) {
        w->imageId = c->corpseOffsets[w->waitTicks / 2] + base + 0x98;
    } else {
        w->imageId = base + w->animationFrame * 8 + 0x30 + d;
    }
}

enum { BoatWaiting = 8, BoatSailing = 9, BoatArrived = 10,
    SailGroup = 422, FlagshipSailGroup = 432, RowGroup = 423, BargeGroup = 424, RaftGroup = 425 };

static int32_t NextWait(const RiverBoatLive *c, int16_t trip)
{
    if (trip >= 400) return c->random(c->userData) & 7;
    if (trip >= 200) return (c->random(c->userData) & 15) + 50;
    if (trip >= 100) return (c->random(c->userData) & 31) + 100;
    if (trip >= 50) return (c->random(c->userData) & 63) + 200;
    return c->random(c->userData) + 300;
}

void WalkerRiverBoatActionLive(const RiverBoatLive *c)
{
    WalkerRecord *w = &c->walkers[*c->currentWalker];
    const ScenarioMetadata *m = (const ScenarioMetadata *)(const void *)c->scenario;
    const int32_t speed = c->walkerTypes[w->type].speed;

    w->isBoat = 2;
    if (m->riverExitX == -1 || m->riverExitY == -1) return;
    w->isGhost = 0;
    w->cartImageId = 0;
    w->terrainUsage = TerrainUsageAny;
    if (w->actionState == BoatWaiting) {
        w->isGhost = 1;
        if (--w->waitTicks <= 0) {
            uint32_t *pending = &(c->players +
                *c->currentPlayer)->riverBoatPendingCargo;
            w->actionState = BoatSailing;
            w->waitTicks = 0;
            if (*pending != 0 && w->resourceId == ResourceNone) {
                w->hasSail = 1;
                *pending = 0;
            }
            w->destinationX = Low(m->riverExitX);
            w->destinationY = Low(m->riverExitY);
        }
    } else if (w->actionState == BoatSailing) {
        if (!w->skipNextMove) {
            w->skipNextMove = 1;
            ++w->waitTicks;
            c->move(c->userData, *c->currentWalker, speed);
            w = &c->walkers[*c->currentWalker];
            w->isGhost = 0;
            w->heightAdjustedTicks = 0;
            if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->actionState = BoatArrived;
        } else {
            w->skipNextMove = 0;
        }
    } else if (w->actionState == BoatArrived) {
        int32_t wait;
        w->isGhost = 1;
        w->hasSail = 0;
        w->actionState = BoatWaiting;
        wait = NextWait(c, w->waitTicks);
        w = &c->walkers[*c->currentWalker];
        w->waitTicks = (int16_t)wait;
        c->detachFromTile(c->userData, *c->currentWalker);
        w = &c->walkers[*c->currentWalker];
        w->x = Low(m->riverEntryX);
        w->y = Low(m->riverEntryY);
        w->gridOffset = *c->gridOrigin + w->x + w->y * GridWidth;
        w->crossCountryX = (int16_t)(w->x * 15);
        w->crossCountryY = (int16_t)(w->y * 15);
    } else {
        w->actionState = BoatWaiting;
    }
    switch (w->resourceId) {
    case ResourceNone:
        if (++w->animationFrame >= 12) w->animationFrame = 0;
        w->imageId = c->sailFrames[w->animationFrame] +
            Group(c->imageGroups, w->hasSail ? FlagshipSailGroup : SailGroup);
        break;
    case Grain:
    case Meat:
        if (++w->animationFrame >= 24) w->animationFrame = 0;
        w->imageId = c->rowFrames[w->animationFrame] +
            Group(c->imageGroups, w->resourceId == Grain ? RowGroup : BargeGroup);
        break;
    case Lettuce: {
        int32_t frame;
        if (++w->animationFrame >= 24) w->animationFrame = 0;
        frame = c->raftFrames[w->animationFrame];
        w->imageId = frame == -1 ? 0 : frame + Group(c->imageGroups, RaftGroup);
        break;
    }
    default:
        break;
    }
    if (*c->editorActive == 1 && m->scenarioFlag == 0) w->imageId = 0;
}
