#include "rendering/OverlayMetrics.h"
#include "building/BuildingTypeIds.h"

#include "core/PercentageScale.h"
#include "religion/BuildingTypes.h"
#include "building/BuildMenuIds.h"
#include "religion/GodIds.h"

int32_t OverlayFertilityHeight(
    const OverlayMetricContext *c, int32_t offset)
{
    uint8_t value = c->soilFertility[offset];
    if (value == 0u) return 0;
    if (value < 10u) return 1;
    if (value < 20u) return 2;
    if (value < 30u) return 3;
    if (value < 40u) return 4;
    if (value < 50u) return 5;
    if (value < 60u) return 6;
    if (value < 70u) return 7;
    if (value < 80u) return 8;
    return 9;
}

int32_t OverlayDesirabilityHeight(
    const OverlayMetricContext *c, int32_t offset)
{
    int8_t value = c->desirability[offset];
    if ((c->terrain[offset] & c->terrainBuildingFlag) == 0u && value == 0)
        return 0;
    if (value < -10) return 0;
    if (value < -5) return 1;
    if (value < 0) return 2;
    if (value == 0) return 3;
    if (value < 5) return 4;
    if (value < 10) return 5;
    if (value < 15) return 6;
    if (value < 20) return 7;
    return value > 24 ? 9 : 8;
}

int32_t OverlayMalariaHeight(const OverlayBuilding *b)
{ return b->houseSize == 0u ? 0 : b->malariaRisk / 100; }

int32_t OverlayDiseaseHeight(const OverlayBuilding *b)
{ return b->houseSize == 0u ? 0 : b->plagueRisk / 100; }

/* Complete C translation of Pharaoh.exe 0x00433E80. */
int32_t OverlayCrimeHeight(const OverlayBuilding *b)
{
    if (b->type == PoliceStation || b->type == Courthouse || b->type == BurningRuin) return 0;
    if (b->houseSize == 0u) return 0;
    return b->crimeRisk / 100;
}

/* Complete typed translation of Pharaoh.exe 0x004342C0. */
int32_t OverlayFoodStockHeight(
    const BuildingTypeRecord *buildings,
    const HouseModel *houseModels, int32_t buildingId,
    int32_t foodSupplyAvailable)
{
    const BuildingTypeRecord *const b = &buildings[buildingId];
    int32_t population = 0;
    int32_t stored = 0;
    int32_t percentage;
    int32_t index;

    if (b->buildingType == Bazaar || b->buildingType == BazaarUp ||
        b->buildingType == FishingWharf || b->buildingType == Granary ||
        b->buildingType == GranaryUp || b->houseSize == 0u ||
        foodSupplyAvailable == 0) {
        return 0;
    }
    if (houseModels[b->subtype].foodTypes != 0) {
        population = b->housePopulation;
    }
    for (index = 0; index < 8; ++index) {
        stored += b->houseFood54[index];
    }
    if (population == 0) {
        return 0;
    }
    percentage = ScaleValueToPercent(stored, population).value;
    if (percentage > 200) {
        return 0;
    }
    if (percentage >= 100) {
        return 1;
    }
    return percentage <= 0 ? 10 : 5;
}

int32_t OverlayLaborHeight(const OverlayBuilding *b)
{
    if (b->houseSize != 0u) return 0;
    /* Native 0x00434A2B sign-extends the 16-bit building field at +0x18. */
    return ScaleValueToPercent((int16_t)b->housesCovered,
        300).value / 10;
}

/* Complete typed translation of Pharaoh.exe 0x004883D0 (stdcall, one
 * argument). The native scales the farm's signed WORD +0x54 against the
 * maximum farm progress DWORD 0x00BCA34C, passed here as maximumProgress. */
int32_t OverlayFarmProgressPercent(
    const BuildingTypeRecord *buildings, int32_t buildingId,
    int32_t maximumProgress)
{
    return ScaleValueToPercent(
        buildings[buildingId].farmProgress, maximumProgress).value;
}

/* Complete C translation of Pharaoh.exe 0x00434400. */
int32_t OverlayReligionHeight(const OverlayMetricContext *c,
    const OverlayBuilding *b)
{
    int32_t god, kind, count = 0;
    switch (b->type) {
    case Oracle: case SubmenuShrines: case TempleOsiris: case TempleRa: case TemplePtah: case TempleSeth: case TempleBast: case TempleComplexOsiris:
    case TempleComplexRa: case TempleComplexPtah: case TempleComplexSeth: case TempleComplexBast: case Sphinx:
        return 0;
    default:
        break;
    }
    if (b->houseSize == 0u) return 0;
    for (god = Osiris; god < GodCount; ++god) for (kind = 0; kind < 3; ++kind)
        count += c->activeBuildingCounts[ReligionBuildingTypeForGod(
            god, (GodBuildingKind)kind)];
    if (c->oracleTotal + count == 0) return 0;
    /* Native 0x004344DE sign-extends the god count byte at +0x83. */
    return ((int8_t)b->numGods * 17) / 10;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00433ED0.
   The explicit arguments replace its map-image global, active-image global,
   and nine city venue counters without changing their native widths. */
int32_t OverlayEntertainmentHeight(
    const OverlayBuilding *b, int32_t mapImage,
    int32_t *activeSpriteImage, const int32_t activeVenueCounts[9])
{
    uint32_t total;

    *activeSpriteImage = mapImage;
    if ((b->type >= Bandstand && b->type <= BullfightSchool) || b->type == Zoo) return 0;
    if (b->houseSize == 0u) return 0;

    total = (uint32_t)activeVenueCounts[0];
    for (int32_t index = 1; index < 9; ++index) {
        total += (uint32_t)activeVenueCounts[index];
    }
    if (total == 0u) return 0;
    return 10 - b->entertainment / 10;
}

/* Complete C translation of Pharaoh.exe 0x00433D30. */
int32_t OverlayDamageTerrainHeight(
    const int16_t *damageTerrain, int32_t gridOffset)
{
    return damageTerrain[gridOffset] / 100;
}

/* Complete C translation of Pharaoh.exe 0x0043E770. */
int32_t BuildingTypeOverlayTileIndex(
    const int32_t *overlayImageIds, int32_t buildingType)
{
    if (buildingType >= 0 && buildingType < BuildingTypeCount &&
        overlayImageIds[buildingType] > 0) {
        return overlayImageIds[buildingType] - 1;
    }
    return -1;
}
