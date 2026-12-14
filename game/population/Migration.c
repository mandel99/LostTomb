#include "population/Migration.h"

#include "building/TypeQueries.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "population/CultureMetrics.h"
#include "runtime/NativeLeafQueries.h"
#include "population/AgeCounts.h"
#include "ui/MessageIds.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerMotionIds.h"

/* Native callees of other functions in this file stay separate calls, as in
   the original, instead of being inlined into their callers. */
#define MigrationOutOfLine __declspec(noinline)

_Static_assert(sizeof(MigrationHouse) == sizeof(BuildingTypeRecord),
    "migration view covers the shared building record");
_Static_assert(offsetof(WalkerQueryRecord, state) == 0x0e &&
    offsetof(WalkerQueryRecord, waitTicks) == 0x36 &&
    offsetof(WalkerQueryRecord, actionState) == 0x38 &&
    offsetof(WalkerQueryRecord, relatedBuildingId5c) == 0x5c &&
    offsetof(WalkerQueryRecord, displacedPeople) == 0x64,
    "native migrant walker fields");

static MigrationCity *CurrentCity(const MigrationContext *context)
{
    return &context->cities[*context->currentPlayer];
}

/* 0x00458440: refresh the house list and per-house room/capacity totals. */
void HousingRebuildCapacity(MigrationContext *context)
{
    enum { MergedHouseTileCount = 4 };
    MigrationCity *second = &context->cities[MigrationSecondPlayer];
    uint32_t count;

    PopulationClearPlayer2Capacity(second->inUse,
        &second->totalCapacity, &second->roomInHouses);
    HousePopulationRebuildList(
        (const BuildingTypeRecord *)context->buildings,
        *context->highestBuildingId, context->houseIds, context->houseCount);
    count = (uint32_t)*context->houseCount;
    *context->houseIndex = 0;
    if ((int32_t)count <= 0) {
        return;
    }
    *context->houseIndex = (int32_t)count;
    for (uint32_t index = 0; index < count; ++index) {
        MigrationHouse *house = &context->buildings[context->houseIds[index]];
        MigrationCity *city;
        uint32_t capacity, room;

        house->housePopulationRoom = 0;
        if (house->distanceFromEntry <= 0) {
            continue;
        }
        capacity = (uint32_t)context->houseModels[house->subtype].maxPeople;
        if (house->houseIsMerged) {
            capacity *= MergedHouseTileCount;
        }
        city = CurrentCity(context);
        room = capacity - (uint32_t)(int32_t)house->housePopulation;
        /* Native counters add modulo 32 bits. */
        city->totalCapacity = (int32_t)((uint32_t)city->totalCapacity + capacity);
        city->roomInHouses = (int32_t)((uint32_t)city->roomInHouses + room);
        if (!house->houseIsSick) {
            house->housePopulationRoom = (int16_t)room;
        }
        if (house->housePopulation > house->houseHighestPopulation) {
            house->houseHighestPopulation = house->housePopulation;
        }
    }
}

/* 0x00458D00 */
MigrationOutOfLine void MigrationCreateImmigrants(
    MigrationContext *context, int32_t buildingId, uint8_t people)
{
    uint32_t playerId = *context->currentPlayer;
    const MigrationCity *city = &context->cities[playerId];
    int32_t walkerId = WalkerCreate(context->walkerCreate,
        (uint8_t)playerId, MigrationWalkerImmigrant,
        city->entryPointX, city->entryPointY, WalkerDirectionTop);
    MigrationHouse *house = &context->buildings[buildingId];
    WalkerQueryRecord *walker = &context->walkerCreate->walkers[walkerId];
    uint8_t delay;

    house->immigrantWalkerId = (int16_t)walkerId;
    delay = house->houseWalkerGenerationDelay & MigrationDelayMask;
    walker->actionState = MigrationActionCreated;
    walker->relatedBuildingId5c = (int16_t)buildingId;
    walker->waitTicks = (int16_t)(delay + MigrationArrivalDelay);
    walker->displacedPeople = people;
}

