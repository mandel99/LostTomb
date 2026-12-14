#pragma once

#include <stddef.h>
#include <stdint.h>

#include "core/CrtRandom.h"
#include "walker/RecordQueries.h"
#include "building/BuildingRecord.h"
#include "military/FormationRecord.h"



typedef struct EnemyQueryContext {
    WalkerRecord *walkers;              /* 0x00BCD5F8 */
    FormationRecord *formations;              /* 0x00BCB9C8 */
    const BuildingRecord *buildings;    /* 0x007999D8 */
    uint8_t *soldierStrength;                      /* 0x00A835FC */
    const int16_t *walkerGrid;                     /* 0x00B350DC */
    const int32_t *routingDistance;                /* 0x00EED760 */
    const int32_t *mapWidth;                       /* 0x00BCA2D0 */
    const int32_t *mapHeight;                      /* 0x00BCA2D4 */
    const int32_t *gridOrigin;                     /* 0x00BCA2D8 */
    int32_t *mapResultX;                          /* 0x00D3B4E4 */
    int32_t *mapResultY;                          /* 0x00D3B4E0 */
    int32_t *targetDistanceX;                     /* 0x00D3B4FC */
    int32_t *targetDistanceY;                     /* 0x00D3B4F8 */
    const uint32_t *currentPlayer;                 /* 0x00EAAC28 */
    int32_t *enemiesToLeave;                      /* 0x00EA5E40, player stride 0x49D8 */
    int32_t *messageUsePopup;                     /* 0x00E950DC */
    const int16_t *attackPriority;                 /* 0x005DEB9C, [attack type][100] */
    const int16_t *attackFallback;                 /* 0x005DEEBC, 100 types */
    CrtRandom *crtRandom;                   /* 0x00604950 */
    void (*postMessage)(void *, int32_t message, int32_t param1, int32_t gridOffset,
        int32_t param2, int32_t param3);                                    /* 0x004E0CF0 */
    void (*buildEnemyRouting)(void *, int32_t x, int32_t y, int32_t a,
        int32_t b);                                                         /* 0x0051B040 */
    void *userData;
} EnemyQueryContext;

/* 0x004B9F90 */
void SetEnemiesFleeing(const EnemyQueryContext *context);
/* 0x004BA040 */
void ResetEnemyWalkers(const EnemyQueryContext *context, int32_t formationId);
/* 0x004BA090 */
void UpdateSoldierStrength(const EnemyQueryContext *context);
/* 0x004BA180 */
void AddSoldierStrength(const EnemyQueryContext *context,
    int32_t x, int32_t y, int32_t radius, int32_t amount);
/* 0x004BA290 */
int32_t GetMaximumSoldierStrength(const EnemyQueryContext *context,
    int32_t x, int32_t y, int32_t radius);
/* 0x004BA3B0 */
uint8_t SetEnemyTargetBuilding(const EnemyQueryContext *context,
    int32_t formationId);
