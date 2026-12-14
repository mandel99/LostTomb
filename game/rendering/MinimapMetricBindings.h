#pragma once

#include "rendering/MinimapBuilding.h"
#include "rendering/MinimapNativeMetrics.h"
#include "rendering/OverlayMetrics.h"

typedef struct MinimapMetricBindings {
    MinimapNativeMetrics *native;
    const OverlayMetricContext *tileMetrics;
    const int16_t *damageTerrain;
    const HouseModel *houseModels; /* 0x0070CDCC */
    const int32_t *foodSupplyAvailable;
    /* Active buildings by kind 0x0070573C; the venues and temples count here. */
    const uint32_t *activeCounts;
    const int32_t *overlayTypeList;
    /* Required live native counters for service modes. */
    const int32_t *serviceEnabled[51][3];
} MinimapMetricBindings;

void MinimapBindNativeMetrics(
    MinimapBuilding *building, MinimapMetricBindings *bindings);
