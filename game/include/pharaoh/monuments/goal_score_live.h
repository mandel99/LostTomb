#ifndef PHARAOH_MONUMENT_GOAL_SCORE_LIVE_H
#define PHARAOH_MONUMENT_GOAL_SCORE_LIVE_H
#include "pharaoh/monuments/base_progress.h"
#include "pharaoh/religion/god_effects.h"
#include <stddef.h>
#include <stdint.h>
typedef struct PharaohGoalDefinitionLive {
    uint8_t prefix[12];
    int16_t weight;
    uint8_t suffix[2];
} PharaohGoalDefinitionLive;
typedef struct PharaohPlayerGoalSlotsLive {
    int32_t definitions[3], buildings[3];
    uint8_t reserved[0x49d8-24];
} PharaohPlayerGoalSlotsLive;
typedef struct PharaohPlayerGoalPopulationLive {
    int16_t value;
    uint8_t reserved[0x49d8-2];
} PharaohPlayerGoalPopulationLive;
_Static_assert(sizeof(PharaohGoalDefinitionLive)==16 && offsetof(PharaohGoalDefinitionLive,weight)==12,"goal definition layout");
_Static_assert(sizeof(PharaohPlayerGoalSlotsLive)==0x49d8 && offsetof(PharaohPlayerGoalSlotsLive,buildings)==12,"goal slots stride");
_Static_assert(sizeof(PharaohPlayerGoalPopulationLive)==0x49d8,"player population stride");
typedef struct PharaohMonumentGoalScoreLive {
    const int16_t *goal_text_ids; /* 0x00784DE0, 3 */
    const int32_t *resource_goals; /* 0x00784DE8, 36 */
    const int32_t *resource_delivered; /* 0x00784E78, 36 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const PharaohPlayerGoalSlotsLive *slots; /* 0x00EA5FA0, stride 49D8 */
    const PharaohPlayerGoalPopulationLive *population; /* 0x00EA5BAA, stride 49D8 */
    const PharaohGoalDefinitionLive *definitions; /* 0x005D19C8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohPyramidSummaryContext *pyramid;
    PharaohGodEffectContext *pyramid_completion;
    PharaohComplexProgressContext *complex;
    PharaohBaseMonumentProgress *library,*caesareum,*lighthouse;
    PharaohBaseMonumentProgress *small_tomb,*medium_tomb,*large_tomb,*grand_tomb;
    /* Native FSQRT at 004F7D02. For exact replay, bind an extended x87
       sqrt operation with the inherited control word. */
    long double (*sqrt_extended)(long double value);
} PharaohMonumentGoalScoreLive;
long double pharaoh_monument_goal_score_live(const PharaohMonumentGoalScoreLive *c,
    uint8_t maximum_score); /* 004F78A0 */
#endif
