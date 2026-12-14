#pragma once

#include "events/EventQueries.h"

/* Native 004D40C0. The five default prices are resources 31..35. */
void SavedEventsUpgradeResources(const int16_t *count,
    ScenarioEvent *events, int32_t prices[5][2],
    const int32_t defaultPrices[5][2]);
