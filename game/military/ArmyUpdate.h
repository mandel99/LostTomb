#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/TypeQueries.h"
#include "core/CrtRandom.h"
#include "editor/Validation.h"
#include "events/EventQueries.h"
#include "map/AnimalRouting.h"
#include "runtime/RandomGenerator.h"
#include "walker/Create.h"
#include "walker/RecordQueries.h"
#include "scenario/PlayerRecord.h"
#include "military/FormationRecord.h"

enum { ArmyFormationCount = 50 };


_Static_assert(offsetof(ScenarioEvent, data.invasionData.ignoreSoldiers) == 0x4a,
    "invasion army data must start at native offset 0x3A");

/* Herd difficulty rule (0x005E4C20 by difficulty, 0x005E4CB0 by variant +
 * difficulty * 2), stride 0x30. */
typedef struct ArmyHerdRule {
    int32_t walkerType;      /* 0x00 */
    uint8_t reserved[4];
    int32_t maximumWalkers;  /* 0x08 */
    uint8_t noRespawn;       /* 0x0C: no spawning once the herd is empty */
    uint8_t reserved2[3];
    int32_t spawnDelay;      /* 0x10 */
    int32_t moveDelay;       /* 0x14 */
    int32_t moveRadius;      /* 0x18 */
    uint8_t reserved3[0x14];
} ArmyHerdRule;
_Static_assert(sizeof(ArmyHerdRule) == 0x30 &&
    offsetof(ArmyHerdRule, spawnDelay) == 0x10,
    "herd rule must keep the native 48-byte layout");


/* Clean owners with normalized or wide contracts, bound by the host. */
typedef struct ArmyOperations {
    void (*updateSoldierStrength)(void *userData);                    /* 0x004BA090 */
    int32_t (*maximumSoldierStrength)(void *userData,
        int32_t x, int32_t y, int32_t radius);                           /* 0x004BA290 */
    uint8_t (*setEnemyTargetBuilding)(void *userData, int32_t id);   /* 0x004BA3B0 */
    void (*resetEnemyWalkers)(void *userData, int32_t id);            /* 0x004BA040 */
    void (*setEnemiesFleeing)(void *userData);                        /* 0x004B9F90 */
    void (*setEnemyDestination)(void *userData, int32_t id);          /* 0x004BA690 */
    int32_t (*enemyMoveTo)(void *userData, int32_t id,
        int32_t x, int32_t y);                                           /* 0x004BA7E0 */
    /* 0x004B7790 children, in native order. */
    void (*calculateLegionTotals)(void *userData);                    /* 0x004B77D0 */
    void (*calculateFigures)(void *userData);                          /* 0x004B7C80 */
    void (*updateDirections)(void *userData);                          /* 0x004B8130 */
    void (*decreaseWalkerDamage)(void *userData);                     /* 0x004B7920 */
    void (*updateMonthlyMorale)(void *userData);                      /* 0x004B79F0 */
    void (*setMaxWalkers)(void *userData);                            /* 0x004B8080 */
    void (*legionUpdate)(void *userData);                              /* 0x004B8B20 */
} ArmyOperations;

typedef struct ArmyUpdateContext {
    FormationRecord *formations;         /* 0x00BCB9C8 */
    WalkerRecord *walkers;        /* 0x00BCD5F8 */
    int16_t *slotWalkers;                    /* 0x004B3250 slot links */
    ScenarioEvent *events;             /* 0x00785D74 */
    const int32_t *eventCount;               /* 0x00785D70 */
    uint8_t *invasionSearchFlag;  /* 0x0078A634 */
    int32_t *currentEventIndex;   /* 0x005D9A40 */
    const CityRecord *players;         /* 0x00EA1870 */
    const uint32_t *currentPlayer;           /* 0x00EAAC28 */
    const uint32_t *formationTotals[4];      /* 0x00D05630 0x00D05634 0x00D05638 0x00D0563C */
    int32_t *soldierStrengthTicks;          /* 0x00D0562C */
    const int32_t *mapResultX, *mapResultY;   /* 0x00D3B4E4 / 0x00D3B4E0 */
    const int32_t *moveResultX, *moveResultY; /* 0x00BCB9A8 / 0x00BCB9A4 */
    const int32_t (*regroupOffsets)[2];      /* 0x005DCB1C [layout][4][20] */
    const AnimalRoutingContext *routing;
    /* Herds 0x004B92E0. */
    const uint32_t *difficulty;               /* 0x00784CB0 (low byte) */
    const int16_t *herdVariant;              /* 0x00784B94 */
    const ArmyHerdRule *herdRules;    /* 0x005E4C20 */
    const ArmyHerdRule *variantRules; /* 0x005E4CB0 */
    const int32_t (*spawnOffsets)[2];        /* 0x005CDB78, 16 tiles */
    const int32_t (*spawnOffsetsAlt)[2];    /* 0x005CD978, 16 tiles */
    const BuildingRecord *buildings;
    const uint32_t *terrain;
    const int16_t *buildingGrid;             /* 0x00B4E6FC */
    const int32_t *gridOrigin;               /* 0x00BCA2D8 */
    const EditorTerrainKindContext *terrainKind;
    const RandomGeneratorContext *random;
    CrtRandom *crtRandom; /* 0x00604950 */
    WalkerCreateContext *walkerCreate;
    const ArmyOperations *operations;
    void *userData;
} ArmyUpdateContext;

/* 0x004B8CF0: invading army formations (advance/regroup/halt cycle). */
void FormationEnemyUpdate(const ArmyUpdateContext *c);
/* 0x004B92E0: herd spawning and roaming. */
void FormationHerdUpdate(const ArmyUpdateContext *c);
/* 0x004B7790: army tick; mode 0 also runs the monthly morale update. */
void ArmyUpdateAll(const ArmyUpdateContext *c, int32_t mode);
