#pragma once

#include <stddef.h>
#include <stdint.h>
#include "walker/WalkerTypeProperties.h"

enum {
    FigureModelRecordCount = 110,
    EnemyModelNationCount = 12,
    EnemyModelTypeCount = 5,
    FigureModelFieldCount = 14
};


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

typedef WalkerTypeProperties FigureModelTable[
    FigureModelRecordCount];
typedef WalkerTypeProperties EnemyModelTable[
    EnemyModelNationCount][EnemyModelTypeCount];

