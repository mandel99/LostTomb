/* Predator walker actions. */
#include "walker/PredatorLive.h"
#include "walker/WalkerActionIds.h"

#include "military/ArmyUpdate.h"
#include "scenario/PlayerRecord.h"

#include <string.h>
#include "walker/WalkerStateIds.h"
#include "walker/TerrainUsageIds.h"

enum {
    MapWidth = 228,
     RouteReached = 8, RouteFinished = 9, RouteLost = 10,
    /* crocodile, type 82: image groups 0x00F55DA4..0x00F55DC4 and 0x00F56E14 */
    CrocWalk = 62, CrocDeath = 63, CrocAttack = 64, CrocSwim = 65, CrocSwimIdle = 66,
    CrocDeathWater = 588,
    /* hyena, type 83: 0x00F561F4..0x00F56214 */
    HyenaWalk = 200, HyenaAttack = 201, HyenaDeath = 202, HyenaRest = 203, HyenaHowl = 204,
    /* hippo, type 84: 0x00F56E6C..0x00F56EA4 */
    HippoWalk = 599, HippoDeath = 600, HippoRun = 601, HippoSwim = 602, HippoDive = 603,
    HippoSwimIdle = 604, HippoIdle = 605, HippoSideShow = 606,
    /* asp 102 0x00F5704C.., lion 103 0x00F57074.., scorpion 104 0x00F5709C.. */
    AspWalk = 659, LionWalk = 664, LionAttack = 665, LionDeath = 666, LionRest = 667,
    LionSit = 668, ScorpionWalk = 669
};

static WalkerQueryRecord *Current(const PredatorLive *c)
{
    return &c->walkers[*c->currentWalker];
}

/* 1 when the tile and its eight neighbours all carry terrain bit 4 (water). */
static int SurroundedByWater(const PredatorLive *c, int32_t tile)
{
    static const int32_t around[9] = {0, -MapWidth, 1, MapWidth, -1, 1 - MapWidth,
        -1 - MapWidth, 1 + MapWidth, MapWidth - 1};
    for (int i = 0; i < 9; i++)
        if ((c->terrain[tile + around[i]] & 4u) == 0) return 0;
    return 1;
}

static int32_t SpeedFor(int32_t speed, int surrounded)
{
    return surrounded ? speed >> 1 : speed;
}

static void Move(const PredatorLive *c, int32_t speed)
{
    c->move(c->userData, *c->currentWalker, speed);
}

static void Detach(const PredatorLive *c)
{
    c->detachSlot(c->userData, *c->currentWalker);
}

/* Head for a free spot next to formation point (+x, +y); 1 on success. */
/* `home` picks the herd formation's home tile, otherwise its destination. */
static int LeaveForSpot(const PredatorLive *c, const int32_t (*offsets)[2], int16_t herd,
    int home)
{
    const ArmyFormation *formation = (const ArmyFormation *)(const void *)c->formations + herd;
    const int16_t x = home ? formation->homeX : formation->destinationX;
    const int16_t y = home ? formation->homeY : formation->destinationY;
    WalkerQueryRecord *w = Current(c);
    int32_t spot;

    RandomGeneratorAdvance(&c->random);
    spot = c->findSpot(c->userData, x, y, (int32_t)(c->random.values->random1_15Bit & 15u),
        w->x, w->y, 0);
    if (spot < 0 || spot >= 16) return 0;
    Detach(c);
    w = Current(c);
    w->destinationX = (int16_t)(offsets[spot][0] + x);
    w->destinationY = (int16_t)(offsets[spot][1] + y);
    w->actionState = AnimalActionMoving;
    return 1;
}

/* Copy the followed walker's tile when it moved; 1 when it was copied. */
static int FollowLeader(const PredatorLive *c, int16_t leader)
{
    const WalkerQueryRecord *l;
    WalkerQueryRecord *w = Current(c);
    if (leader == 0) return 0;
    l = &c->walkers[leader];
    if (l->x == w->destinationX && l->y == w->destinationY) return 0;
    Detach(c);
    w = Current(c);
    w->destinationX = l->x;
    w->destinationY = l->y;
    return 1;
}

