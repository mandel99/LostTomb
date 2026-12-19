/* Army tick: invading formations and herds (0x004B7790, 0x004B8CF0,
 * 0x004B92E0). */
#include "religion/GodIds.h"
#include "military/ArmyUpdate.h"
#include "walker/WalkerMotionIds.h"
#include "military/FormationIds.h"

#include <stdbool.h>
#include "walker/WalkerActionIds.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "walker/WalkerTypeIds.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"

enum {
    ROW = 0xe4,
    LastFormation = ArmyFormationCount - 1,
    ActionFleeing = 3, ActionCorpse = 4, ActionAttack = 5,
    ActionHerdMove = 8, ActionHerdSpawned = 0x18,
    HerdActionHunted = 0x11
};

static ScenarioEvent *InvasionNext(const ArmyUpdateContext *c,
    const ScenarioEvent *previous)
{
    return ScenarioInvasionNext(c->events, *c->eventCount, previous,
        true, c->invasionSearchFlag, c->currentEventIndex);
}

static ScenarioInvasionData *InvasionArmy(const ArmyUpdateContext *c,
    int32_t invasionId)
{
    return &ScenarioInvasionEventAt(c->events,
        (size_t)*c->eventCount, invasionId)->data.invasionData;
}

static void Flee(const ArmyUpdateContext *c, const FormationRecord *f)
{
    for (int32_t n = 0; n < 16; ++n) {
        const int32_t walkerId = f->memberIds[n];
        WalkerRecord *w = &c->walkers[walkerId];
        if (w->actionState != ActionAttack && w->actionState != ActionCorpse &&
            w->actionState != ActionFleeing) {
            w->actionState = ActionFleeing;
            WalkerDetachSlotLink(c->walkers, c->slotWalkers, walkerId);
        }
    }
}

/* Choose the army destination once per army and tick (first formation). */
static void PlanArmy(const ArmyUpdateContext *c, FormationRecord *f,
    int32_t id, ScenarioInvasionData *army, int32_t *romanDistance)
{
    const ArmyOperations *op = c->operations;

    army->firstFormationId = (int16_t)id;
    army->homeX = f->x;
    army->homeY = f->y;
    army->layout = f->layout;
    *romanDistance = 0;
    MapRoutingWeightedDistances(c->routing, f->x, f->y, -2, -2, 0, 100000);
    if (op->maximumSoldierStrength(c->userData, f->x, f->y, 16) != 0)
        *romanDistance = 1;
    else if (op->maximumSoldierStrength(c->userData, f->x, f->y, 32) != 0)
        *romanDistance = 2;
    if (army->ignoreSoldiers != 0) {
        *romanDistance = 0;
    } else if (*romanDistance == 1) {
        army->destinationX = (int16_t)*c->mapResultX;
        army->destinationY = (int16_t)*c->mapResultY;
        army->destinationBuildingId = 0;
        return;
    }
    if (op->setEnemyTargetBuilding(c->userData, id) != 0) {
        f->ticksWithoutTarget = 0;
    } else if (++f->ticksWithoutTarget > 0x30) {
        f->monthsLowMorale = 1;
    }
    army->destinationX = f->destinationX;
    army->destinationY = f->destinationY;
    army->destinationBuildingId = f->destinationBuildingId;
}

