#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    FigureModelRecordCount = 110,
    EnemyModelNationCount = 12,
    EnemyModelTypeCount = 5,
    FigureModelFieldCount = 14
};

typedef struct FigureModelRecord {
    int32_t category;
    int32_t maxDamage;
    int32_t attack;
    int32_t defense;
    int32_t missileDefense;
    int32_t missileAttack;
    int32_t missileRange;
    int32_t missileDelay;
    int32_t speed;
    int32_t invasionPercentage;
    int32_t fastRunTileLimit;
    int32_t activeMoveCallLimit;
    int32_t columnM;
    int32_t columnN;
} FigureModelRecord;

/* Figure model rows of the invading and kingdom soldiers. */
enum SoldierFigureModel {
    EnemyArcherModel = 43,
    EnemyInfantryModel = 44,
    EnemyChariotModel = 45,
    KingdomInfantryModel = 54,
    KingdomArcherModel = 55,
    KingdomChariotModel = 56,
    BedouinModel = 99
};

typedef FigureModelRecord FigureModelTable[
    FigureModelRecordCount];
typedef FigureModelRecord EnemyModelTable[
    EnemyModelNationCount][EnemyModelTypeCount];

_Static_assert(sizeof(FigureModelRecord) == 0x38,
    "native figure model rows contain fourteen 32-bit values");
_Static_assert(offsetof(FigureModelRecord, missileDefense) == 0x10 &&
    offsetof(FigureModelRecord, missileRange) == 0x18 &&
    offsetof(FigureModelRecord, speed) == 0x20 &&
    offsetof(FigureModelRecord, invasionPercentage) == 0x24 &&
    offsetof(FigureModelRecord, fastRunTileLimit) == 0x28,
    "figure model members preserve the native row layout");