static void StartWandering(WalkerQueryRecord *w)
{
    w->direction = w->previousDirection;
    w->actionState = PredatorActionWandering;
    w->waitTicks = (int16_t)(w->animalRestUnits * 5);
}

static void CrocodileImage(const PredatorLive *c, int surrounded)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t frame = w->frameTick;
    int32_t dir = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    switch (w->actionState) {
    case WalkerActionDying:
        if (surrounded)
            w->imageId = c->imageGroups[CrocDeathWater][0] +
                (w->waitTicks >= 23 ? 22 : w->waitTicks);
        else
            w->imageId = c->imageGroups[CrocDeath][0] + (w->waitTicks >= 8 ? 7 : w->waitTicks);
        break;
    case WalkerActionFighting:
        w->imageId = c->imageGroups[CrocAttack][0] + frame * 8 + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2: case PredatorActionFollowing:
        w->imageId = c->imageGroups[surrounded ? CrocSwim : CrocWalk][0] + frame * 8 + dir;
        break;
    case PredatorActionWandering:
        w->imageId = c->imageGroups[CrocWalk][0] + frame * 8 + dir;
        break;
    case AnimalActionIdle:
        w->imageId = c->imageGroups[CrocWalk][0] + dir;
        break;
    default:
        if (surrounded) w->imageId = c->imageGroups[CrocSwimIdle][0] + frame * 8 + dir;
        else w->imageId = c->imageGroups[CrocWalk][0] + dir;
        break;
    }
}

void WalkerCrocodileActionLive(const PredatorLive *c) /* 0x0049D0F0 */
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    int16_t *animals = &((ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer)->animalCount;
    const uint16_t count = (uint16_t)((uint16_t)*animals + 1u);
    int completed = 0, surrounded;
    int16_t herd, leader;

    w->frameTick = w->frameTick + 1;
    surrounded = SurroundedByWater(c, w->gridOffset);
    if (surrounded) w->framesPerImage = 11;
    if (w->frameTick >= w->framesPerImage) {
        w->frameTick = 0;
        w->animationFrame++;
        completed = 1;
    }
    w->terrainUsage = TerrainUsageOpenTerrain;
    *animals = (int16_t)count;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    herd = w->formationIndex;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->sound(c->userData, id, 7, 2);
        Current(c)->framesPerImage = 7;
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        w->framesPerImage = 8;
        c->corpseTick(c->userData, id);
        break;
    case AnimalActionHidden:
        if (--w->waitTicks <= 0) {
            w->frameTick = 0;
            w->framesPerImage = 8;
            w->actionState = AnimalActionIdle;
        }
        w->imageId = 0;
        return;
    case AnimalActionIdle:
        c->chooseAction(c->userData, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2:
        Move(c, SpeedFor(speed, surrounded));
        w = Current(c);
        if (w->direction == RouteFinished) {
            Detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previousDirection;
            c->chooseAction(c->userData, *c->currentWalker);
        }
        break;
    case AnimalActionResting:
        if (--w->waitTicks <= 0 && !LeaveForSpot(c, c->spotOffsets, herd, 0))
            Current(c)->waitTicks = 100;
        if (completed) c->hunt(c->userData, *c->currentWalker);
        break;
    case PredatorActionHunting:
        c->hunt(c->userData, id);
        break;
    case PredatorActionWandering:
        if (LeaveForSpot(c, c->spotOffsets, herd, 0)) break;
        if (LeaveForSpot(c, c->spotOffsets, herd, 1)) break;
        Current(c)->state = WalkerStateDead;
        return;
    case PredatorActionFollowing:
        leader = w->entertainmentBuildingId;
        if (--w->waitTicks <= 0) {
            w->attackTimer = 0;
            w->actionState = PredatorActionWandering;
            break;
        }
        (void)FollowLeader(c, leader);
        Move(c, SpeedFor(speed, surrounded));
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteLost) StartWandering(w);
        else if (w->direction == RouteReached && !FollowLeader(c, leader)) StartWandering(Current(c));
        break;
    case PredatorActionHuntMoving:
        Move(c, SpeedFor(speed, surrounded));
        c->hunt(c->userData, *c->currentWalker);
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) StartWandering(w);
        break;
    case AnimalActionKilled:
        if (w->waitTicks == 0) c->dieSound(c->userData, id);
        w = Current(c);
        if (++w->waitTicks > 500) w->actionState = WalkerActionDying;
        break;
    default:
        w->actionState = AnimalActionIdle;
        break;
    }
    CrocodileImage(c, surrounded);
}

