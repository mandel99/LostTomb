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

enum { ArmyFormationCount = 50 };

/* Native formation record (0x00BCB9C8, stride 0x90) as used by the enemy
 * army and herd updates. */
typedef struct ArmyFormation {
    uint8_t state;                          /* 0x00 */
    uint8_t reserved001[3];
    int16_t walkerType;                    /* 0x04 */
    int16_t buildingId;                    /* 0x06 */
    int16_t memberIds[16];                 /* 0x08 */
    uint8_t memberCount;                   /* 0x28 */
    uint8_t maximumWalkers;                /* 0x29 */
    int16_t layout;                         /* 0x2A */
    uint8_t reserved02c[2];
    int16_t x, y;                           /* 0x2E */
    int16_t orderX, orderY;               /* 0x32: the standard's ordered tile */
    int16_t homeX, homeY;                 /* 0x36 */
    int16_t destinationX, destinationY;   /* 0x3A */
    int16_t destinationBuildingId;        /* 0x3E */
    int16_t standardWalkerId;             /* 0x40: the legion's standard (walker type 14) */
    uint8_t isLegion;                      /* 0x42 */
    uint8_t reserved043;
    int16_t attackType;                    /* 0x44 */
    uint8_t reserved046[2];
    int16_t hasMilitaryTraining;          /* 0x48: raises the morale cap (004B7B50) */
    uint8_t reserved04a[4];
    int16_t waitTicks;                     /* 0x4E */
    int16_t recentFight;                   /* 0x50 */
    int16_t durationAdvance;               /* 0x52 */
    union { int16_t durationRegroup, herdMoveTicks; }; /* 0x54 */
    int16_t durationHalt;                  /* 0x56 */
    int16_t enemyLegionIndex;             /* 0x58 */
    uint8_t reserved05a[2];
    int16_t missileFired;                  /* 0x5C */
    int16_t missileAttackTimeout;         /* 0x5E */
    int16_t missileAttackFormationId;    /* 0x60 */
    uint8_t reserved062[4];
    uint8_t monthsLowMorale;              /* 0x66 */
    uint8_t reserved067;
    uint8_t ticksWithoutTarget;           /* 0x68 */
    uint8_t herdKind;                      /* 0x69 */
    uint8_t invasionKind;                  /* 0x6A */
    uint8_t direction;                      /* 0x6B: facing set by the melee step */
    uint8_t reserved06c[4];
    /* 0x70: direction update countdown (004B8130). Nothing sets it; the soldier
       image 0048E9E0 still reads it as a standing facing below 8. */
    uint8_t directionDelay;
    uint8_t orientation;                    /* 0x71 */
    uint8_t reserved072;
    uint8_t monthsVeryLowMorale;         /* 0x73 */
    uint8_t herdAction;                    /* 0x74 */
    uint8_t herdSpawnTicks;               /* 0x75 */
    uint8_t herdMoveFlag;                 /* 0x76 */
    uint8_t layoutToggled;                 /* 0x77: the legion button flips it and picks layout 2 or 1 (00406866) */
    int16_t invasionId;                    /* 0x78 */
    uint8_t reserved07a[4];
    int16_t moveOrderActive;              /* 0x7E: set by the move order 004B6A40 */
    int16_t moveOrderTicks;               /* 0x80: clears the order after 2000 ticks */
    int16_t minimapStatus;                 /* 0x82 */
    int32_t shipWalkerId;                 /* 0x84: transport boat carrying the legion */
    int16_t invasionSequence;              /* 0x88 */
    uint8_t reserved08a[2];
    int32_t targetFormationId;            /* 0x8C */
} ArmyFormation;

