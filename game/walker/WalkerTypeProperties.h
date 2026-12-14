#pragma once

#include <stdint.h>

/* First model column, "type of fighting unit". Contact between two walkers
   starts a fight or not by this pair of categories. */
typedef enum WalkerCategory {
    WalkerCategoryNone = 0,
    WalkerCategoryCitizen = 1,
    WalkerCategoryArmed = 2,
    WalkerCategoryEnemy = 3,
    WalkerCategoryCriminal = 4,
    WalkerCategoryNative = 5,
    WalkerCategoryPrey = 6,
    WalkerCategoryPredator = 7
} WalkerCategory;

/* The model of one walker type, a row of the native table 0x007090CC. */
typedef struct WalkerTypeProperties {
    int32_t category;
    int32_t maximumDamage;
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
    int32_t modelColumnM;
    int32_t modelColumnN;
} WalkerTypeProperties;
