#pragma once

#include <stddef.h>
#include <stdint.h>

#include "building/Allocation.h"
#include "building/HousingWarnings.h"
#include "building/ModelTypes.h"
#include "map/BuildingTiles.h"
#include "population/Displaced.h"
#include "ui/CityMessagePublish.h"
#include "walker/Create.h"

enum {
    MigrationGroupSize = 4,
    MigrationLargeRoom = 8,
    MigrationEmigrationLevels = 10,
    MigrationArrivalDelay = 10,
    MigrationDelayMask = 0x7f,
    MigrationWalkerImmigrant = 1,
    MigrationWalkerEmigrant = 2,
    MigrationBuildingDeleted = 2,
    MigrationActionCreated = 8,
    MigrationWalkerAlive = 1,
    MigrationSecondPlayer = 1
};

/* Typed view of the native 0x108-byte building record fields used here. */
typedef struct MigrationHouse {
    uint8_t state;
    uint8_t reserved01[3];
    uint8_t houseIsMerged;
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved0a[8];
    int16_t subtype;
    uint8_t reserved14[8];
    int16_t housePopulation;
    int16_t housePopulationRoom;
    int16_t distanceFromEntry;
    int16_t houseHighestPopulation;
    uint8_t reserved24[0x0a];
    int16_t immigrantWalkerId;
    uint8_t reserved30[0x1d];
    uint8_t houseWalkerGenerationDelay;
    uint8_t reserved4e[0x39];
    uint8_t houseIsSick;
    uint8_t reserved88[0x108 - 0x88];
} MigrationHouse;

_Static_assert(sizeof(MigrationHouse) == 0x108 &&
    offsetof(MigrationHouse, x) == 0x06 &&
    offsetof(MigrationHouse, subtype) == 0x12 &&
    offsetof(MigrationHouse, housePopulation) == 0x1c &&
    offsetof(MigrationHouse, houseHighestPopulation) == 0x22 &&
    offsetof(MigrationHouse, immigrantWalkerId) == 0x2e &&
    offsetof(MigrationHouse, houseWalkerGenerationDelay) == 0x4d &&
    offsetof(MigrationHouse, houseIsSick) == 0x87,
    "native migration building fields");

/* Typed view of the native 0x49D8-byte city/player bank fields used here. */
typedef struct MigrationCity {
    uint8_t reserved0000[2];
    uint8_t inUse;
    uint8_t reserved0003[0x0d];
    int32_t sentiment;
    uint8_t reserved0014[4];
    int32_t health;
    uint8_t reserved001c[8];
    int32_t population;
    int32_t previousPopulation;
    uint8_t reserved002c[8];
    int32_t totalCapacity;
    int32_t roomInHouses;
    uint8_t reserved003c[0x25c4 - 0x3c];
    int16_t peopleAtAge[100];
    uint8_t reserved268c[0x26dc - 0x268c];
    int32_t birthsThisYear;
    int32_t deathsThisYear;
    int32_t yearlyReset26e4;
    int32_t immigrationAmountPerBatch;
    int32_t emigrationAmountPerBatch;
    int32_t emigrationQueue;
    int32_t immigrationQueue;
    uint8_t reserved26f8[4];
    int32_t populationLastChange;
    int32_t averagePopulation;
    int32_t cumulativePopulation;
    uint8_t reserved2708[8];
    int32_t yearsCounted;
    int32_t yearlyUpdateRequested;
    uint8_t reserved2718[8];
    int32_t immigratedToday;
    int32_t emigratedToday;
    int32_t refusedImmigrantsToday;
    int32_t migrationPercentage;
    uint8_t reserved2730[4];
    int32_t emigrationDuration;
    int32_t immigrationDuration;
    int32_t migrationNewcomers;
    uint8_t reserved2740[0x2778 - 0x2740];
    int16_t entryPointX;
    int16_t entryPointY;
    uint8_t reserved277c[0x2b20 - 0x277c];
    int32_t lowerClassPercentage;
    int32_t workingAgePopulation;
    int32_t workforce;
    uint8_t reserved2b2c[0x4634 - 0x2b2c];
    int32_t enemies;
    uint8_t reserved4638[0x4644 - 0x4638];
    int32_t kingdomSoldiers;
    uint8_t reserved4648[0x469c - 0x4648];
    int32_t highestPopulation;
    uint8_t reserved46a0[0x49d8 - 0x46a0];
} MigrationCity;

