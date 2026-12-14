#pragma once

#include "building/TypeQueries.h"
#include "scenario/ScenarioInitCustom.h"

/* Native004E59C0 returns full EAX; the old void decompilation loses it. */
int32_t ObeliskFirstUnfinished(
    const BuildingTypeRecord *buildings,
    const ScenarioPlayerRuntime *players, const int32_t *currentPlayer);
