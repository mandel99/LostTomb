/* Walker actions of immigrants, emigrants and the homeless. */
#include "walker/MigrantActionsLive.h"
#include "population/HouseFreezeIds.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"

#include "map/SurfaceQueries.h"
#include "walker/CrossCountrySetup.h"

#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include <string.h>
#include "building/BuildingStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"

_Static_assert(sizeof(WalkerTypeProperties) == 56 &&
    offsetof(WalkerTypeProperties, speed) == 0x20, "native walker properties");
_Static_assert(offsetof(WalkerQueryRecord, displacedPeople) == 0x64 &&
    offsetof(WalkerQueryRecord, isGhost) == 0x65 &&
    offsetof(WalkerQueryRecord, relatedBuildingId5c) == 0x5c &&
    offsetof(WalkerQueryRecord, terrainUsage) == 0x72 &&
    offsetof(WalkerQueryRecord, cartOffsetX) == 0x6c &&
    offsetof(WalkerQueryRecord, cartImageId) == 0x180, "native walker fields");
_Static_assert(offsetof(BuildingTypeRecord, housePopulation) == 0x1c &&
    offsetof(BuildingTypeRecord, housePopulationRoom) == 0x1e &&
    offsetof(BuildingTypeRecord, distanceFromEntry) == 0x20 &&
    offsetof(BuildingTypeRecord, immigrantWalkerId) == 0x2e &&
    offsetof(BuildingTypeRecord, houseIsMerged) == 4, "native house fields");

enum {
    GroupEmigrantWalk = 41, GroupEmigrantCorpse = 42, /* 0x00F55CFC/0x00F55D04 */
    GroupHomelessWalk = 51, GroupHomelessCorpse = 52, /* 0x00F55D4C/0x00F55D54 */
    GroupImmigrantWalk = 53, GroupImmigrantCorpse = 54, /* 0x00F55D5C/0x00F55D64 */
    GroupSwim = 177, GroupDrown = 178,           /* 0x00F5613C/0x00F56144 */
    GroupSink = 588,                              /* 0x00F56E14 */
    GroupSwimSwept = 705, GroupDrownSwept = 706 /* 0x00F571BC/0x00F571C4 */
};

/* Native 0x005D048C and 0x005DC23C, read from the pinned EXE. */
static const uint8_t corpseOffsets[64] = {
    0, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6};
static const int8_t cartOffsets[8][2] = {
    {13, -7}, {18, -1}, {12, 7}, {0, 11}, {-13, 6}, {-18, -1}, {-13, -7}, {0, -12}};

static WalkerQueryRecord *Current(const MigrantActionContext *c)
{
    return &c->walkers[*c->currentWalker];
}

static int32_t Group(const MigrantActionContext *c, int32_t index)
{
    return c->imageGroups[index][0];
}

static int Swept(const MigrantActionContext *c, const WalkerQueryRecord *w)
{
    return MapSweepHasPassed(*c->sweepCountdown, *c->sweepStart, w->x) != 0;
}

static int InWater(const MigrantActionContext *c, const WalkerQueryRecord *w)
{
    return (c->terrain[w->gridOffset] & TerrainFlagWater) != 0 && c->waterTileByte[w->gridOffset] == 0;
}

static void AdvanceFrame(WalkerQueryRecord *w)
{
    w->animationFrame = (uint8_t)(w->animationFrame + 1u);
    if (w->animationFrame >= 12) w->animationFrame = 0;
}

static int32_t ImageDirection(const MigrantActionContext *c)
{
    int32_t direction = (int32_t)(int8_t)Current(c)->direction - *c->viewOrientation;
    if (direction < 0) direction += 8;
    *c->imageDirection = direction;
    return direction;
}

static void SwimImage(const MigrantActionContext *c)
{
    WalkerQueryRecord *w = Current(c);
    const int32_t base = Group(c, Swept(c, w) ? GroupSwimSwept : GroupSwim);
    w->imageId = base + (int32_t)(w->animationFrame / 3u) * 8 + *c->imageDirection;
    w->cartImageId = 0;
}

