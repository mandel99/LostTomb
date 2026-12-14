#include "scenario/DefinitionCounts.h"

/* Complete C translation of Pharaoh.exe 0x00426B20. */
int32_t ScenarioAllowedBuildingCount(void)
{
    return 46;
}

/* Complete C translation of Pharaoh.exe 0x00426B30. */
int32_t MonumentDefinitionCount(void)
{
    return 38;
}

/* Complete C translation of Pharaoh.exe 0x004F4FF0. */
int32_t ScenarioGoalTextCount(const int16_t goalTextIds[3])
{
    int32_t index, count = 0;
    for (index = 0; index < 3; ++index)
        if (goalTextIds[index] != 0) ++count;
    return count;
}