static void UpdateEnemy(const ArmyUpdateContext *c, FormationRecord *f,
    int32_t id, int32_t *romanDistance)
{
    const ArmyOperations *op = c->operations;
    ScenarioInvasionData *army = InvasionArmy(c, f->invasionEventId);
    bool halt = false, regroup = false, attack = false;
    int32_t target = 0;

    if ((int32_t)*c->formationTotals[0] * 2 < (int32_t)*c->formationTotals[2] && f->walkerType != Archer)
        army->ignoreSoldiers = 1;
    if (f->missileFired != 0) --f->missileFired;
    if (f->missileAttackTimeout != 0) --f->missileAttackTimeout;
    if (f->recentFight != 0) --f->recentFight;
    if (c->players[*c->currentPlayer].soldiers <= 0) {
        f->recentFight = 0;
        f->missileAttackTimeout = 0;
        f->missileFired = 0;
    }
    for (int32_t n = 0; n < 16; ++n) {
        const WalkerRecord *w = &c->walkers[f->memberIds[n]];
        if (w->actionState == ActionAttack) {
            const WalkerRecord *o = &c->walkers[w->opponentId];
            if (o->state == WalkerStateAlive && o->actionState != ActionCorpse &&
                o->type >= Archer && o->type <= Charioteer)
                f->recentFight = 6;
        }
    }
    if (f->monthsVeryLowMorale != 0 || f->monthsLowMorale != 0) {
        Flee(c, f);
        return;
    }
    if (f->memberIds[0] != 0 && c->walkers[f->memberIds[0]].state == WalkerStateAlive) {
        f->x = c->walkers[f->memberIds[0]].x;
        f->y = c->walkers[f->memberIds[0]].y;
    }
    army = InvasionArmy(c, f->invasionEventId);
    if (army->firstFormationId == 0) PlanArmy(c, f, id, army, romanDistance);
    f->enemyLegionIndex = army->formationCount++;
    ++f->waitTicks;
    f->destinationX = army->destinationX;
    f->destinationY = army->destinationY;
    f->destinationBuildingId = army->destinationBuildingId;

    if (f->missileFired != 0) {
        halt = true;
    } else if (f->missileAttackTimeout != 0) {
        target = f->missileAttackFormationId;
        attack = true;
    } else if (f->waitTicks < 0x20) {
        regroup = true;
        f->durationAdvance = 4;
    } else if (army->ignoreSoldiers == 0) {
        int16_t nextRegroup, nextAdvance, nextHalt;
        if (army->layout == FormationLayoutMob || army->layout == 12) {
            nextRegroup = 2;
            if (f->enemyLegionIndex <= 1 && f->enemyLegionIndex >= 0) {
                nextAdvance = 4; nextHalt = 2;
            } else if (f->enemyLegionIndex == 2 || f->enemyLegionIndex == 3) {
                nextAdvance = 5; nextHalt = 3;
            } else {
                nextAdvance = 6; nextHalt = 4;
            }
            if (*romanDistance == 0) {
                nextAdvance += 6; --nextHalt; nextRegroup = 1;
            }
        } else if (*romanDistance == 0) {
            nextRegroup = 1; nextAdvance = 12; nextHalt = 1;
        } else {
            nextRegroup = 6; nextAdvance = 4; nextHalt = 2;
        }
        if (f->durationHalt != 0) {
            halt = true;
            f->durationAdvance = 0;
            f->durationRegroup = 0;
            if (--f->durationHalt <= 0) {
                f->durationRegroup = nextRegroup;
                op->resetEnemyWalkers(c->userData, id);
            }
        } else if (f->durationRegroup != 0) {
            f->durationAdvance = 0;
            f->durationHalt = 0;
            regroup = true;
            if (--f->durationRegroup <= 0) {
                f->durationAdvance = nextAdvance;
                op->resetEnemyWalkers(c->userData, id);
                regroup = false;
            }
        } else {
            f->durationRegroup = 0;
            f->durationHalt = 0;
            if (--f->durationAdvance <= 0) {
                f->durationHalt = nextHalt;
                op->resetEnemyWalkers(c->userData, id);
                halt = true;
            }
        }
    }
    if (f->waitTicks > 0x2d) op->setEnemiesFleeing(c->userData);
    if (halt) {
        f->destinationX = f->x;
        f->destinationY = f->y;
    } else if (attack) {
        if (target < 1) {
            f->destinationX = army->destinationX;
            f->destinationY = army->destinationY;
        } else if (c->formations[target].memberCount != 0) {
            f->destinationX = c->formations[target].x;
            f->destinationY = c->formations[target].y;
        }
    } else if (regroup) {
        const int32_t index = f->enemyLegionIndex +
            ((int32_t)(f->orientation >> 1) + army->layout * 4) * 20;
        if (op->enemyMoveTo(c->userData, id,
                c->regroupOffsets[index][0] + army->homeX,
                c->regroupOffsets[index][1] + army->homeY) != 0) {
            f->destinationX = (int16_t)*c->moveResultX;
            f->destinationY = (int16_t)*c->moveResultY;
        }
    }
}

void FormationEnemyUpdate(const ArmyUpdateContext *c)
{
    const ArmyOperations *op = c->operations;
    ScenarioEvent *event;
    int32_t romanDistance = 0;

    if ((int32_t)*c->formationTotals[3] < 1) {
        for (event = InvasionNext(c, NULL); event; event = InvasionNext(c, event))
            event->data.invasionData.ignoreSoldiers = 0;
        op->setEnemyDestination(c->userData, 0);
        return;
    }
    if (++*c->soldierStrengthTicks > 4) {
        *c->soldierStrengthTicks = 0;
        op->updateSoldierStrength(c->userData);
    }
    for (event = InvasionNext(c, NULL); event; event = InvasionNext(c, event)) {
        event->data.invasionData.firstFormationId = 0;
        event->data.invasionData.formationCount = 0;
    }
    for (int32_t id = 1; id <= LastFormation; ++id) {
        FormationRecord *f = &c->formations[id];
        if (f->state == BuildingStateInUse && f->isLegion == 0 && f->herdKind == 0)
            UpdateEnemy(c, f, id, &romanDistance);
    }
    op->setEnemyDestination(c->userData, 0);
}

