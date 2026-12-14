#pragma once
#include "scenario/PlayerRecord.h"
#include "monuments/BaseProgress.h"
#include "religion/GodEffects.h"
#include <stddef.h>
#include <stdint.h>
typedef struct GoalDefinitionLive {
    uint8_t prefix[12];
    int16_t weight;
    uint8_t suffix[2];
} GoalDefinitionLive;
_Static_assert(sizeof(GoalDefinitionLive)==16 && offsetof(GoalDefinitionLive,weight)==12,"goal definition layout");
typedef struct MonumentGoalScoreLiveState {
    const int16_t *goalTextIds; /* 0x00784DE0, 3 */
    const int32_t *resourceGoals; /* 0x00784DE8, 36 */
    const int32_t *resourceDelivered; /* 0x00784E78, 36 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const GoalDefinitionLive *definitions; /* 0x005D19C8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    PyramidSummaryContext *pyramid;
    GodEffectContext *pyramidCompletion;
    ComplexProgressContext *complex;
    BaseMonumentProgress *library,*caesareum,*lighthouse;
    BaseMonumentProgress *smallTomb,*mediumTomb,*largeTomb,*grandTomb;
    /* Native FSQRT at 004F7D02. For exact replay, bind an extended x87
       sqrt operation with the inherited control word. */
    long double (*sqrtExtended)(long double value);
} MonumentGoalScoreLiveState;
long double MonumentGoalScoreLive(const MonumentGoalScoreLiveState *c,
    uint8_t maximumScore); /* 004F78A0 */