static void DrownImage(const MigrantActionContext *c)
{
    WalkerQueryRecord *w = Current(c);
    if (w->waitTicks < 33) {
        w->imageId = Group(c, Swept(c, w) ? GroupDrownSwept : GroupDrown) +
            w->waitTicks / 3 + *c->imageDirection / 8;
    } else {
        int32_t frame = w->waitTicks - 33;
        if (frame >= 23) frame = 22;
        w->imageId = Group(c, GroupSink) + frame;
    }
}

static void CorpseImage(const MigrantActionContext *c, int32_t base)
{
    WalkerQueryRecord *w = Current(c);
    w->imageId = Group(c, base) + corpseOffsets[(w->waitTicks / 2) & 63];
}

static void WalkImage(const MigrantActionContext *c, int32_t base)
{
    WalkerQueryRecord *w = Current(c);
    w->imageId = Group(c, base) + (int32_t)w->animationFrame * 8 + *c->imageDirection;
}

/* 0x004B4220 towards the walker's destination tile. */
static void CrossCountryToDestination(WalkerQueryRecord *w)
{
    WalkerCrossCountrySetup(w, w->crossCountryX, w->crossCountryY,
        w->destinationX * 15, w->destinationY * 15, 0);
}

static int32_t HouseCapacity(const MigrantActionContext *c, int32_t house)
{
    const BuildingTypeRecord *b = &c->buildings[house];
    const int32_t people = c->houseModels[b->subtype].maxPeople;
    return b->houseIsMerged != 0 ? people * 4 : people;
}

static uint8_t PlagueFlag(const BuildingTypeRecord *b)
{
    return ((const uint8_t *)b)[0x87];
}

/* Reduce the arriving group to the free room; an empty house becomes a hut. */
static void LimitGroup(const MigrantActionContext *c, int32_t house, int32_t capacity)
{
    int32_t room = capacity - c->buildings[house].housePopulation;
    if (room < 0) room = 0;
    if (room < (int32_t)Current(c)->displacedPeople)
        Current(c)->displacedPeople = (uint8_t)room;
}

static int32_t JoinHouse(const MigrantActionContext *c, int32_t house, int32_t capacity)
{
    BuildingTypeRecord *b = &c->buildings[house];
    const int32_t people = Current(c)->displacedPeople;
    b->housePopulation = (int16_t)(uint16_t)((uint16_t)b->housePopulation + (uint32_t)people);
    b->housePopulationRoom = (int16_t)(uint16_t)((uint32_t)capacity -
        (uint32_t)(uint16_t)b->housePopulation);
    return people;
}

static uint32_t RoadNear(const MigrantActionContext *c, int32_t x, int32_t y,
    uint32_t size, int32_t distance)
{
    return MapRoadExistsWithinDistance(c->road, x, y, size, distance);
}

static void SetRoadDestination(const MigrantActionContext *c, WalkerQueryRecord *w)
{
    w->destinationX = (int16_t)*c->road->resultX;
    w->destinationY = (int16_t)*c->road->resultY;
}

static const ScenarioPlayerRuntime *Player(const MigrantActionContext *c)
{
    return (const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer;
}

void WalkerImmigrantAction(const MigrantActionContext *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    const int32_t home = w->relatedBuildingId5c;
    BuildingTypeRecord *b = &c->buildings[home];
    int water;

    w->terrainUsage = TerrainUsageAny;
    w->cartImageId = 0;
    water = InWater(c, w);
    if (b->state != BuildingStateInUse || b->immigrantWalkerId != id || b->houseSize == 0) {
        w->state = WalkerStateDead;
        return;
    }
    AdvanceFrame(w);
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        WalkerWaitTick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->isGhost = 1;
        w->animationFrame = 0;
        w->waitTicks = (int16_t)(w->waitTicks - 1);
        if (w->waitTicks > 0) break;
        if (RoadNear(c, b->x, b->y, b->size, 2) == 0) {
            w->state = WalkerStateDead;
        } else {
            w->actionState = MigrantActionWalking;
            SetRoadDestination(c, w);
            w->roamLength = 0;
        }
        break;
    case MigrantActionWalking:
        w->isGhost = 0;
        WalkerSpeedScheduleLive(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionReroute) {
            w->actionState = MigrantActionStart;
            w->waitTicks = 1;
            WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
        } else if (w->direction == WalkerDirectionLost) {
            b->immigrantWalkerId = 0;
            b->distanceFromEntry = 0;
            w->state = WalkerStateDead;
        } else if (w->direction == WalkerDirectionArrived) {
            w->actionState = MigrantActionEntering;
            w->destinationX = b->x;
            w->destinationY = b->y;
            CrossCountryToDestination(w);
            w->roamLength = 0;
        }
        break;
    case MigrantActionEntering:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (WalkerCrossCountryAdvance(c->motion, id, 1) == 1) {
            const int32_t capacity = HouseCapacity(c, home);
            w->state = WalkerStateDead;
            LimitGroup(c, home, capacity);
            if (b->housePopulation == 0 && *c->housesFrozen == HousesThawed)
                c->houseType(c->user, home, HouseCrudeHut);
            if (PlagueFlag(b) == 0)
                c->populationChange(c->user, (int32_t)*c->currentPlayer,
                    JoinHouse(c, home, capacity));
            b->immigrantWalkerId = 0;
        }
        w->isGhost = (uint8_t)(w->crossCountryTerrainTimer != 0);
        break;
    default:
        w->actionState = MigrantActionStart;
        break;
    }
    (void)ImageDirection(c);
    if (w->actionState == WalkerActionDying) {
        if (water) DrownImage(c);
        else CorpseImage(c, GroupImmigrantCorpse);
    } else if (water) {
        SwimImage(c);
    } else {
        WalkImage(c, GroupImmigrantWalk);
        w->cartImageId = 0;
    }
}

