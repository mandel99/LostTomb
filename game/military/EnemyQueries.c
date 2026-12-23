#include "military/EnemyQueries.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"

#include <string.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "walker/WalkerStateIds.h"
#include "building/BuildingRecord.h"
#include "military/FormationRecord.h"

enum {
    GridStride = 228,
     WalkerActionCorpse = 4, WalkerActionAttack = 5,
    FormationMaximumWalkers = 16, MaximumLegions = 6,
    StrengthRings = 6, MaximumStrengthRadius = 7, SoldiersPerRing = 3,
    ProtectionBonus = 2,
    EnemyTypeFirst = 43, EnemyTypeLast = 53,
    EnemyTypeEgyptianInfantry = 54, EnemyTypeEgyptianArcher = 55,
    EnemyTypeEgyptianChariot = 56,
    MessageEnemiesLeaving = 304, 
    AttackTypeRandom = 4, AttackListLength = 100, AttackStartDistance = 10000,
    StrengthSize = 0xCB10
};

/* Complete C translation of Pharaoh.exe 0x004B9F90. */
void SetEnemiesFleeing(const EnemyQueryContext *c)
{
    int32_t *const leftCell = &CityRecordsOfField(c->enemiesToLeave,
        enemiesToLeave)[*c->currentPlayer].enemiesToLeave;
    int32_t left = *leftCell, first = 0;
    if (left <= 0)
        return;
    for (int32_t id = 1; id < WalkerRecordCount; ++id) {
        WalkerRecord *w = &c->walkers[id];
        const uint8_t type = w->type;
        if (w->state != WalkerStateAlive)
            continue;
        if (left <= 0)
            break;
        if ((type >= EnemyTypeFirst && type <= EnemyTypeLast) || type == KingdomSoldier ||
            type == BedouinInfantry || type == EnemyTypeEgyptianInfantry ||
            type == EnemyTypeEgyptianArcher || type == EnemyTypeEgyptianChariot) {
            --left;
            w->actionState = WalkerActionCorpse;
            if (first == 0)
                first = w->gridOffset;
        }
    }
    *leftCell = 0;
    *c->messageUsePopup = 1;
    c->postMessage(c->userData, MessageEnemiesLeaving, 0, first, 0, 0);
}