_Static_assert(sizeof(MigrationCity) == 0x49d8 &&
    offsetof(MigrationCity, sentiment) == 0x10 &&
    offsetof(MigrationCity, population) == 0x24 &&
    offsetof(MigrationCity, totalCapacity) == 0x34 &&
    offsetof(MigrationCity, immigrationAmountPerBatch) == 0x26e8 &&
    offsetof(MigrationCity, immigratedToday) == 0x2720 &&
    offsetof(MigrationCity, migrationPercentage) == 0x272c &&
    offsetof(MigrationCity, emigrationDuration) == 0x2734 &&
    offsetof(MigrationCity, migrationNewcomers) == 0x273c &&
    offsetof(MigrationCity, entryPointX) == 0x2778 &&
    offsetof(MigrationCity, enemies) == 0x4634 &&
    offsetof(MigrationCity, kingdomSoldiers) == 0x4644 &&
    offsetof(MigrationCity, peopleAtAge) == 0x25c4 &&
    offsetof(MigrationCity, populationLastChange) == 0x26fc &&
    offsetof(MigrationCity, highestPopulation) == 0x469c &&
    offsetof(MigrationCity, health) == 0x18 &&
    offsetof(MigrationCity, birthsThisYear) == 0x26dc &&
    offsetof(MigrationCity, emigrationQueue) == 0x26f0 &&
    offsetof(MigrationCity, averagePopulation) == 0x2700 &&
    offsetof(MigrationCity, yearsCounted) == 0x2710 &&
    offsetof(MigrationCity, yearlyUpdateRequested) == 0x2714 &&
    offsetof(MigrationCity, lowerClassPercentage) == 0x2b20,
    "native migration city fields");

typedef struct MigrationContext {
    MigrationHouse *buildings;
    const int32_t *highestBuildingId;     /* 0x0078D790 */
    MigrationCity *cities;           /* 0x00EA1870, player records */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    const HouseModel *houseModels;  /* 0x0070CDCC */
    /* Native shared large building list, its size and its scan cursor. */
    int16_t *houseIds;                     /* 0x0078E178 */
    int32_t *houseCount;                   /* 0x0078D83C */
    int32_t *houseIndex;                   /* 0x0078D840 */
    WalkerCreateContext *walkerCreate;
    const HousingWarningContext *warnings;
    /* Census age pool shared with the displaced-population owner. */
    const uint32_t *randomPool;            /* 0x00D3B1C8 */
    const int32_t *randomPoolIndex;       /* 0x00D3B1C4 */
    BuildingAllocationContext *allocation;
    MapBuildingTilesContext *tiles;
    const DisplacedPopulationContext *displaced;
    const int32_t *birthRates;             /* 0x005E49AC, per age decade */
    const int32_t (*deathRates)[10];       /* 0x005E49D4, [health / 10][decade] */
    uint8_t *populationMilestones;         /* 0x00E951C5, 9 shown flags */
    const CityMessagePublishContext *messages;
} MigrationContext;

/* Complete typed C translations of Pharaoh.exe entries. */
void HousingRebuildCapacity(MigrationContext *context);       /* 0x00458440 */
void PopulationManagerProcessImmigration(
    MigrationContext *context, int32_t requested);                       /* 0x00458950 */
void PopulationManagerProcessEmigration(
    MigrationContext *context, int32_t requested);                       /* 0x00458B60 */
void MigrationCreateImmigrants(
    MigrationContext *context, int32_t buildingId, uint8_t people);     /* 0x00458D00 */
void PopulationManagerUpdateMigration(
    MigrationContext *context, int32_t playerId);                       /* 0x004E8F80 */
void MigrationCreateEmigrants(
    MigrationContext *context, int32_t buildingId, int32_t people);     /* 0x00458D80 */
void CityPopulationChange(
    MigrationContext *context, int32_t playerId, int32_t change);       /* 0x004E90F0 */
void PopulationManagerHandleHouseOverpopulation(MigrationContext *context);  /* 0x00459070 */
void PopulationManagerPopulationAgeing(MigrationContext *context);          /* 0x004E8650 */
void PopulationManagerPopulationBirths(MigrationContext *context);          /* 0x004E8720 */
void PopulationUpdateWorkforce(MigrationContext *context);    /* 0x00458880 */
void PopulationManagerMonthlyUpdate(MigrationContext *context);               /* 0x00458540 */