/* 0x00458950 */
MigrationOutOfLine void PopulationManagerProcessImmigration(
    MigrationContext *context, int32_t requested)
{
    uint32_t count = (uint32_t)*context->houseCount;
    uint32_t index = 0;
    uint32_t remaining = (uint32_t)requested;
    MigrationCity *city;
    uint32_t dailyTotal;

    if ((int32_t)count > 0 && (int32_t)remaining > 0) {
        do {
            MigrationHouse *house = &context->buildings[context->houseIds[index++]];
            int32_t walkerId = house->immigrantWalkerId;
            if (walkerId && context->walkerCreate->walkers[walkerId].state !=
                    MigrationWalkerAlive) {
                house->immigrantWalkerId = 0;
            }
            count = (uint32_t)*context->houseCount;
        } while ((int32_t)index < (int32_t)count);
    }

    /* Native empty-house pass is unreachable: positive requests exhaust the
       cleanup scan and nonpositive requests fail its remaining gate. */
    index = 0;
    if ((int32_t)count > 0) {
        while ((int32_t)remaining > 0) {
            int32_t buildingId = context->houseIds[index++];
            MigrationHouse *house = &context->buildings[buildingId];
            *context->houseIndex = (int32_t)index;
            if (house->distanceFromEntry > 0 &&
                house->housePopulationRoom >= MigrationLargeRoom &&
                !house->immigrantWalkerId) {
                if ((int32_t)remaining > MigrationGroupSize) {
                    MigrationCreateImmigrants(context, buildingId,
                        MigrationGroupSize);
                    remaining -= MigrationGroupSize;
                } else {
                    MigrationCreateImmigrants(context, buildingId,
                        (uint8_t)remaining);
                    remaining = 0;
                }
                index = (uint32_t)*context->houseIndex;
            }
            count = (uint32_t)*context->houseCount;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    index = 0;
    *context->houseIndex = 0;
    if ((int32_t)count > 0) {
        while ((int32_t)remaining > 0) {
            int32_t buildingId = context->houseIds[index++];
            MigrationHouse *house = &context->buildings[buildingId];
            *context->houseIndex = (int32_t)index;
            if (house->distanceFromEntry > 0) {
                int32_t space = house->housePopulationRoom;
                if (space > 0 && !house->immigrantWalkerId) {
                    if ((int32_t)remaining > space) {
                        MigrationCreateImmigrants(context, buildingId,
                            (uint8_t)space);
                        remaining -= (uint32_t)space;
                    } else {
                        MigrationCreateImmigrants(context, buildingId,
                            (uint8_t)remaining);
                        remaining = 0;
                    }
                }
            }
            index = (uint32_t)*context->houseIndex;
            count = (uint32_t)*context->houseCount;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    city = CurrentCity(context);
    dailyTotal = (uint32_t)city->immigratedToday + (uint32_t)requested - remaining;
    city->immigratedToday = (int32_t)dailyTotal;
    /* The original adds the updated daily total, not only this call's delta. */
    city->migrationNewcomers = (int32_t)((uint32_t)city->migrationNewcomers + dailyTotal);
    if (remaining && (uint32_t)requested == remaining) {
        city->refusedImmigrantsToday =
            (int32_t)((uint32_t)city->refusedImmigrantsToday + remaining);
    }
}

/* 0x00458B60 */
MigrationOutOfLine void PopulationManagerProcessEmigration(
    MigrationContext *context, int32_t requested)
{
    uint32_t remaining = (uint32_t)requested;
    MigrationCity *city;

    for (uint32_t level = 0; (int32_t)remaining > 0 &&
            level < MigrationEmigrationLevels; ++level) {
        uint32_t count = (uint32_t)*context->houseCount;
        uint32_t index = 0;
        *context->houseIndex = 0;
        if ((int32_t)count <= 0) {
            continue;
        }
        while ((int32_t)remaining > 0) {
            int32_t buildingId = context->houseIds[index++];
            const MigrationHouse *house = &context->buildings[buildingId];
            int32_t people;
            *context->houseIndex = (int32_t)index;
            people = house->housePopulation;
            if (people > 0 && house->subtype == (int32_t)level) {
                if (people >= MigrationGroupSize) {
                    people = MigrationGroupSize;
                }
                if ((int32_t)remaining > people) {
                    MigrationCreateEmigrants(context, buildingId, people);
                    remaining -= (uint32_t)people;
                } else {
                    MigrationCreateEmigrants(context, buildingId,
                        (int32_t)remaining);
                    remaining = 0;
                }
            }
            index = (uint32_t)*context->houseIndex;
            count = (uint32_t)*context->houseCount;
            if ((int32_t)index >= (int32_t)count) {
                break;
            }
        }
    }
    city = CurrentCity(context);
    city->emigratedToday =
        (int32_t)((uint32_t)city->emigratedToday + (uint32_t)requested - remaining);
}

/* 0x004E90F0: apply a census change and recount the city population. */
MigrationOutOfLine void CityPopulationChange(
    MigrationContext *context, int32_t playerId, int32_t change)
{
    MigrationCity *city = &context->cities[playerId];
    int32_t total = 0;

    city->populationLastChange = change;
    if (change < 0) {
        PopulationRemoveFromCensus(city->peopleAtAge, -change,
            context->randomPool, *context->randomPoolIndex);
    } else if (change > 0) {
        PopulationAddToCensus(city->peopleAtAge, change,
            context->randomPool, *context->randomPoolIndex);
    }
    city->population = 0;
    for (int32_t age = 0; age < CensusAgeCount; ++age) {
        total = (int32_t)((uint32_t)city->population + (uint32_t)(int32_t)city->peopleAtAge[age]);
        city->population = total;
    }
    if (city->highestPopulation < total) {
        city->highestPopulation = total;
    }
}

/* 0x00458D80 */
MigrationOutOfLine void MigrationCreateEmigrants(
    MigrationContext *context, int32_t buildingId, int32_t people)
{
    MigrationHouse *house = &context->buildings[buildingId];
    WalkerQueryRecord *walker;
    int32_t walkerId;

    CityPopulationChange(context, (int32_t)*context->currentPlayer, -people);
    if (people < house->housePopulation) {
        house->housePopulation = (int16_t)(house->housePopulation - (int16_t)people);
    } else {
        house->housePopulation = 0;
        HouseChangeToVacantLots(context->allocation, context->tiles, buildingId);
    }
    /* Cleanup can change the house coordinates and the current player. */
    walkerId = WalkerCreate(context->walkerCreate,
        (uint8_t)*context->currentPlayer, MigrationWalkerEmigrant,
        house->x, house->y, WalkerDirectionTop);
    walker = &context->walkerCreate->walkers[walkerId];
    walker->actionState = MigrationActionCreated;
    walker->waitTicks = 0;
    walker->displacedPeople = (uint8_t)people;
}

/* 0x00459070: houses with negative room push the excess out as displaced people. */
void PopulationManagerHandleHouseOverpopulation(MigrationContext *context)
{
    int32_t index = 0;

    *context->houseIndex = 0;
    if (*context->houseCount <= 0) {
        return;
    }
    do {
        MigrationHouse *house = &context->buildings[context->houseIds[index]];
        int16_t room = house->housePopulationRoom;
        *context->houseIndex = index + 1;
        if (room < 0) {
            CitySpawnDisplacedPopulation(context->displaced,
                (int32_t)*context->currentPlayer, house->x, house->y, -(int32_t)room);
            if (-(int32_t)room < (int32_t)house->housePopulation) {
                house->housePopulation = (int16_t)(house->housePopulation + room);
            } else {
                house->state = MigrationBuildingDeleted;
            }
        }
        index = *context->houseIndex;
    } while (*context->houseIndex < *context->houseCount);
}

/* 0x004E8F80: monthly migration percentage and batch sizes from sentiment. */
MigrationOutOfLine void PopulationManagerUpdateMigration(
    MigrationContext *context, int32_t playerId)
{
    enum {
        PopulationLimit = 200000,
        SoldierLimit = 3,
        MinimumEmigrationPopulation = 101,
        BaseBatchSize = 12,
        OppositeDirectionDelay = 2
    };
    MigrationCity *city = &context->cities[playerId];
    const int32_t previous = city->migrationPercentage;
    const int32_t sentiment = city->sentiment;
    const MigrationCity *current;
    int32_t percentage;
    uint32_t soldiers;

    if (sentiment >= 71) {
        percentage = 100;
    } else if (sentiment >= 61) {
        percentage = 75;
    } else if (sentiment >= 50) {
        percentage = 50;
    } else if (sentiment >= 41) {
        percentage = 0;
    } else if (sentiment >= 31) {
        percentage = -10;
    } else {
        percentage = sentiment >= 21 ? -25 : -50;
    }
    city->migrationPercentage = percentage;
    current = CurrentCity(context);
    city->emigrationAmountPerBatch = 0;
    city->immigrationAmountPerBatch = 0;

    if (current->population >= PopulationLimit) {
        city->migrationPercentage = 0;
        return;
    }
    soldiers = (uint32_t)current->kingdomSoldiers + (uint32_t)current->enemies;
    if ((int32_t)soldiers > SoldierLimit && city->migrationPercentage > 0) {
        city->migrationPercentage = 0;
        return;
    }
    percentage = city->migrationPercentage;
    if (percentage > 0) {
        if (city->immigrationDuration) {
            city->immigrationDuration =
                (int32_t)((uint32_t)city->immigrationDuration - 1u);
            return;
        }
        city->immigrationAmountPerBatch =
            AdjustByPercentage(BaseBatchSize, percentage);
        city->emigrationDuration = OppositeDirectionDelay;
    } else if (percentage < 0) {
        if (city->emigrationDuration) {
            city->emigrationDuration =
                (int32_t)((uint32_t)city->emigrationDuration - 1u);
            return;
        }
        if (city->population < MinimumEmigrationPopulation) {
            return;
        }
        city->emigrationAmountPerBatch = AdjustByPercentage(
            BaseBatchSize, (int32_t)(0u - (uint32_t)percentage));
        city->immigrationDuration = OppositeDirectionDelay;
    }
    if (previous != city->migrationPercentage) {
        HousingMigrationPostMessage(context->warnings, BuildingNone);
    }
}

/* Prefix views of the same native city bank used by existing clean owners. */
static HousePopulationPlayerMetrics *MetricsOf(MigrationCity *city)
{
    return (HousePopulationPlayerMetrics *)(void *)city;
}

static volatile PopulationLeafPlayer *LeafPlayers(MigrationContext *context)
{
    /* The leaf view starts 4 bytes before peopleAtAge in each city record. */
    return (volatile PopulationLeafPlayer *)(void *)((uint8_t *)context->cities +
        offsetof(MigrationCity, peopleAtAge) - 4);
}

_Static_assert(offsetof(PopulationLeafPlayer, peopleAtAge) == 4 &&
    sizeof(PopulationLeafPlayer) == sizeof(MigrationCity),
    "leaf player view shares the city stride");

/* 0x004E8650: age everybody one year, then remove deaths per decade. */
MigrationOutOfLine void PopulationManagerPopulationAgeing(MigrationContext *context)
{
    MigrationCity *city = CurrentCity(context);
    int32_t carry = city->peopleAtAge[99];

    for (int32_t age = 99; age > 0; --age) {
        city->peopleAtAge[age] = city->peopleAtAge[age - 1];
    }
    city->peopleAtAge[0] = 0;
    city->deathsThisYear = 0;
    for (int32_t decade = 9; decade >= 0; --decade) {
        int32_t amount;
        city = CurrentCity(context);
        amount = AdjustByPercentage(
            PopulationAgeGroup(city->peopleAtAge, decade),
            context->deathRates[city->health / 10][decade]);
        amount = HousePopulationRemove(
            (BuildingTypeRecord *)context->buildings, MetricsOf(city), amount + carry);
        PopulationRemoveFromDecade(LeafPlayers(context),
            (int32_t)*context->currentPlayer, decade, amount);
        carry = 0;
        city = CurrentCity(context);
        city->deathsThisYear = (int32_t)((uint32_t)city->deathsThisYear + (uint32_t)amount);
    }
}

/* 0x004E8720: add births per decade to the newborn age slot. */
MigrationOutOfLine void PopulationManagerPopulationBirths(MigrationContext *context)
{
    CurrentCity(context)->birthsThisYear = 0;
    for (int32_t group = 9; group >= 0; --group) {
        MigrationCity *city = CurrentCity(context);
        int32_t added = AdjustByPercentage(
            PopulationAgeGroup(city->peopleAtAge, group),
            context->birthRates[group]);
        added = HousePopulationAdd((BuildingTypeRecord *)context->buildings,
            context->houseModels, MetricsOf(city), added);
        city = CurrentCity(context);
        city->peopleAtAge[0] = (int16_t)(city->peopleAtAge[0] + (int16_t)added);
        city->birthsThisYear = (int32_t)((uint32_t)city->birthsThisYear + (uint32_t)added);
    }
}

/* 0x00458880: lower-class share, working-age people and workforce. */
MigrationOutOfLine void PopulationUpdateWorkforce(MigrationContext *context)
{
    enum { LowerClassLevels = 14, WorkingAgePercent = 60 };
    const int32_t count = *context->houseCount;
    int32_t lower = 0, upper = 0, value;
    MigrationCity *city;

    *context->houseIndex = 0;
    if (count > 0) {
        *context->houseIndex = count;
        for (int32_t index = 0; index < count; ++index) {
            const MigrationHouse *house = &context->buildings[context->houseIds[index]];
            if (house->housePopulation > 0) {
                if (house->subtype < LowerClassLevels) {
                    lower += house->housePopulation;
                } else {
                    upper += house->housePopulation;
                }
            }
        }
    }
    value = ScaleValueToPercent(lower, upper + lower).value;
    city = CurrentCity(context);
    city->lowerClassPercentage = value;
    value = PopulationWorkingAge(city->peopleAtAge);
    city->workingAgePopulation = value;
    value = AdjustByPercentage(value, WorkingAgePercent);
    city->workingAgePopulation = value;
    city->workforce = AdjustByPercentage(value, city->lowerClassPercentage);
}

/* Batches under four people accumulate until they reach a full group. */
static void RunBatch(MigrationContext *context, int32_t *queue, int32_t amount,
    void (*allocate)(MigrationContext *, int32_t))
{
    enum { MinimumBatch = 4 };
    if (amount <= 0) {
        return;
    }
    if (amount >= MinimumBatch) {
        allocate(context, amount);
        return;
    }
    amount += *queue;
    if (amount < MinimumBatch) {
        *queue = amount;
        return;
    }
    allocate(context, amount);
    *queue = 0;
}

/* 0x00458540: monthly migration tick, yearly aging and population milestones. */
void PopulationManagerMonthlyUpdate(MigrationContext *context)
{
    static const int32_t milestones[9] = {
        500, 1000, 2000, 3000, 5000, 10000, 15000, 20000, 25000 };
    MigrationCity *city;

    PopulationManagerUpdateMigration(context, (int32_t)*context->currentPlayer);
    city = CurrentCity(context);
    city->immigratedToday = 0;
    city->emigratedToday = 0;
    city->refusedImmigrantsToday = 0;
    RunBatch(context, &city->immigrationQueue, city->immigrationAmountPerBatch,
        PopulationManagerProcessImmigration);
    city = CurrentCity(context);
    RunBatch(context, &city->emigrationQueue, city->emigrationAmountPerBatch,
        PopulationManagerProcessEmigration);
    city = CurrentCity(context);
    city->immigrationAmountPerBatch = 0;
    city->emigrationAmountPerBatch = 0;
    if (city->yearlyUpdateRequested != 0) {
        PopulationManagerPopulationAgeing(context);
        PopulationManagerPopulationBirths(context);
        PopulationRebuildYearlyTotals(context->cities,
            (int32_t)*context->currentPlayer);
    }
    PopulationUpdateWorkforce(context);
    for (int32_t index = 0; index < 9; ++index) {
        if (CurrentCity(context)->population >= milestones[index] &&
            context->populationMilestones[index] == 0) {
            *context->messages->ui->popup = 1;
            CityMessagePost(context->messages, MessagePopulationMilestone + index,
                0, 0, NULL, 0);
            context->populationMilestones[index] = 1;
        }
    }
}
