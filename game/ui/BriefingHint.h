#pragma once
#include "runtime/TextLoading.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct BriefingHintContext {
    const int32_t *scenarioMode; /* 0x00E38EBC */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int8_t *missionId; /* 0x00E38EA8 */
    const uint8_t *tutorialFlags; /* 0x007027B8, at least 14 bytes */
    const int32_t *activeBuildings; /* 0x0070573C, 237 signed DWORD counts */
    const ScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *monumentGoal; /* 0x00784C2C */
    TextSelection *selection;
} BriefingHintContext;

/* Native004E2530: only AL is defined. A false result preserves selection. */
uint8_t BriefingSelectTutorialHint(const BriefingHintContext *c);
