/* Herd animal walker actions. */
#include "walker/HerdActionsLive.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"

#include "military/ArmyUpdate.h"
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
#include "military/FormationRecord.h"

typedef struct HerdImages {
    int16_t walk, death, attack, grazeA, grazeB, run;
} HerdImages;

static const HerdImages ostrichImages = {195, 196, 197, 198, 199, 195};
static const HerdImages antelopeImages = {607, 608, 609, 610, 611, 612};

static WalkerRecord *Current(const HerdAnimalContext *c)
{
    return &c->walkers[*c->currentWalker];
}

/* Shared entry: 1 when the animation cycle has just ended. */
static int Begin(const HerdAnimalContext *c, WalkerRecord *w)
{
    int16_t *animals = &(c->players + *c->currentPlayer)->animalCount;
    const BuildingRecord *lodge;
    const uint16_t count = (uint16_t)((uint16_t)*animals + 1u);

    w->terrainUsage = TerrainUsageAnimal;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    *animals = (int16_t)count;
    w->frameTick = w->frameTick + 1;
    lodge = &c->buildings[w->hunterBuildingId];
    if (lodge->buildingType != HuntingLodge || lodge->assignedWalkerCount == 0 ||
        lodge->state != BuildingStateInUse || lodge->numWorkers == 0) w->hunterBuildingId = 0;
    if (w->frameTick < w->framesPerImage) return 0;
    w->frameTick = 0;
    w->animationFrame = (uint8_t)(w->animationFrame + 1u);
    return 1;
}

static void WaitFromRandom(const HerdAnimalContext *c, WalkerRecord *w)
{
    RandomGeneratorAdvance(&c->random);
    w->waitTicks = (int16_t)(c->random.values->random1_15Bit % 150u + 150u);
}

/* Action 8: choose a grazing animation and its length. */
static void ChooseGrazing(const HerdAnimalContext *c, WalkerRecord *w)
{
    RandomGeneratorAdvance(&c->random);
    w->actionState = (uint8_t)((~c->random.values->random1_15Bit & 1u) | AnimalActionResting);
    w->frameTick = 0;
    w->framesPerImage = 8;
    WaitFromRandom(c, w);
}

static void Arrived(const HerdAnimalContext *c, WalkerRecord *w)
{
    w->direction = w->previousDirection;
    RandomGeneratorAdvance(&c->random);
    w->actionState = (c->random.values->random1_15Bit & 1u) != 0 ?
        AnimalActionResting : HerdAnimalActionGrazingAlt;
    WaitFromRandom(c, w);
}

/* 1 when the animal set out for a tile near its herd's destination. */
static int LeaveForHerd(const HerdAnimalContext *c, int16_t herd)
{
    const FormationRecord *formation = c->formations + herd;
    const int16_t x = formation->destinationX;
    const int16_t y = formation->destinationY;
    WalkerRecord *w = Current(c);
    int32_t spot;

    RandomGeneratorAdvance(&c->random);
    spot = AnimalFindCandidate(c->candidate, x, y,
        (int32_t)(c->random.values->random1_15Bit & 15u), w->x, w->y, 1);
    w = Current(c);
    if (spot < 0 || spot >= 16) {
        w->waitTicks = 100;
        return 0;
    }
    w->destinationX = (int16_t)(x + c->candidate->offsets[spot][0]);
    w->destinationY = (int16_t)(y + c->candidate->offsets[spot][1]);
    w->actionState = AnimalActionMovingAlt;
    return 1;
}

static void StopLost(WalkerRecord *w)
{
    w->direction = w->previousDirection;
    w->actionState = AnimalActionIdle;
    w->waitTicks = (int16_t)(w->animalRestUnits * 5);
    w->frameTick = 0;
}

static void Move(const HerdAnimalContext *c, uint32_t speed)
{
    WalkerSpeedScheduleLive(c->speed, *c->currentWalker, speed);
}

static void RemoveRoute(const HerdAnimalContext *c)
{
    WalkerDetachSlotLink(c->walkers, c->slotWalkers, *c->currentWalker);
}

static void React(const HerdAnimalContext *c)
{
    c->react(c->user, *c->currentWalker);
}

