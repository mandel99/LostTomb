/* Invasion troop and boat spawning. */
#include "military/InvasionLaunch.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerActionIds.h"

#include <stddef.h>
#include <string.h>
#include "walker/ModelTypes.h"

#include "core/PercentageAdjust.h"
#include "events/EventQueries.h"
#include "military/ArmyUpdate.h"
#include "walker/RecordQueries.h"
#include "walker/WalkerTypeIds.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"


static WalkerRecord *Walker(const InvasionLaunchContext *c, int32_t id)
{
    return c->walkers + id;
}

static FormationRecord *FormationAt(const InvasionLaunchContext *c, int32_t id)
{
    return c->formations + id;
}

static void NextCounter(const InvasionLaunchContext *c)
{
    ++*c->invasionCounter;
    if (*c->invasionCounter > 32000) {
        *c->invasionCounter = 1;
    }
}

static int32_t EntryDirection(const InvasionLaunchContext *c, int32_t x, int32_t y)
{
    if (y == 0) {
        return WalkerDirectionBottom;
    }
    if (y >= *c->mapHeight - 1) {
        return WalkerDirectionTop;
    }
    if (x == 0) {
        return WalkerDirectionRight;
    }
    return x < *c->mapWidth - 1 ? WalkerDirectionBottom : WalkerDirectionLeft;
}

static void ResolvePoint(const InvasionLaunchContext *c, int32_t index, int32_t *x, int32_t *y)
{
    *x = c->pointX[index];
    *y = c->pointY[index];
    if (*x == -1 || *y == -1) {
        *x = *c->entryX;
        *y = *c->entryY;
    }
}

/* Up to 16 per formation: one group, two halves, or thirds. */
static int32_t Split(int32_t total, int32_t sizes[4])
{
    if (total <= 0) {
        return 0;
    }
    if (total <= 0x10) {
        sizes[0] = total;
        return 1;
    }
    if (total <= 0x20) {
        sizes[1] = total / 2;
        sizes[0] = total - total / 2;
        return 2;
    }
    sizes[1] = sizes[2] = total / 3;
    sizes[0] = total - 2 * (total / 3);
    return 3;
}

static int32_t LaunchBySea(const InvasionLaunchContext *c,
    const InvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event, const ScenarioEvent *e)
{
    int32_t seaX[3] = {0}, seaY[3] = {0}, count = 0, index, x, y, direction, tile, boats;
    int32_t pick = 0, px, py;

    if (size >= 0x96) {
        size = 0x96;
    }
    NextCounter(c);
    for (int32_t i = 0; i < 3; ++i) {
        if (c->seaPoints[i] != -1) {
            seaX[count] = c->seaPoints[i];
            seaY[count] = c->seaPoints[i + 3];
            ++count;
        }
    }
    index = point - 1;
    for (int32_t tries = 8; tries < 0x10 && c->pointX[index] == -1; ++tries) {
        if (++index > 0x0f) {
            index = 8;
        }
    }
    ResolvePoint(c, index, &x, &y);
    direction = EntryDirection(c, x, y);
    tile = *c->mapGridStart + y * 0xe4 + x;
    /* The native reads BYTE +0x36 through a null record for an invalid
       event index: an access fault. */
    if (event != 0x8c && e == NULL) {
        o->nullEventFault(o->userData);
        return 0;
    }
    boats = event == 0x8c ? size / 4 : e->invasionShipCount;
    for (int32_t i = 0; i < boats; ++i) {
        int32_t id;
        WalkerRecord *w;
        if (kind == InvasionNationEgyptian) {
            id = o->createWalker(o->userData, 0, EgyptianWarship, x, y, direction);
        } else {
            int32_t fx = x, fy = y;
            o->freeWaterTile(o->userData, &fx, &fy);
            id = o->createWalker(o->userData, 0, EnemyWarship, fx, fy, direction);
        }
        w = Walker(c, id);
        w->isFriendly = 0;
        w->actionState = InvaderWarshipActionWaiting;
        w->waitTicks = (int16_t)(i * 25 + 10);
        o->nameWalker(o->userData, id);
        w->isGhost = 1;
        w->isBoat = 1;
        w->cartImageId = 0;
        o->initCombat(o->userData, id);
        w->waitTicksNextTarget = (uint8_t)*c->month;
    }
    if (count > 0) {
        RandomGeneratorAdvance(&c->random);
        pick = (int32_t)(c->random.values->random1_15Bit % (uint32_t)count);
    }
    if (size == 0) {
        return tile;
    }
    px = (int16_t)seaX[pick];
    py = (int16_t)seaY[pick];
    for (int32_t boat = 0; size != 0; ++boat) {
        int32_t load, id, fx = x, fy = y;
        WalkerRecord *w;
        if (size >= 0x10) {
            load = 0x10;
            size -= 0x10;
        } else {
            load = size;
            size = 0;
        }
        o->freeWaterTile(o->userData, &fx, &fy);
        id = o->createWalker(o->userData, 0, kind == InvasionNationEgyptian ? EgyptianTransport : EnemyTransport, fx, fy, direction);
        w = Walker(c, id);
        w->shipLandingX = (int16_t)(px);
        w->shipLandingY = (int16_t)(py);
        w->isFriendly = 0;
        w->actionState = InvaderTransportActionWaiting;
        w->waitTicks = (int16_t)(boat * 40 + 10);
        o->nameWalker(o->userData, id);
        w->isGhost = 1;
        w->isBoat = 1;
        w->cartImageId = 0;
        o->initTransport(o->userData, id);
        w->hasLegionAboard = 1;
        w->invasionSoldiers = load;
        w->invasionSequence = *c->invasionCounter;
        w->invasionNation = kind;
        w->invasionFormationParam = target;
        w->invasionEventId = event;
    }
    return tile;
}

