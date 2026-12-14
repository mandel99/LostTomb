#pragma once

#include <stdint.h>

int32_t ScenarioAllowedBuildingCount(void);
int32_t MonumentDefinitionCount(void);
/* The native counts the goal text WORDs at 0x00784DE0. */
int32_t ScenarioGoalTextCount(const int16_t goalTextIds[3]);
