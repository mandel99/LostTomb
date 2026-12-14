#pragma once
#include "ui/WindowDrawOperations.h"
typedef struct ScenarioGoalsLive {
    const WindowDrawOperations *draw;
    const volatile int32_t *originX,*originY,*focus,*normalFont,*titleFont; /* 0x00E38DA8, 0x00E38DA4, 0x007056C8, 0x00F56F8C, 0x00F56FB4 */
    const volatile int16_t *scenarioMode; /* 0x00784B60 */
    const volatile uint8_t *goalPhase; /* 0x00784CBE */
    const volatile int32_t *goalCount,*goalType; /* 0x00784C34, 0x00784C38 */
    const volatile uint8_t *goalFlags; /* 0x00784C3C, four bytes */
    const volatile int32_t *goalPopulation,*goalProsperity,*goalRating; /* 0x00784C24, 0x00784C28, 0x00784C30 */
    const volatile int32_t *survivalGoalEnabled,*survivalYears,*deadlineGoalEnabled,*deadlineYears,*populationGoalEnabled,*populationGoal; /* 0x00784C48, 0x00784C4C, 0x00784C50, 0x00784C54, 0x00784C58, 0x00784C5C */
    const volatile int16_t *startYear; /* 0x007848D8 */
    volatile int32_t *textWidth; /* 0x00E20778 */
    const char *suffix; /* 0x0057C048 */
    void *user;
    void (*numberCentered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*year)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCCB0 */
    int32_t (*goalTextCount)(void *); /* 0x004F4FF0 */
} ScenarioGoalsLive;
void ScenarioGoalsDrawLive(const ScenarioGoalsLive *c); /* 00533470 */
