#pragma once

#include <stdint.h>

enum { CensusAcademyAgeEnd = 21 };
enum { CensusAgeCount = 100, PopulationHistoryCount = 2400 };

typedef struct PopulationHistory {
    int32_t values[PopulationHistoryCount];
    int32_t writeIndex;
    int32_t recordedCount;
} PopulationHistory;

/* Original addresses 0x004E94A0 and 0x004E94D0. */
int32_t PopulationCountSchoolAge(
    const int16_t peopleAtAge[CensusAcademyAgeEnd]);
int32_t PopulationCountAcademyAge(
    const int16_t peopleAtAge[CensusAcademyAgeEnd]);
void PopulationClearPlayer2Capacity(uint8_t playerInUse,
    int32_t *totalCapacity, int32_t *roomInHouses);
int32_t PopulationAgeGroup(
    const int16_t *peopleAtAge, int32_t group);
int32_t PopulationWorkingAge(const int16_t *peopleAtAge);
void PopulationRemoveFromCensus(
    int16_t peopleAtAge[CensusAgeCount], int32_t people,
    const uint32_t randomPool[CensusAgeCount],
    int32_t randomPoolIndex);
struct DisplacedPopulationContext;
/* Native 0x004E9250 (player, people); the census bank and the random pool
   come from the context's native cells. */
void CityPopulationRemoveHomeless(
    const struct DisplacedPopulationContext *context, int32_t player,
    int32_t people);
void PopulationAddToCensus(
    int16_t peopleAtAge[CensusAgeCount], int32_t people,
    const uint32_t randomPool[CensusAgeCount],
    int32_t randomPoolIndex);
void PopulationHistoryRecordMonth(
    PopulationHistory *history, int32_t population);
int32_t PopulationHistoryAtMonth(
    const PopulationHistory *history, int32_t monthsBack,
    int32_t offset);
void PopulationGraphScale(
    int32_t maximum, int32_t *scale, int32_t *rightShift);
