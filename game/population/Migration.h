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
#include "scenario/PlayerRecord.h"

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
    uint8_t reserved[3];
    uint8_t houseIsMerged;
    uint8_t houseSize;
    int16_t x;
    int16_t y;
    uint8_t reserved2[8];
    int16_t subtype;
    uint8_t reserved3[8];
    int16_t housePopulation;
    int16_t housePopulationRoom;
    int16_t distanceFromEntry;
    int16_t houseHighestPopulation;
    uint8_t reserved4[0x0a];
    int16_t immigrantWalkerId;
    uint8_t reserved5[0x1d];
    uint8_t houseWalkerGenerationDelay;
    uint8_t reserved6[0x39];
    uint8_t houseIsSick;
    uint8_t reserved7[0x108 - 0x88];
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



typedef struct MigrationContext {
    MigrationHouse *buildings;
    const int32_t *highestBuildingId;     /* 0x0078D790 */
    CityRecord *cities;           /* 0x00EA1870, player records */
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