int32_t InvasionLaunch(const InvasionLaunchContext *c,
    const InvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event)
{
    ScenarioEvent *e = NULL;
    int32_t groups[3], sizes[3][4], total, b, a, x, y, direction, tile, spawned = 0;
    uint32_t terrain;

    if (event >= 0 && event < *c->eventCount) {
        e = &c->events[event];
        e->isActive = 1;
    }
    if (point >= 9 && point <= 0x10 && kind != InvasionNationBedouin) {
        return LaunchBySea(c, o, kind, size, point, target, event, e);
    }
    total = AdjustByPercentage(size, c->difficultyPercent[*c->difficulty]);
    if (total >= 0x96) {
        total = 0x96;
    }
    NextCounter(c);
    if (kind == InvasionNationEgyptian) {
        (void)AdjustByPercentage(total, c->walkerTypes[KingdomInfantryModel].invasionPercentage);
        b = AdjustByPercentage(total, c->walkerTypes[KingdomArcherModel].invasionPercentage);
        a = AdjustByPercentage(total, c->walkerTypes[KingdomChariotModel].invasionPercentage);
    } else if (kind == InvasionNationBedouin) {
        (void)AdjustByPercentage(total, c->walkerTypes[BedouinModel].invasionPercentage);
        b = AdjustByPercentage(total, 0);
        a = AdjustByPercentage(total, 0);
    } else {
        (void)AdjustByPercentage(total, c->walkerTypes[EnemyInfantryModel].invasionPercentage);
        b = AdjustByPercentage(total, c->walkerTypes[EnemyArcherModel].invasionPercentage);
        a = AdjustByPercentage(total, c->walkerTypes[EnemyChariotModel].invasionPercentage);
    }
    memset(sizes, 0, sizeof sizes);
    groups[0] = Split(total - a - b, sizes[0]);
    groups[1] = Split(b, sizes[1]);
    groups[2] = Split(a, sizes[2]);
    /* Native 0x004470CE: cmp kind, 0Bh. */
    if (kind == InvasionNationPersian) {
        x = *c->exitX;
        y = *c->exitY;
        if (x == -1 || y == -1) {
            x = *c->entryX;
            y = *c->entryY;
        }
    } else {
        int32_t valid = 0, index;
        for (int32_t i = 0; i < 8; ++i) {
            if (c->pointX[i] != -1) {
                ++valid;
            }
        }
        if (point == 8) {
            const uint32_t r = c->random.values->random1_7Bit;
            index = (int32_t)(valid <= 2 ? r & 1u : valid <= 4 ? r & 3u : r & 7u);
        } else {
            index = point - 1;
        }
        for (int32_t tries = 0; tries < 8 && c->pointX[index] == -1; ++tries) {
            if (++index >= 8) {
                index = 0;
            }
        }
        ResolvePoint(c, index, &x, &y);
    }
    direction = EntryDirection(c, x, y);
    tile = *c->mapGridStart + y * 0xe4 + x;
    terrain = c->terrain[tile];
    if ((terrain & (TerrainFlagTree|TerrainFlagRock|TerrainFlagElevation)) != 0) {
        return -1;
    }
    if ((terrain & TerrainFlagWater) != 0) {
        if ((terrain & TerrainFlagRoad) == 0) {
            return -1;
        }
    } else if ((terrain & TerrainMaskBuildingCanalWallGatehouse) != 0) {
        o->collapseCell(o->userData, x, y, tile);
    }
    for (int32_t g = 0; g < 3; ++g) {
        int32_t type, rank = FormationLayoutEnemyDoubleLine;
        if (groups[g] <= 0) {
            continue;
        }
        if (kind == InvasionNationEgyptian) {
            type = g == 1 ? EgyptianArcher : g == 2 ? EgyptianChariot : EgyptianInfantry;
        } else if (kind == InvasionNationBedouin) {
            type = BedouinInfantry;
            rank = FormationLayoutMob;
        } else {
            type = g == 1 ? EnemyArcher : g == 2 ? EnemyChariot : EnemyInfantry;
        }
        for (int32_t k = 0; k < groups[g]; ++k) {
            const int32_t formation = o->allocateFormation(o->userData, type, rank, direction, x, y);
            FormationRecord *f;
            if (formation <= 0) {
                continue;
            }
            f = FormationAt(c, formation);
            f->attackType = (int16_t)target;
            f->orientation = (uint8_t)direction;
            f->enemyType = (uint8_t)kind;
            f->invasionEventId = (int16_t)event;
            f->invasionSequence = (int16_t)*c->invasionCounter;
            for (int32_t j = 0; j < sizes[g][k]; ++j) {
                const int32_t id = o->createWalker(o->userData, 0, type, x, y, direction);
                WalkerRecord *w = Walker(c, id);
                w->isFriendly = 0;
                w->actionState = EnemyActionRegrouping;
                w->waitTicks = (int16_t)((j + spawned * 20 + 1) * 10);
                w->formationIndex = (int16_t)(formation);
                o->nameWalker(o->userData, id);
                w->isGhost = 1;
            }
            ++spawned;
        }
    }
    return tile;
}