void WalkerEmigrantAction(const MigrantActionContext *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    int32_t direction;
    int water;

    w->terrainUsage = TerrainUsageAny;
    w->cartImageId = 0;
    water = InWater(c, w);
    AdvanceFrame(w);
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        WalkerWaitTick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->isGhost = 1;
        w->animationFrame = 0;
        w->waitTicks = (int16_t)(w->waitTicks + 1);
        if (w->waitTicks < 5) break;
        /* Without a road the native walker dies but still sets up its way. */
        if (RoadNear(c, w->x, w->y, 1, 5) == 0) w->state = WalkerStateDead;
        w->actionState = MigrantActionWalking;
        SetRoadDestination(c, w);
        CrossCountryToDestination(w);
        w->roamLength = 0;
        break;
    case MigrantActionWalking:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (WalkerCrossCountryAdvance(c->motion, id, 1) == 1) {
            const int16_t point[2] = {
                Player(c)->kingdomEntryX, Player(c)->kingdomEntryY
            };
            w->actionState = MigrantActionEntering;
            w->destinationX = point[0];
            w->destinationY = point[1];
            w->roamLength = 0;
            w->progressOnTile = 15;
        }
        w->isGhost = (uint8_t)(w->crossCountryTerrainTimer != 0);
        break;
    case MigrantActionEntering:
        w->useCrossCountry = 0;
        w->isGhost = 0;
        WalkerSpeedScheduleLive(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) w->state = WalkerStateDead;
        break;
    default:
        w->actionState = MigrantActionStart;
        break;
    }
    direction = ImageDirection(c);
    if (w->actionState == WalkerActionDying) {
        if (water) {
            DrownImage(c);
            w->cartImageId = 0;
        } else {
            CorpseImage(c, GroupEmigrantCorpse);
        }
    } else if (water) {
        SwimImage(c);
    } else {
        WalkImage(c, GroupEmigrantWalk);
    }
    if (w->actionState == MigrantActionEntering) {
        direction += 4;
        if (direction >= 8) direction -= 8;
        *c->cartDirection = direction;
        w->cartOffsetX = cartOffsets[direction][0];
        w->cartOffsetY = cartOffsets[direction][1];
    }
}

/* Claim the house for the homeless walker and head for its road. */
static void GoToHouse(const MigrantActionContext *c, int32_t id, int32_t house)
{
    WalkerQueryRecord *w = &c->walkers[id];
    c->buildings[house].immigrantWalkerId = (int16_t)id;
    w->relatedBuildingId5c = (int16_t)house;
    w->actionState = MigrantActionWalking;
    SetRoadDestination(c, w);
    w->roamLength = 0;
}

static uint32_t HouseRoad(const MigrantActionContext *c, int32_t house)
{
    const BuildingTypeRecord *b = &c->buildings[house];
    return RoadNear(c, b->x, b->y, b->size, 2);
}