/* Actions the two animals share. Returns 1 when the action ends without an image. */
static int CommonAction(const HerdAnimalContext *c, WalkerRecord *w,
    int due, uint32_t speed, int16_t herd, int ostrich)
{
    switch (w->actionState) {
    case WalkerActionFighting:
        w->framesPerImage = 7;
        c->melee(c->user, *c->currentWalker);
        break;
    case WalkerActionDying:
        w->framesPerImage = 8;
        WalkerWaitTick(c->walkers, *c->currentWalker);
        break;
    case AnimalActionIdle:
        ChooseGrazing(c, w);
        return 1;
    case AnimalActionMoving:
    case AnimalActionMovingAlt:
        w->framesPerImage = 12;
        Move(c, speed);
        w = Current(c);
        if (w->direction == WalkerDirectionReroute) {
            RemoveRoute(c);
            if (ostrich) Current(c)->direction = Current(c)->previousDirection;
        } else if (w->direction == WalkerDirectionLost) {
            StopLost(w);
            return 1;
        } else if (w->direction == WalkerDirectionArrived) {
            Arrived(c, w);
            /* 0x0049CE1E: an antelope that arrived does not react this tick;
               the ostrich 0x0049C3E1 falls through to its reaction. */
            if (!ostrich) break;
        }
        if (due) React(c);
        break;
    case AnimalActionKilled:
        if (w->waitTicks == 0) c->dieSound(c->user, *c->currentWalker);
        w = Current(c);
        w->waitTicks = (int16_t)(w->waitTicks + 1);
        if (w->waitTicks > 500) w->actionState = WalkerActionDying;
        break;
    case AnimalActionAlert:
    case AnimalActionAlertAlt:
        w->framesPerImage = 1;
        React(c);
        break;
    case AnimalActionResting:
        w->framesPerImage = 8;
        w->waitTicks = (int16_t)(w->waitTicks - 1);
        if (w->waitTicks < 0) w->waitTicks = 0;
        if (w->waitTicks <= 0 && due && LeaveForHerd(c, herd)) return 1;
        if (due) React(c);
        break;
    case HerdAnimalActionGrazingAlt:
        w->framesPerImage = 8;
        w->waitTicks = (int16_t)(w->waitTicks - 1);
        if (w->waitTicks <= 0) {
            if (due) {
                w->actionState = AnimalActionResting;
                return 1;
            }
        } else if (due) {
            React(c);
        }
        break;
    case AnimalActionHidden:
        w->waitTicks = (int16_t)(w->waitTicks - 1);
        if (w->waitTicks <= 0) {
            w->frameTick = 0;
            w->framesPerImage = 8;
            w->actionState = AnimalActionIdle;
        }
        w->imageId = 0;
        if (!ostrich) w->isGhost = 1;
        return 1;
    default:
        w->actionState = AnimalActionIdle;
        break;
    }
    return 0;
}

static int Flee(const HerdAnimalContext *c, WalkerRecord *w, uint32_t speed,
    int ostrich)
{
    w->framesPerImage = ostrich ? 12 : 8;
    w->frameTick = w->frameTick + 1;
    if (w->frameTick >= 12) w->frameTick = 0;
    Move(c, speed * 2u);
    w = Current(c);
    if (w->direction == WalkerDirectionReroute) {
        RemoveRoute(c);
        if (ostrich) {
            w = Current(c);
            w->direction = w->previousDirection;
            w->actionState = AnimalActionAlert;
        }
        return 0;
    }
    if (w->direction == WalkerDirectionLost && ostrich) {
        w->state = WalkerStateDead;
        return 1;
    }
    if (w->direction == WalkerDirectionLost || w->direction == WalkerDirectionArrived) {
        w->direction = w->previousDirection;
        w->actionState = AnimalActionAlert;
        w->frameTick = 0;
        return 1;
    }
    return 0;
}

static void Update(const HerdAnimalContext *c, const HerdImages *images, int ostrich)
{
    WalkerRecord *w = Current(c);
    const uint32_t speed = (uint32_t)c->properties[w->type].speed;
    const int16_t herd = w->herdTargetId;
    const int due = Begin(c, w);
    const int fleeing = w->actionState == AnimalActionFleeing || w->actionState == AnimalActionFleeingAlt;
    int32_t direction, group;

    if (fleeing ? Flee(c, w, speed, ostrich) : CommonAction(c, w, due, speed, herd, ostrich)) return;
    w = Current(c);
    direction = (int32_t)(int8_t)w->direction - *c->viewOrientation;
    if (direction < 0) direction += 8;
    if (ostrich) {
        while (direction < 0) direction += 8;
        while (direction >= 8) direction -= 8;
    }
    *c->imageDirection = direction;
    if (ostrich) {
        if (w->frameTick > w->framesPerImage) w->frameTick = w->frameTick - w->framesPerImage;
        if (w->frameTick < 0) w->frameTick = 0;
    }
    switch (w->actionState) {
    case WalkerActionDying:
        w->imageId = c->imageGroups[images->death][0] + 7;
        return;
    case AnimalActionKilled:
        w->imageId = c->imageGroups[images->death][0] + (w->waitTicks < 8 ? w->waitTicks : 7);
        return;
    case AnimalActionAlert:
    case AnimalActionAlertAlt:
        w->imageId = c->imageGroups[ostrich ? images->grazeB : images->walk][0] + direction;
        return;
    case AnimalActionIdle:
        if (!ostrich) {
            w->imageId = c->imageGroups[images->walk][0] + direction;
            return;
        }
        group = images->grazeA;
        break;
    case AnimalActionResting: group = images->grazeA; break;
    case HerdAnimalActionGrazingAlt: group = images->grazeB; break;
    case WalkerActionFighting: group = images->attack; break;
    case AnimalActionFleeing:
    case AnimalActionFleeingAlt: group = images->run; break;
    default: group = images->walk; break;
    }
    w->imageId = c->imageGroups[group][0] + w->frameTick * 8 + direction;
}

void WalkerOstrichAction(const HerdAnimalContext *c)
{
    Update(c, &ostrichImages, 1);
}

void WalkerAntelopeAction(const HerdAnimalContext *c)
{
    Update(c, &antelopeImages, 0);
}