/* ---- hyena 83, asp 102, lion 103, scorpion 104 ---- */

typedef struct StalkerProfile {
    int32_t meleeSound;
    int32_t meleeCycle, chooseCycle, sitCycle, restCycle, wanderCycle, howlCycle;
    int32_t moveCycle; /* 0: the move actions keep their cycle */
    int32_t chaseCycle, defaultCycle;
    int frameReset;    /* a new trip restarts the animation counter */
    int retryRandom;   /* a failed trip draws the next rest time */
    int16_t failWait;
    uint32_t chooseMod, chooseAdd, arriveMod, arriveAdd;
    int lionCycles;    /* resting 10, sitting 4 after arriving */
    void (*image)(const PredatorLive *c);
} StalkerProfile;

/* Rest (18) or sit (19), then draw the rest time. */
static void StalkerRest(const PredatorLive *c, WalkerQueryRecord *w,
    uint32_t mod, uint32_t add, int lionCycles)
{
    RandomGeneratorAdvance(&c->random);
    if ((c->random.values->random1_15Bit & 1u) != 0) {
        w->actionState = AnimalActionResting;
        if (lionCycles) w->framesPerImage = 10;
    } else {
        w->actionState = PredatorActionMovingAlt2;
        if (lionCycles) w->framesPerImage = 4;
    }
    RandomGeneratorAdvance(&c->random);
    w->waitTicks = (int16_t)(c->random.values->random1_15Bit % mod + add);
}

static void StalkerFailedTrip(const PredatorLive *c, const StalkerProfile *p)
{
    WalkerQueryRecord *w = Current(c);
    if (p->retryRandom) {
        RandomGeneratorAdvance(&c->random);
        w->waitTicks = (int16_t)(c->random.values->random1_15Bit % 100u);
    } else {
        w->waitTicks = p->failWait;
    }
}

static int32_t ImageDirection(const PredatorLive *c, WalkerQueryRecord *w)
{
    int32_t dir;
    if (w->frameTick >= w->framesPerImage || w->frameTick < 0) w->frameTick = 0;
    dir = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    return dir;
}

static void HyenaImage(const PredatorLive *c)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t dir = ImageDirection(c, w), frame = w->frameTick;
    switch (w->actionState) {
    case WalkerActionDying: case AnimalActionKilled:
        w->imageId = c->imageGroups[HyenaDeath][0] + (w->waitTicks >= 6 ? 5 : w->waitTicks);
        break;
    case AnimalActionIdle:
        w->imageId = c->imageGroups[HyenaWalk][0] + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
        w->imageId = c->imageGroups[HyenaWalk][0] + frame * 8 + dir;
        break;
    case AnimalActionResting:
        w->imageId = c->imageGroups[HyenaRest][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->imageId = c->imageGroups[HyenaAttack][0] + frame * 8 + dir;
        break;
    case PredatorActionHunting:
        w->imageId = c->imageGroups[HyenaHowl][0] + dir;
        break;
    case PredatorActionMovingAlt2:
        w->imageId = c->imageGroups[HyenaHowl][0] + frame * 8 + dir;
        break;
    default:
        break;
    }
}