/* Complete C translation of Pharaoh.exe 0x004BA040. */
void ResetEnemyWalkers(const EnemyQueryContext *c, int32_t formationId)
{
    const FormationRecord *f = &c->formations[formationId];
    for (int32_t i = 0; i < FormationMaximumWalkers; ++i) {
        const int32_t id = f->memberIds[i];
        if (id > 0) {
            WalkerRecord *w = &c->walkers[id];
            if (w->actionState != WalkerActionAttack && w->actionState != WalkerActionCorpse) {
                w->actionState = EnemyActionRegrouping;
                w->waitTicks = 0;
            }
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA180. */
__declspec(noinline) void AddSoldierStrength(const EnemyQueryContext *c,
    int32_t x, int32_t y, int32_t radius, int32_t amount)
{
    int32_t xMin = x - radius, yMin = y - radius, xMax = x + radius, yMax = y + radius;
    int32_t grid, rowStep;
    if (xMin < 0) xMin = 0;
    if (yMin < 0) yMin = 0;
    if (xMax >= *c->mapWidth) xMax = *c->mapWidth - 1;
    if (yMax >= *c->mapHeight) yMax = *c->mapHeight - 1;
    *c->mapResultY = yMin;
    grid = *c->gridOrigin + yMin * GridStride + xMin;
    rowStep = xMin - xMax + GridStride - 1;
    if (yMin > yMax)
        return;
    *c->mapResultY = yMax + 1;
    for (int32_t yy = yMin; yy <= yMax; ++yy) {
        *c->mapResultX = xMin;
        if (xMin <= xMax) {
            *c->mapResultX = xMax + 1;
            for (int32_t xx = xMin; xx <= xMax; ++xx, ++grid) {
                const uint8_t value = (uint8_t)(c->soldierStrength[grid] + amount);
                const int32_t walker = c->walkerGrid[grid];
                c->soldierStrength[grid] = value;
                if (walker > 0 && c->walkers[walker].type >= Archer &&
                    c->walkers[walker].type <= Charioteer)
                    c->soldierStrength[grid] = (uint8_t)(value + ProtectionBonus);
            }
        }
        grid += rowStep;
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA090. */
void UpdateSoldierStrength(const EnemyQueryContext *c)
{
    memset(c->soldierStrength, 0, StrengthSize);
    for (int32_t id = 1; id <= MaximumLegions; ++id) {
        const FormationRecord *f = &c->formations[id];
        if (f->state != 1 || f->isLegion == 0)
            continue;
        for (int32_t ring = 0; ring < StrengthRings; ++ring)
            if (f->memberCount > ring * SoldiersPerRing)
                AddSoldierStrength(c, f->x, f->y, MaximumStrengthRadius - ring, 1);
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA290. */
int32_t GetMaximumSoldierStrength(const EnemyQueryContext *c,
    int32_t x, int32_t y, int32_t radius)
{
    int32_t xMin = x - radius, yMin = y - radius, xMax = x + radius, yMax = y + radius;
    int32_t best = 0, bestX = x, bestY = y, grid, rowStep, yy;
    if (xMin < 0) xMin = 0;
    if (yMin < 0) yMin = 0;
    if (xMax >= *c->mapWidth) xMax = *c->mapWidth - 1;
    if (yMax >= *c->mapHeight) yMax = *c->mapHeight - 1;
    *c->mapResultY = yMin;
    grid = *c->gridOrigin + yMin * GridStride + xMin;
    rowStep = xMin - xMax + GridStride - 1;
    if (yMin > yMax)
        return 0;
    for (yy = yMin; yy <= yMax; ++yy) {
        int32_t xx = xMin;
        *c->mapResultX = xMin;
        if (xMin <= xMax) {
            for (; xx <= xMax; ++xx, ++grid) {
                if (c->routingDistance[grid] > 0 && c->soldierStrength[grid] > best) {
                    best = c->soldierStrength[grid];
                    bestX = xx;
                    bestY = yy;
                }
            }
            *c->mapResultX = xx;
        }
        grid += rowStep;
    }
    *c->mapResultY = yy;
    if (best <= 0)
        return 0;
    *c->mapResultY = bestY;
    *c->mapResultX = bestX;
    return 1;
}

/* One pass of the target search over all buildings in use. */
static void FindTarget(const EnemyQueryContext *c, const FormationRecord *f,
    const int16_t *types, int32_t *bestIndex, int32_t *bestDistance, int32_t *bestId)
{
    for (int32_t id = 1; id < BuildingRecordCount; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        if (b->state != BuildingStateInUse || c->soldierStrength[b->gridOffset] != 0 ||
            c->routingDistance[b->gridOffset] <= 0)
            continue;
        for (int32_t i = 0; i <= *bestIndex && i < AttackListLength; ++i) {
            int32_t dx, dy, distance;
            if (types[i] == 0)
                break;
            if (b->buildingType != types[i])
                continue;
            dx = f->x > b->x ? f->x - b->x : (f->x < b->x ? b->x - f->x : 0);
            dy = f->y > b->y ? f->y - b->y : (f->y < b->y ? b->y - f->y : 0);
            *c->targetDistanceX = dx;
            *c->targetDistanceY = dy;
            distance = dx >= dy ? dx : dy;
            if (i < *bestIndex) {
                *bestIndex = i;
                *bestDistance = distance;
                *bestId = id;
            } else if (distance < *bestDistance) {
                *bestDistance = distance;
                *bestId = id;
            }
            break;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x004BA3B0. */
uint8_t SetEnemyTargetBuilding(const EnemyQueryContext *c, int32_t formationId)
{
    FormationRecord *f = &c->formations[formationId];
    int32_t kind = f->attackType, bestIndex = AttackListLength;
    int32_t bestDistance = AttackStartDistance, bestId = 0;
    const BuildingRecord *b;
    if (kind == AttackTypeRandom)
        kind = (int32_t)(CrtRandomNext(c->crtRandom) & 3u);
    c->buildEnemyRouting(c->userData, f->x, f->y, -2, -2);
    FindTarget(c, f, c->attackPriority + kind * AttackListLength, &bestIndex, &bestDistance, &bestId);
    if (bestId <= 0) {
        FindTarget(c, f, c->attackFallback, &bestIndex, &bestDistance, &bestId);
        if (bestId <= 0)
            return 0;
    }
    b = &c->buildings[bestId];
    if (b->buildingType == StorageYard || b->buildingType == StorageYardUp) {
        f->destinationX = (int16_t)(b->x + 1);
        f->destinationY = b->y;
        f->destinationBuildingId = (int16_t)(bestId + 1);
    } else {
        f->destinationX = b->x;
        f->destinationY = b->y;
        f->destinationBuildingId = (int16_t)bestId;
    }
    return 1;
}
