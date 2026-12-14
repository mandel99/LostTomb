#include "population/AgeCounts.h"
#include "population/Displaced.h"
#include "scenario/PlayerRecord.h"

enum { CensusSchoolAgeEnd = 14 };

int32_t PopulationCountSchoolAge(
    const int16_t peopleAtAge[CensusAcademyAgeEnd])
{
    int32_t age;
    int32_t count = 0;

    for (age = 0; age < CensusSchoolAgeEnd; ++age) {
        count += peopleAtAge[age];
    }
    return count;
}

int32_t PopulationCountAcademyAge(
    const int16_t peopleAtAge[CensusAcademyAgeEnd])
{
    int32_t age;
    int32_t count = 0;

    for (age = CensusSchoolAgeEnd;
         age < CensusAcademyAgeEnd;
         ++age) {
        count += peopleAtAge[age];
    }
    return count;
}

/* Complete C translation of Pharaoh.exe 0x004E8610. */
void PopulationClearPlayer2Capacity(uint8_t playerInUse,
    int32_t *totalCapacity, int32_t *roomInHouses)
{
    if (playerInUse != 0u) {
        *totalCapacity = 0;
        *roomInHouses = 0;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E92C0. */
int32_t PopulationAgeGroup(
    const int16_t *peopleAtAge, int32_t group)
{
    int32_t age, count = 0;
    peopleAtAge += group * 10;
    for (age = 0; age < 10; ++age) count += peopleAtAge[age];
    return count;
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E9460. */
int32_t PopulationWorkingAge(const int16_t *peopleAtAge)
{
    return PopulationAgeGroup(peopleAtAge, 2) +
        PopulationAgeGroup(peopleAtAge, 3) +
        PopulationAgeGroup(peopleAtAge, 4);
}

/* Complete C translation of Pharaoh.exe 0x004E9350. */
void PopulationRemoveFromCensus(
    int16_t peopleAtAge[CensusAgeCount], int32_t people,
    const uint32_t randomPool[CensusAgeCount],
    int32_t randomPoolIndex)
{
    int32_t cursor = randomPoolIndex;
    int32_t misses = 0;
    uint32_t remaining = (uint32_t)people;
    while (remaining != 0u && misses < CensusAgeCount) {
        const int32_t age = (int32_t)(randomPool[cursor] & 0x3fu);
        if (peopleAtAge[age] > 0) {
            --peopleAtAge[age];
            --remaining;
            misses = 0;
        } else {
            ++misses;
        }
        if (++cursor >= CensusAgeCount) cursor = 0;
    }
    cursor = 10;
    misses = 0;
    while (remaining != 0u && misses < CensusAgeCount) {
        if (peopleAtAge[cursor] > 0) {
            --peopleAtAge[cursor];
            --remaining;
            misses = 0;
        } else {
            ++misses;
        }
        if (++cursor >= CensusAgeCount) cursor = 0;
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x004E9250. */
void CityPopulationRemoveHomeless(
    const DisplacedPopulationContext *context, int32_t player,
    int32_t people)
{
    CityRecord *const city = &context->cities[player];
    int32_t age;
    city->displacedPopulation = (int32_t)(
        (uint32_t)city->displacedPopulation + (uint32_t)people);
    PopulationRemoveFromCensus(city->peopleAtAge, people,
        context->randomPool, *context->randomPoolIndex);
    city->population = 0;
    for (age = 0; age < CensusAgeCount; ++age) {
        city->population = (int32_t)((uint32_t)city->population +
            (uint32_t)(int32_t)city->peopleAtAge[age]);
    }
    if (city->highestPopulation < city->population)
        city->highestPopulation = city->population;
}

/* Complete C translation of Pharaoh.exe 0x004E9400. */
void PopulationAddToCensus(
    int16_t peopleAtAge[CensusAgeCount], int32_t people,
    const uint32_t randomPool[CensusAgeCount],
    int32_t randomPoolIndex)
{
    int32_t cursor = randomPoolIndex;
    int32_t alternate = 0;
    uint32_t remaining = (uint32_t)people;
    while (remaining != 0u) {
        uint32_t age = randomPool[cursor] & 0x3fu;
        if (age > 50u) age -= 30u;
        else if (age < 10u && alternate != 0) age += 20u;
        peopleAtAge[age] =
            (int16_t)((uint16_t)peopleAtAge[age] + 1u);
        if (++cursor >= CensusAgeCount) cursor = 0;
        alternate = !alternate;
        --remaining;
    }
}

/* Complete C translation of Pharaoh.exe 0x004E9700. */
void PopulationHistoryRecordMonth(
    PopulationHistory *history, int32_t population)
{
    history->values[history->writeIndex] = population;
    if (++history->writeIndex >= PopulationHistoryCount)
        history->writeIndex = 0;
    history->recordedCount =
        (int32_t)((uint32_t)history->recordedCount + 1u);
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004E9760. */
int32_t PopulationHistoryAtMonth(
    const PopulationHistory *history, int32_t monthsBack,
    int32_t offset)
{
    int32_t index;
    if (monthsBack < history->recordedCount) {
        index = history->writeIndex - monthsBack;
        if (index < 0) index += PopulationHistoryCount;
    } else {
        index = 0;
    }
    index += offset;
    if (index >= PopulationHistoryCount)
        index -= PopulationHistoryCount;
    return history->values[index];
}

/* Complete C translation of Pharaoh.exe 0x00527AD0. */
void PopulationGraphScale(
    int32_t maximum, int32_t *scale, int32_t *rightShift)
{
    static const int32_t scales[10] = {
        100, 200, 400, 800, 1600, 3200, 6400, 12800, 25600, 51200
    };
    static const int32_t limits[9] = {
        101, 201, 401, 801, 1601, 3201, 6401, 12801, 25601
    };
    int32_t index = 0;
    while (index < 9 && maximum >= limits[index]) ++index;
    *scale = scales[index];
    *rightShift = index - 1;
}
