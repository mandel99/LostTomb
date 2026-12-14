#pragma once
#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include <stdint.h>
#include "scenario/PlayerRecord.h"
typedef struct SentimentUpdateLive {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    BuildingTypeRecord *buildings; /* 0x007999D8, 4000 records */
    const HouseModel *models; /* 0x0070CDCC */
    const int32_t *taxMood; /* 0x00EA1384, 11 DWORDs per tax setting */
    const int32_t *baseMood; /* 0x005D199C, low bytes */
    const int32_t *difficulty; /* 0x00E39080 */
    const int8_t *warningMode; /* 0x00E38EA8 */
    const int32_t *scenarioMode; /* 0x00E38EBC */
    void *user;
    int32_t (*wageBonus)(void *); /* 0x004C38F0 */
    int32_t (*housePopulation)(void *,int32_t); /* 0x00458F80 */
    void (*removeCensus)(void *,int32_t,int32_t); /* 0x004E9350 */
    int32_t (*housingMood)(void *); /* 0x004E8EC0 */
    void (*postWarning)(void *,int32_t,int32_t,int32_t); /* 0x004E2970 */
} SentimentUpdateLive;
void CitySentimentUpdateLive(const SentimentUpdateLive *); /* 004E8840 */