/* Asp (walk 659, scorpion 669) and scorpion share one image layout. */
static void SmallStalkerImage(const PredatorLive *c, int32_t walk, int chooseWalks)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t dir = ImageDirection(c, w), frame = w->frameTick;
    switch (w->actionState) {
    case WalkerActionDying: case AnimalActionKilled:
        w->imageId = c->imageGroups[walk + 3][0] + (w->waitTicks >= 6 ? 5 : w->waitTicks);
        break;
    case AnimalActionIdle:
        if (chooseWalks) w->imageId = c->imageGroups[walk][0] + frame * 8 + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
        w->imageId = c->imageGroups[walk][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->imageId = c->imageGroups[walk + 1][0] + frame * 8 + dir;
        break;
    case PredatorActionHunting:
        w->imageId = c->imageGroups[walk + 4][0] + dir;
        break;
    case AnimalActionResting: case PredatorActionMovingAlt2:
        w->imageId = c->imageGroups[walk + 4][0] + frame * 8 + dir;
        break;
    default:
        break;
    }
}

static void AspImage(const PredatorLive *c)
{
    SmallStalkerImage(c, AspWalk, 0);
}

static void ScorpionImage(const PredatorLive *c)
{
    SmallStalkerImage(c, ScorpionWalk, 1);
}

static void LionImage(const PredatorLive *c)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t dir = ImageDirection(c, w), frame = w->frameTick;
    switch (w->actionState) {
    case WalkerActionDying: case AnimalActionKilled:
        w->imageId = c->imageGroups[LionDeath][0] +
            (w->waitTicks >= 6 ? 5 : w->waitTicks) * 8 + dir;
        break;
    case AnimalActionIdle:
        w->imageId = c->imageGroups[LionWalk][0] + dir;
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionHuntMoving: case PredatorActionFollowing:
    case PredatorActionWandering:
        w->imageId = c->imageGroups[LionWalk][0] + frame * 8 + dir;
        break;
    case AnimalActionResting:
        w->imageId = c->imageGroups[LionRest][0] + frame * 8 + dir;
        break;
    case WalkerActionFighting:
        w->imageId = c->imageGroups[LionAttack][0] + frame * 8 + dir;
        break;
    case PredatorActionMovingAlt2: case PredatorActionHunting:
        w->imageId = c->imageGroups[LionSit][0] + frame / 2 * 8 + dir;
        break;
    default:
        break;
    }
}

static const StalkerProfile hyenaProfile = {0, 6, 1, 6, 6, 1, 1, 12, 12, 1, 0, 0, 100,
    100, 150, 100, 150, 0, HyenaImage};
static const StalkerProfile aspProfile = {3, 6, 0, 6, 6, 1, 1, 12, 12, 0, 1, 1, 0,
    100, 50, 100, 0, 0, AspImage};
static const StalkerProfile lionProfile = {1, 11, 0, 8, 10, 11, 8, 0, 11, 1, 0, 0, 200,
    200, 150, 200, 150, 1, LionImage};
static const StalkerProfile scorpionProfile = {2, 6, 0, 6, 6, 1, 1, 12, 12, 0, 1, 1, 0,
    100, 0, 100, 0, 0, ScorpionImage};