static void HomelessEnter(const MigrantActionContext *c, int32_t id)
{
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t house = w->relatedBuildingId5c;
    BuildingTypeRecord *b = &c->buildings[house];
    int32_t capacity;

    w->state = WalkerStateDead;
    if (house == 0 || b->buildingType < HouseCrudeHut || b->buildingType > HousePalatialEstate || PlagueFlag(b) != 0) return;
    capacity = HouseCapacity(c, house);
    LimitGroup(c, house, capacity);
    if (b->housePopulation == 0) c->houseType(c->user, house, HouseCrudeHut);
    c->addDisplaced(c->user, (int32_t)*c->currentPlayer, JoinHouse(c, house, capacity));
    b->immigrantWalkerId = 0;
}

void WalkerHomelessAction(const MigrantActionContext *c)
{
    const int32_t id = *c->currentWalker;
    WalkerQueryRecord *w = &c->walkers[id];
    const int32_t speed = c->properties[w->type].speed;
    const int water = InWater(c, w);
    int32_t house;

    AdvanceFrame(w);
    w->terrainUsage = TerrainUsagePreferRoads;
    switch (w->actionState) {
    case WalkerActionFighting:
        c->melee(c->user, id);
        break;
    case WalkerActionDying:
        WalkerWaitTick(c->walkers, id);
        break;
    case MigrantActionStart:
        w->animationFrame = 0;
        w->waitTicks = (int16_t)(w->waitTicks + 1);
        if (w->waitTicks <= 51) break;
        house = HousePopulationClosestWithRoom(c->buildings, *c->highestBuilding,
            w->x, w->y, c->distanceX, c->distanceY);
        if (house == 0) {
            const int16_t point[2] = {
                Player(c)->kingdomExitX, Player(c)->kingdomExitY
            };
            w->actionState = MigrantActionLeaving;
            w->destinationX = point[0];
            w->destinationY = point[1];
            w->roamLength = 0;
            w->waitTicks = 0;
        } else if (HouseRoad(c, house) == 0) {
            w->state = WalkerStateDead;
        } else {
            GoToHouse(c, id, house);
        }
        break;
    case MigrantActionWalking:
        w->isGhost = 0;
        WalkerSpeedScheduleLive(c->speed, id, (uint32_t)speed);
        house = w->relatedBuildingId5c;
        if (w->direction == WalkerDirectionReroute || w->direction == WalkerDirectionLost) {
            w->state = WalkerStateDead;
            c->buildings[house].immigrantWalkerId = 0;
        } else if (w->direction == WalkerDirectionArrived) {
            w->actionState = MigrantActionEntering;
            w->destinationX = c->buildings[house].x;
            w->destinationY = c->buildings[house].y;
            CrossCountryToDestination(w);
            w->roamLength = 0;
        }
        break;
    case MigrantActionLeaving:
        WalkerSpeedScheduleLive(c->speed, id, (uint32_t)speed);
        if (w->direction == WalkerDirectionArrived || w->direction == WalkerDirectionLost) w->state = WalkerStateDead;
        else if (w->direction == WalkerDirectionReroute)
            WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
        w->waitTicks = (int16_t)(w->waitTicks + 1);
        if (w->waitTicks > 30) {
            w->waitTicks = 0;
            house = HousePopulationClosestWithRoom(c->buildings, *c->highestBuilding,
                w->x, w->y, c->distanceX, c->distanceY);
            if (house > 0 && HouseRoad(c, house) != 0) {
                GoToHouse(c, id, house);
                WalkerDetachSlotLink(c->walkers, c->slotWalkers, id);
            }
        }
        break;
    case MigrantActionEntering:
        w->useCrossCountry = 1;
        w->isGhost = 1;
        if (WalkerCrossCountryAdvance(c->motion, id, 1) == 1) HomelessEnter(c, id);
        break;
    default:
        w->actionState = MigrantActionStart;
        break;
    }
    (void)ImageDirection(c);
    if (w->actionState == WalkerActionDying) {
        if (water) {
            DrownImage(c);
            w->cartImageId = 0;
        } else {
            CorpseImage(c, GroupHomelessCorpse);
        }
    } else if (water) {
        SwimImage(c);
    } else {
        WalkImage(c, GroupHomelessWalk);
    }
}