static uint32_t Seed1(const ArmyUpdateContext *c)
{
    return c->random->values->seed1;
}

/* Sixteen-tile search from a random start; true with the matching index. */
/* Returns 1 for a free spawn tile, 0 when all 16 tiles were tried and the
 * last one passes the re-check, -1 when the native leaves the update. The
 * native re-queries the terrain kind of the chosen (or last) tile. */
static int32_t FindSpawnTile(const ArmyUpdateContext *c,
    const FormationRecord *f, int8_t mode, uint32_t *index)
{
    uint32_t i = Seed1(c) & 0xfu;
    int32_t n, tile = 0;
    for (n = 0; n < 16; ++n) {
        tile = f->homeX + *c->gridOrigin + c->spawnOffsets[i][0] +
            (c->spawnOffsets[i][1] + f->homeY) * ROW;
        if ((uint8_t)EditorTerrainKindResult(c->terrainKind,
                c->terrain[tile], mode) != 0 && c->buildingGrid[tile] == 0)
            break;
        if (++i > 0xf) i = 0;
    }
    if (n == 16 && c->buildingGrid[tile] != 0) return -1;
    if ((uint8_t)EditorTerrainKindResult(c->terrainKind,
            c->terrain[tile], mode) == 0) return -1;
    if (n == 16) return 0;
    *index = i;
    return 1;
}

static void SpawnAnimal(const ArmyUpdateContext *c, const FormationRecord *f,
    int32_t id, int32_t x, int32_t y, int8_t direction)
{
    const int32_t walkerId = WalkerCreate(c->walkerCreate,
        (uint8_t)f->walkerType, f->walkerType, x, y, direction);
    WalkerRecord *w = &c->walkers[walkerId];
    w->actionState = ActionHerdSpawned;
    w->herdTargetId = (int16_t)id;
    w->waitTicks = 10;
}

/* Roam target: a random reachable tile near the destination, or home. */
static bool RoamTarget(const ArmyUpdateContext *c, const FormationRecord *f,
    int32_t radius, int8_t mode, int32_t *x, int32_t *y)
{
    if (f->destinationX != f->homeX || f->destinationY != f->homeY) {
        RandomGeneratorAdvance(c->random);
        if ((Seed1(c) & 7u) == 0) {
            *x = f->homeX;
            *y = f->homeY;
            return true;
        }
    }
    return MapFindReachableAnimalTile(c->routing, f->destinationX,
        f->destinationY, radius, x, y, mode) != 0;
}

static bool MoveHerd(const ArmyUpdateContext *c, FormationRecord *f,
    int32_t id, int32_t x, int32_t y)
{
    if (c->operations->enemyMoveTo(c->userData, id, x, y) == 0) return false;
    f->destinationX = (int16_t)*c->moveResultX;
    f->destinationY = (int16_t)*c->moveResultY;
    return true;
}

/* herdKind 1: rules by scenario variant and difficulty. */
static void UpdateVariantHerd(const ArmyUpdateContext *c, FormationRecord *f,
    int32_t id, const ArmyHerdRule *rule)
{
    f->walkerType = (int16_t)rule->walkerType;
    f->maximumWalkers = (uint8_t)rule->maximumWalkers;
    if (f->memberCount < f->maximumWalkers &&
        (rule->noRespawn == 0 || f->memberCount != 0)) {
        uint32_t i;
        if (rule->spawnDelay >= (int32_t)++f->herdSpawnTicks) return;
        f->herdSpawnTicks = 0;
        RandomGeneratorAdvance(c->random);
        if (FindSpawnTile(c, f, 0, &i) != 1) return;
        RandomGeneratorAdvance(c->random);
        SpawnAnimal(c, f, id, c->spawnOffsetsAlt[i][0] + f->homeX,
            c->spawnOffsetsAlt[i][1] + f->homeY, (int8_t)(Seed1(c) & 7u));
        return;
    }
    f->herdMoveTicks = (int16_t)(f->herdMoveTicks + 1);
    if (rule->moveDelay < f->herdMoveTicks) {
        int32_t radius = rule->moveRadius;
        int32_t x = f->destinationX, y = f->destinationY;
        f->herdMoveTicks = 0;
        f->herdMoveDirection = 0;
        radius >>= 1;
        if (radius != 0)
            radius += (int32_t)CrtRandomNext(c->crtRandom) % radius;
        if (!RoamTarget(c, f, radius, 0, &x, &y)) return;
        MoveHerd(c, f, id, x, y);
    }
}