static void StalkerAction(const PredatorLive *c, const StalkerProfile *p)
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    const int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    int16_t *animals = &((ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer)->animalCount;
    const uint16_t count = (uint16_t)((uint16_t)*animals + 1u);
    int completed = 0;
    int16_t herd, leader;

    w->frameTick = w->frameTick + 1;
    if (w->frameTick >= w->framesPerImage) {
        w->frameTick = 0;
        w->animationFrame++;
        completed = 1;
    }
    w->terrainUsage = TerrainUsageAnimal;
    *animals = (int16_t)count;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    herd = w->formationIndex;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        w->framesPerImage = p->meleeCycle;
        c->sound(c->userData, id, p->meleeSound, 2);
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        w->framesPerImage = 6;
        c->corpseTick(c->userData, id);
        break;
    case AnimalActionHidden:
        if (--w->waitTicks <= 0) {
            w->frameTick = 0;
            w->framesPerImage = 8;
            w->actionState = AnimalActionIdle;
        }
        w->imageId = 0;
        return;
    case AnimalActionIdle:
        w->framesPerImage = p->chooseCycle;
        w->direction = w->previousDirection;
        StalkerRest(c, w, p->chooseMod, p->chooseAdd, 0);
        break;
    case PredatorActionMovingAlt2:
        w->framesPerImage = p->sitCycle;
        if (--w->waitTicks <= 0) w->actionState = AnimalActionIdle;
        break;
    case AnimalActionResting:
        w->framesPerImage = p->restCycle;
        if (--w->waitTicks <= 0) {
            if (LeaveForSpot(c, c->farOffsets, herd, 0)) {
                if (p->frameReset) Current(c)->frameTick = 0;
            } else {
                StalkerFailedTrip(c, p);
            }
        }
        c->hunt(c->userData, *c->currentWalker);
        break;
    case PredatorActionWandering:
        w->framesPerImage = p->wanderCycle;
        if (!LeaveForSpot(c, c->farOffsets, herd, 0)) {
            Current(c)->actionState = AnimalActionResting;
            StalkerFailedTrip(c, p);
        }
        break;
    case PredatorActionHunting:
        w->framesPerImage = p->howlCycle;
        c->hunt(c->userData, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt:
        if (p->moveCycle != 0) w->framesPerImage = p->moveCycle;
        Move(c, speed);
        w = Current(c);
        if (w->direction == RouteFinished) {
            Detach(c);
        } else if (w->direction == RouteLost) {
            w->direction = w->previousDirection;
            w->actionState = AnimalActionIdle;
            w->waitTicks = (int16_t)(w->animalRestUnits * 5);
        } else if (w->direction == RouteReached) {
            w->direction = w->previousDirection;
            StalkerRest(c, w, p->arriveMod, p->arriveAdd, p->lionCycles);
            if (p->frameReset) w->frameTick = 0;
        }
        break;
    case PredatorActionFollowing:
        w->framesPerImage = p->chaseCycle;
        leader = w->entertainmentBuildingId;
        if (--w->waitTicks <= 0 && completed) {
            w->waitTicks = 0;
            w->attackTimer = 0;
            w->actionState = PredatorActionWandering;
            break;
        }
        if (completed) (void)FollowLeader(c, leader);
        Move(c, speed);
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) StartWandering(w);
        break;
    case PredatorActionHuntMoving:
        w->framesPerImage = p->chaseCycle;
        Move(c, speed * 2);
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteReached || w->direction == RouteLost) StartWandering(w);
        if (completed) c->hunt(c->userData, *c->currentWalker);
        break;
    case AnimalActionKilled:
        w->framesPerImage = 6;
        if (w->waitTicks == 0) c->dieSound(c->userData, id);
        w = Current(c);
        if (++w->waitTicks > 500) w->actionState = WalkerActionDying;
        break;
    default:
        w->framesPerImage = p->defaultCycle;
        w->actionState = AnimalActionIdle;
        break;
    }
    p->image(c);
}

void WalkerHyenaActionLive(const PredatorLive *c) /* 0x0049DC50 */
{
    StalkerAction(c, &hyenaProfile);
}

void WalkerAspActionLive(const PredatorLive *c) /* 0x004A1130 */
{
    StalkerAction(c, &aspProfile);
}

void WalkerLionActionLive(const PredatorLive *c) /* 0x004A04D0 */
{
    StalkerAction(c, &lionProfile);
}

void WalkerScorpionActionLive(const PredatorLive *c) /* 0x0049F710 */
{
    StalkerAction(c, &scorpionProfile);
}

/* ---- hippo, type 84 ---- */

static int LeaderActive(const PredatorLive *c, int16_t leader)
{
    const WalkerQueryRecord *l = &c->walkers[leader];
    return leader != 0 && l->actionState != WalkerActionDying && l->state == WalkerStateAlive;
}

