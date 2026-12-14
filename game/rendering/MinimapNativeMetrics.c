#include "rendering/MinimapNativeMetrics.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "commerce/StorageQueries.h"

#include <string.h>
#include "map/OrientationIds.h"

static bool FarmFaceIsVisible(const MinimapNativeMetrics *context,
    int32_t buildingId)
{
    uint8_t expected;
    if (!BuildingIsFarm(context->buildings, buildingId)) return true;
    switch (*context->viewOrientation) {
    case OrientationTop: expected = 0x50; break;
    case OrientationRight: expected = 0x40; break;
    case OrientationBottom: expected = 0x42; break;
    case OrientationLeft: expected = 0x52; break;
    default: return true;
    }
    return context->mapEdge[*context->currentMapCell] == expected;
}

/* Complete C translation of Pharaoh.exe 0x00433C90. */
int32_t MinimapFireRiskHeight(
    const MinimapNativeMetrics *context, int32_t buildingId)
{
    const BuildingTypeRecord *building = &context->buildings[buildingId];
    if (building->buildingType == Firehouse || building->buildingType == BurningRuin ||
        !FarmFaceIsVisible(context, buildingId)) return 0;
    return building->fireRisk / 100;
}

/* Complete C translation of Pharaoh.exe 0x00433D50. */
int32_t MinimapDamageRiskHeight(
    const MinimapNativeMetrics *context, int32_t buildingId)
{
    const BuildingTypeRecord *building = &context->buildings[buildingId];
    *context->activeSpriteImage = context->mapImage[*context->currentMapCell];
    if (building->buildingType == ArchitectPost ||
        !FarmFaceIsVisible(context, buildingId)) return 0;
    return building->damageRisk / 100;
}

/* Complete C translation of Pharaoh.exe 0x004347B0. */
int32_t MinimapTaxIncomeHeight(
    const MinimapNativeMetrics *context, int32_t buildingId)
{
    const BuildingTypeRecord *building = &context->buildings[buildingId];
    uint32_t total = 0;
    if (building->houseSize == 0) return 0;
    for (int32_t index = 0; index < 3; ++index)
        total += (uint32_t)context->activeTaxBuildingCounts[index];
    for (int32_t index = 0; index < 2; ++index)
        total += (uint32_t)context->activeTaxBuildingCounts2[index];
    if (total == 0) return 0;
    return BuildingHouseTaxIncome(context->buildings, buildingId) / 25;
}

static bool DeliveryWalkerIsActive(const MinimapNativeMetrics *context,
    int32_t walkerId)
{
    const WalkerQueryRecord *walker;
    if (walkerId == 0) return false;
    walker = &context->walkers[walkerId];
    return walker->type == DeliveryMan && walker->actionState == CartPusherActionWaiting &&
        walker->reserved066[0] != 0;
}

static bool TypeUsesIdleDeliveryRule(int32_t type)
{
    switch (type) {
    case SenetHouse: case Mortuary: case ScribalSchool: case Library: case Shipwright: case Jeweler:
    case CarpentersGuild: case BricklayersGuild: case VillagePalaceUp: case TownPalaceUp: case CityPalace: case CattleRanch:
    case PapyrusMaker: case Brickworks: case ChariotMaker: case Zoo: case ArtisansGuild: case LampMaker:
    case PaintMaker:
        return true;
    default:
        return type >= 0x6e && type <= Potter;
    }
}

/* Complete C translation of Pharaoh.exe 0x00434820. */
bool MinimapStorageDeliveryMissing(
    MinimapNativeMetrics *context, int32_t buildingId)
{
    BuildingTypeRecord *building = &context->buildings[buildingId];
    bool setMissing = false;

    if (building->houseSize != 0) return false;
    if (building->buildingType == Well || building->buildingType == WaterSupply) {
        setMissing = building->farmWaterAccess == 0;
    } else if (BuildingIsFarm(context->buildings, buildingId) ||
        (building->buildingType >= StoneQuarry && building->buildingType <= ClayPit)) {
        setMissing = DeliveryWalkerIsActive(context, building->walkerId);
    } else if (TypeUsesIdleDeliveryRule(building->buildingType)) {
        setMissing = DeliveryWalkerIsActive(context, building->walkerId) ||
            building->loadsStoredRender <= 0; /* native +0x3C */
    }
    if (setMissing) building->nativeC3 = 1;
    return building->nativeC3 != 0;
}

static int32_t ResourceHeightFromAmount(int32_t amount)
{
    /* The EXE multiplies by the 0x39A3D70A single and by -9 at the process
     * x87 precision (control word 0x027F, 53 bits: binary64 rounding), and
     * 0x0056133C truncates to a QWORD whose low DWORD is used. */
    const double scaled = (double)amount * (double)0.0003125f * -9.0;
    const int32_t truncated = (int32_t)(uint32_t)(uint64_t)(int64_t)scaled;
    const int32_t level = (int32_t)(4u - (uint32_t)truncated);
    return level < 10 ? level : 9;
}

/* Complete C translation of Pharaoh.exe 0x00433AE0. The two raw stock views
 * retain the native index expression (building*0x84 + selector):
 * 0x84 int16 values are one 264-byte building record. */
int32_t MinimapResourceHeight(
    const MinimapNativeMetrics *context, int32_t buildingId,
    int32_t resource, int32_t slot)
{
    const BuildingTypeRecord *building = &context->buildings[buildingId];
    const uint32_t base = (uint32_t)buildingId * 0x84u;
    int32_t amount;

    switch (building->buildingType) {
    case Bazaar: case BazaarUp:
        amount = context->stockValues799a2e[base + (uint32_t)slot];
        break;
    case Granary: case GranaryUp:
        amount = context->stockValues799a2e[base + (uint32_t)resource];
        break;
    case StorageYard: case StorageYardUp:
        amount = StorageyardResourceAmount(
            context->buildings, buildingId, resource);
        break;
    case StorageRoom:
        amount = StorageyardResourceAmount(context->buildings,
            BuildingFollowLink(context->buildings, buildingId), resource);
        break;
    default:
        if (building->houseSize == 0) return 0;
        amount = context->houseStockValues799a2c[
            base + (uint32_t)slot] * 4;
        break;
    }
    return ResourceHeightFromAmount(amount);
}