static void UpdateHerd(const ArmyUpdateContext *c, FormationRecord *f,
    int32_t id, const ArmyHerdRule *rule, bool fastSpawn)
{
    int32_t radius, x, y;

    f->walkerType = (int16_t)rule->walkerType;
    f->maximumWalkers = (uint8_t)rule->maximumWalkers;
    /* The native discards these two counts (0x004EAA60 / 0x004EAA10). */
    (void)HerdAnimalsCountActionForBuilding(c->walkers, id, AnimalActionFleeing);
    (void)HerdAnimalsCountActiveForBuilding(c->walkers, id);
    f->herdAction = HerdAnimalsCountActionForBuilding(c->walkers, id,
        HerdActionHunted) != 0 ? HerdActionHunted : 0;
    if (f->memberCount < f->maximumWalkers) {
        const int32_t delay = fastSpawn ? rule->spawnDelay / 2 : rule->spawnDelay;
        if (delay < (int32_t)++f->herdSpawnTicks) {
            uint32_t i;
            f->herdSpawnTicks = 0;
            RandomGeneratorAdvance(c->random);
            const int32_t found = FindSpawnTile(c, f, 1, &i);
            if (found < 0) return;
            if (found > 0)
                SpawnAnimal(c, f, id, c->spawnOffsets[i][0] + f->homeX,
                    c->spawnOffsets[i][1] + f->homeY, 0);
        }
    }
    f->herdMoveTicks = (int16_t)(f->herdMoveTicks + 1);
    if (f->herdMoveTicks <= rule->moveDelay ||
        HerdAnimalsCountActionForBuilding(c->walkers, id, AnimalActionAlert) != 0 ||
        HerdAnimalsCountActionForBuilding(c->walkers, id, AnimalActionFleeing) != 0 ||
        f->herdAction == HerdActionHunted) return;
    f->herdMoveTicks = 0;
    f->herdMoveDirection = 0;
    radius = rule->moveRadius >> 1;
    if (radius != 0) {
        RandomGeneratorAdvance(c->random);
        radius += (int32_t)(Seed1(c) & 0x7fffu) % radius;
    }
    RandomGeneratorAdvance(c->random);
    f->herdMoveDirection = (uint8_t)(c->random->values->random1_15Bit & 7u);
    x = f->destinationX;
    y = f->destinationY;
    if (!RoamTarget(c, f, radius, 1, &x, &y)) return;
    if (!MoveHerd(c, f, id, x, y)) return;
    for (int32_t n = 0; n < 16; ++n) {
        const int32_t walkerId = f->memberIds[n];
        WalkerRecord *w;
        if (walkerId <= 0) continue;
        w = &c->walkers[walkerId];
        switch (w->actionState) {
        case WalkerActionFighting: case WalkerActionDying: case AnimalActionKilled: case AnimalActionAlert: case AnimalActionFleeing: case AnimalActionFleeingAlt: break;
        default:
            w->actionState = ActionHerdMove;
            w->waitTicks = 0;
            break;
        }
    }
}

void FormationHerdUpdate(const ArmyUpdateContext *c)
{
    const uint32_t difficulty = *c->difficulty & 0xffu;
    const ArmyHerdRule *base = &c->herdRules[difficulty];
    const ArmyHerdRule *variant =
        &c->variantRules[*c->herdVariant + (int32_t)difficulty * 2];
    const CityRecord *player = &c->players[*c->currentPlayer];
    const bool fastSpawn = player->templeComplexPlaced != 0 &&
        BuildingGroupIndex(c->buildings, player->templeComplexBuildingId) == Osiris &&
        TempleUpgradePresent(c->buildings, player->templeComplexBuildingId, 2);

    for (int32_t id = 1; id <= LastFormation; ++id) {
        FormationRecord *f = &c->formations[id];
        if (f->state != BuildingStateInUse || f->isLegion != 0 || f->herdKind == 0) continue;
        if (f->herdKind == 1) UpdateVariantHerd(c, f, id, variant);
        else UpdateHerd(c, f, id, base, fastSpawn);
    }
}

void ArmyUpdateAll(const ArmyUpdateContext *c, int32_t mode)
{
    const ArmyOperations *op = c->operations;
    op->calculateLegionTotals(c->userData);
    op->calculateFigures(c->userData);
    op->updateDirections(c->userData);
    op->decreaseWalkerDamage(c->userData);
    if (mode == 0) op->updateMonthlyMorale(c->userData);
    op->setMaxWalkers(c->userData);
    op->legionUpdate(c->userData);
    FormationEnemyUpdate(c);
    FormationHerdUpdate(c);
}
