#pragma once

#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct MinimapNativeMetrics {
    BuildingTypeRecord *buildings; /* 0x007999D8 */
    const WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const uint8_t *mapEdge; /* 0x00B67D1C */
    const int32_t *mapImage; /* 0x00B7482C */
    int32_t *activeSpriteImage; /* 0x00D3B5C0 */
    const int32_t *currentMapCell; /* 0x0070E488 */
    const int32_t *viewOrientation; /* 0x00BCA2E0 */
    /* 0x004347B0 sums five active-building counters in two native runs. */
    const int32_t *activeTaxBuildingCounts; /* 0x00705A28, three */
    const int32_t *activeTaxBuildingCounts2; /* 0x00705894, two */
    const int16_t *stockValues799a2e; /* 0x00799A2E */
    const int16_t *houseStockValues799a2c; /* 0x00799A2C */
} MinimapNativeMetrics;

int32_t MinimapFireRiskHeight(
    const MinimapNativeMetrics *context, int32_t buildingId);
int32_t MinimapDamageRiskHeight(
    const MinimapNativeMetrics *context, int32_t buildingId);
int32_t MinimapTaxIncomeHeight(
    const MinimapNativeMetrics *context, int32_t buildingId);
bool MinimapStorageDeliveryMissing(
    MinimapNativeMetrics *context, int32_t buildingId);
int32_t MinimapResourceHeight(
    const MinimapNativeMetrics *context, int32_t buildingId,
    int32_t resource, int32_t slot);