_Static_assert(sizeof(ArmyFormation) == 0x90 &&
    offsetof(ArmyFormation, memberIds) == 0x08 &&
    offsetof(ArmyFormation, memberCount) == 0x28 &&
    offsetof(ArmyFormation, layout) == 0x2a &&
    offsetof(ArmyFormation, x) == 0x2e &&
    offsetof(ArmyFormation, orderX) == 0x32 &&
    offsetof(ArmyFormation, hasMilitaryTraining) == 0x48 &&
    offsetof(ArmyFormation, direction) == 0x6b &&
    offsetof(ArmyFormation, directionDelay) == 0x70 &&
    offsetof(ArmyFormation, moveOrderActive) == 0x7e &&
    offsetof(ArmyFormation, shipWalkerId) == 0x84 &&
    offsetof(ArmyFormation, homeX) == 0x36 &&
    offsetof(ArmyFormation, destinationX) == 0x3a &&
    offsetof(ArmyFormation, destinationBuildingId) == 0x3e &&
    offsetof(ArmyFormation, isLegion) == 0x42 &&
    offsetof(ArmyFormation, waitTicks) == 0x4e &&
    offsetof(ArmyFormation, durationRegroup) == 0x54 &&
    offsetof(ArmyFormation, enemyLegionIndex) == 0x58 &&
    offsetof(ArmyFormation, missileFired) == 0x5c &&
    offsetof(ArmyFormation, missileAttackFormationId) == 0x60 &&
    offsetof(ArmyFormation, monthsLowMorale) == 0x66 &&
    offsetof(ArmyFormation, herdKind) == 0x69 &&
    offsetof(ArmyFormation, orientation) == 0x71 &&
    offsetof(ArmyFormation, herdAction) == 0x74 &&
    offsetof(ArmyFormation, invasionId) == 0x78,
    "army formation view must keep the native offsets");
_Static_assert(offsetof(ArmyFormation, minimapStatus) == 0x82,
    "native minimap formation status");
_Static_assert(offsetof(ArmyFormation, targetFormationId) == 0x8c,
    "native combat target formation");
_Static_assert(offsetof(ScenarioEvent, data.invasionData.ignoreSoldiers) == 0x4a,
    "invasion army data must start at native offset 0x3A");

/* Herd difficulty rule (0x005E4C20 by difficulty, 0x005E4CB0 by variant +
 * difficulty * 2), stride 0x30. */
typedef struct ArmyHerdRule {
    int32_t walkerType;      /* 0x00 */
    uint8_t reserved04[4];
    int32_t maximumWalkers;  /* 0x08 */
    uint8_t noRespawn;       /* 0x0C: no spawning once the herd is empty */
    uint8_t reserved0d[3];
    int32_t spawnDelay;      /* 0x10 */
    int32_t moveDelay;       /* 0x14 */
    int32_t moveRadius;      /* 0x18 */
    uint8_t reserved1c[0x14];
} ArmyHerdRule;
_Static_assert(sizeof(ArmyHerdRule) == 0x30 &&
    offsetof(ArmyHerdRule, spawnDelay) == 0x10,
    "herd rule must keep the native 48-byte layout");

/* Player record fields read here (0x00EA1870 + player * 0x49D8). */
typedef struct ArmyPlayer {
    uint8_t reserved0000[0x4478];
    int16_t templeComplexFlag;   /* 0x4478 */
    uint8_t reserved447a[0x4678 - 0x447a];
    int32_t soldiers;              /* 0x4678 */
    uint8_t reserved467c[0x472c - 0x467c];
    int32_t templeComplexId;     /* 0x472C */
    uint8_t reserved4730[0x49d8 - 0x4730];
} ArmyPlayer;
_Static_assert(sizeof(ArmyPlayer) == 0x49d8 &&
    offsetof(ArmyPlayer, soldiers) == 0x4678 &&
    offsetof(ArmyPlayer, templeComplexId) == 0x472c,
    "army player view must keep the native offsets");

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
    ArmyFormation *formations;         /* 0x00BCB9C8 */
    WalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    int16_t *slotWalkers;                    /* 0x004B3250 slot links */
    ScenarioEvent *events;             /* 0x00785D74 */
    const int32_t *eventCount;               /* 0x00785D70 */
    uint8_t *invasionSearchFlag;  /* 0x0078A634 */
    int32_t *currentEventIndex;   /* 0x005D9A40 */
    const ArmyPlayer *players;         /* 0x00EA1870 */
    const uint32_t *currentPlayer;           /* 0x00EAAC28 */
    const int32_t *formationTotals;          /* 0x00D05630..0x00D0563C */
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
    const BuildingTypeRecord *buildings;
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