static int LeaderMoved(const PredatorLive *c, int16_t leader)
{
    const WalkerQueryRecord *l = &c->walkers[leader];
    const WalkerQueryRecord *w = Current(c);
    return l->x != w->destinationX || l->y != w->destinationY;
}

static void CopyLeader(const PredatorLive *c, int16_t leader)
{
    const WalkerQueryRecord *l = &c->walkers[leader];
    WalkerQueryRecord *w;
    Detach(c);
    w = Current(c);
    w->destinationX = l->x;
    w->destinationY = l->y;
}

static void HippoImage(const PredatorLive *c, int surrounded)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t frame = w->frameTick;
    int32_t dir;
    if (*c->sideShow) {
        if (w->actionState != WalkerActionDying && w->actionState != AnimalActionKilled) {
            w->framesPerImage = 14;
            w->imageId = w->frameTick + c->imageGroups[HippoSideShow][0] + 5;
        } else {
            w->framesPerImage = 18;
            w->imageId = c->imageGroups[HippoSideShow][0] +
                (w->waitTicks >= 18 ? 36 : w->waitTicks + 19);
        }
        return;
    }
    dir = (int8_t)w->direction - *c->orientation;
    *c->imageDirection = dir;
    if (dir < 0) *c->imageDirection = dir += 8;
    switch (w->actionState) {
    case WalkerActionDying: case AnimalActionKilled:
        if (surrounded)
            w->imageId = c->imageGroups[CrocDeathWater][0] +
                (w->waitTicks >= 23 ? 22 : w->waitTicks);
        else
            w->imageId = c->imageGroups[HippoDeath][0] + (w->waitTicks >= 8 ? 7 : w->waitTicks);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2: case PredatorActionFollowing:
        w->imageId = c->imageGroups[surrounded ? HippoSwim : HippoWalk][0] + frame * 8 + dir;
        break;
    case PredatorActionChasing:
        w->imageId = c->imageGroups[surrounded ? HippoSwim : HippoRun][0] + frame * 8 + dir;
        break;
    case AnimalActionIdle: case PredatorActionWandering:
        w->imageId = c->imageGroups[surrounded ? HippoSwimIdle : HippoWalk][0] + dir;
        break;
    case PredatorActionYawning:
        if (surrounded) w->imageId = c->imageGroups[HippoDive][0] + frame * 8 + dir;
        else w->imageId = c->imageGroups[HippoWalk][0] + dir;
        break;
    default:
        w->imageId = c->imageGroups[surrounded ? HippoSwimIdle : HippoIdle][0] + frame * 8 + dir;
        break;
    }
}

