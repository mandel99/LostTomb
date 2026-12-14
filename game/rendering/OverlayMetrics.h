#pragma once

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "rendering/OverlayColumns.h"

#include <stdint.h>

typedef struct OverlayMetricContext {
    const uint8_t *soilFertility; /* 0x00A5D4CC */
    const int8_t *desirability; /* 0x00AC2D4C */
    const uint32_t *terrain; /* 0x00AF598C */
    uint32_t terrainBuildingFlag;
    int32_t oracleTotal; /* 0x00705C78 */
    const int32_t *activeBuildingCounts; /* 0x0070573C */
} OverlayMetricContext;

int32_t OverlayFertilityHeight(
    const OverlayMetricContext *context, int32_t gridOffset);
int32_t OverlayDesirabilityHeight(
    const OverlayMetricContext *context, int32_t gridOffset);
int32_t OverlayMalariaHeight(
    const OverlayBuilding *building);
int32_t OverlayDiseaseHeight(
    const OverlayBuilding *building);
int32_t OverlayCrimeHeight(const OverlayBuilding *building);
/* foodSupplyAvailable: native 0x00705854. */
int32_t OverlayFoodStockHeight(
    const BuildingTypeRecord *buildings,
    const HouseModel *houseModels, int32_t buildingId,
    int32_t foodSupplyAvailable);
int32_t OverlayLaborHeight(const OverlayBuilding *building);
int32_t OverlayFarmProgressPercent(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t maximumProgress);
int32_t OverlayReligionHeight(
    const OverlayMetricContext *context,
    const OverlayBuilding *building);
int32_t OverlayEntertainmentHeight(
    const OverlayBuilding *building, int32_t mapImage,
    int32_t *activeSpriteImage, const int32_t activeVenueCounts[9]);
int32_t OverlayDamageTerrainHeight(
    const int16_t *damageTerrain, int32_t gridOffset);
int32_t BuildingTypeOverlayTileIndex(
    const int32_t *overlayImageIds, int32_t buildingType);