void WalkerHippoActionLive(const PredatorLive *c) /* 0x0049E8B0 */
{
    int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = Current(c);
    int32_t speed = WalkerTypeStatsRow(c->walkerTypeStats, w->type)->speed;
    int16_t *animals = &((ScenarioPlayerRuntime *)(void *)c->players + *c->currentPlayer)->animalCount;
    uint16_t count;
    int completed = 0, surrounded;
    int16_t herd, leader;

    w->frameTick = w->frameTick + 1;
    if (w->frameTick >= w->framesPerImage) {
        w->frameTick = 0;
        w->animationFrame++;
        completed = 1;
    }
    w->terrainUsage = TerrainUsageOpenTerrain;
    w->useCrossCountry = 0;
    w->isGhost = 0;
    herd = w->formationIndex;
    surrounded = SurroundedByWater(c, w->gridOffset);
    count = (uint16_t)((uint16_t)*animals + 1u);
    *animals = (int16_t)count;
    if (++w->animationFrame >= 12) w->animationFrame = 0;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->sound(c->userData, id, 6, 2);
        c->melee(c->userData, *c->currentWalker);
        break;
    case WalkerActionDying:
        if (w->waitTicks == 0) c->dieSound(c->userData, id);
        Current(c)->framesPerImage = 8;
        c->corpseTick(c->userData, *c->currentWalker);
        break;
    case AnimalActionHidden:
        if (--w->waitTicks <= 0) {
            w->frameTick = 0;
            w->framesPerImage = 8;
            w->actionState = AnimalActionIdle;
        }
        w->imageId = 0;
        return;
    case PredatorActionYawning:
        if (w->frameTick == w->framesPerImage >> 1) {
            if (--w->waitTicks > 0) w->frameTick = (w->framesPerImage >> 1) - 1;
        } else if (completed) {
            c->fallback(c->userData, id);
        }
        break;
    case AnimalActionIdle:
        c->fallback(c->userData, id);
        break;
    case AnimalActionMoving: case AnimalActionMovingAlt: case PredatorActionMovingAlt2:
        Move(c, SpeedFor(speed, surrounded));
        w = Current(c);
        if (w->direction == RouteFinished) {
            Detach(c);
        } else if (w->direction == RouteLost || w->direction == RouteReached) {
            w->direction = w->previousDirection;
            c->fallback(c->userData, *c->currentWalker);
        }
        break;
    case AnimalActionResting:
        if (--w->waitTicks <= 0) {
            if (LeaveForSpot(c, c->spotOffsets, herd, 0)) {
                c->hunt(c->userData, *c->currentWalker);
                break;
            }
            Current(c)->waitTicks = 100;
        }
        c->hunt(c->userData, *c->currentWalker);
        break;
    case PredatorActionHunting:
        c->hunt(c->userData, id);
        break;
    case PredatorActionWandering:
        if (LeaveForSpot(c, c->spotOffsets, herd, 0)) break;
        if (LeaveForSpot(c, c->spotOffsets, herd, 1)) break;
        Current(c)->state = WalkerStateDead;
        return;
    case PredatorActionChasing:
        leader = w->entertainmentBuildingId;
        if (--w->waitTicks <= 0) {
            w->attackTimer = 0;
            w->actionState = PredatorActionWandering;
            break;
        }
        if (LeaderActive(c, leader)) {
            if (completed && LeaderMoved(c, leader)) CopyLeader(c, leader);
        } else {
            w->direction = w->previousDirection;
            c->searchTarget(c->userData, id);
        }
        Move(c, surrounded ? speed : speed * 2);
        w = Current(c);
        if (w->direction == RouteFinished) {
            Detach(c);
        } else if (w->direction == RouteLost) {
            w->direction = w->previousDirection;
            w->attackTimer = 0;
            w->actionState = PredatorActionWandering;
        } else if (w->direction == RouteReached) {
            if (leader != 0 && LeaderMoved(c, leader) && LeaderActive(c, leader)) {
                CopyLeader(c, leader);
            } else {
                w->direction = w->previousDirection;
                c->searchTarget(c->userData, *c->currentWalker);
            }
        }
        break;
    case PredatorActionFollowing:
        leader = w->entertainmentBuildingId;
        if (--w->waitTicks <= 0) {
            w->attackTimer = 0;
            w->actionState = PredatorActionWandering;
            break;
        }
        if (completed && leader != 0 && LeaderMoved(c, leader)) CopyLeader(c, leader);
        Move(c, SpeedFor(speed, surrounded));
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteLost) StartWandering(w);
        else if (w->direction == RouteReached) {
            if (leader != 0 && LeaderMoved(c, leader)) CopyLeader(c, leader);
            else StartWandering(w);
        }
        break;
    case PredatorActionHuntMoving:
        Move(c, SpeedFor(speed, surrounded));
        c->hunt(c->userData, *c->currentWalker);
        w = Current(c);
        if (w->direction == RouteFinished) Detach(c);
        else if (w->direction == RouteLost || w->direction == RouteReached) StartWandering(w);
        break;
    case AnimalActionKilled:
        if (w->waitTicks == 0) c->dieSound(c->userData, id);
        w = Current(c);
        if (++w->waitTicks > 500) w->actionState = WalkerActionDying;
        break;
    default:
        w->actionState = AnimalActionIdle;
        break;
    }
    HippoImage(c, surrounded);
}
