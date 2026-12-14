#include "religion/BuildingTypes.h"
#include "building/BuildingTypeIds.h"
#include "building/TypeQueries.h"
#include "core/CrtRandom.h"
#include "building/BuildingStateIds.h"
#include "commerce/ResourceIds.h"
#include "religion/GodIds.h"

enum {
    GodsWithTempleTypes = 10
};

/* Complete zero-callee C translation of Pharaoh.exe 0x004C45A0.
 * The native building-array global is an explicit input here. */
int32_t CityGodsCompareHouseLevels(
    const BuildingTypeRecord *buildings,
    const int32_t *firstBuildingId,
    const int32_t *secondBuildingId)
{
    const int32_t firstLevel = buildings[*firstBuildingId].subtype;
    const int32_t secondLevel = buildings[*secondBuildingId].subtype;
    if (firstLevel < secondLevel)
        return -1;
    return firstLevel > secondLevel;
}

static int32_t PtahBlessingCapacity(int32_t type)
{
    switch (type) {
    case SenetHouse: case ScribalSchool: return 300;
    case Mortuary: case Library: return 500;
    case VillagePalace: case TownPalace: case TaxCollector: case TaxCollectorUp:
    case Courthouse: case VillagePalaceUp: case TownPalaceUp: case CityPalace:
        return 100000;
    default:
        return 200;
    }
}

static int32_t PtahBlessingResource(int32_t subtype)
{
    static const int8_t resources[27] = {
        -1, Flax, -1, PlainStone, Wood, Clay, Limestone, Bricks, Weapons,
        Barley, Gems, Reeds, Papyrus, Straw, Chariots, Gold, Linen, Copper,
        Sandstone, -1, Henna, Meat, GameMeat, Oil, Pottery, Paint, Lamps
    };
    return subtype >= 1 && subtype <= 26 ? resources[subtype] : -1;
}

/* Complete two-callee C translation of Pharaoh.exe 0x004C3AC0. */
int32_t PtahMinorBlessing(
    BuildingTypeRecord *buildings,
    const int32_t *buildingCountTotal,
    const int32_t *buildingCountIndustryActive,
    CrtRandom *random,
    WorkshopInputState *workshopState)
{
    int32_t types[3] = { Shipwright, Weaver, Jeweler };
    static const int32_t industries[3] = { -1, Linen, LuxuryGoods };
    int32_t count = 0;

    for (int32_t index = 0; index < 3; ++index) {
        if (buildingCountTotal[types[index]] > 0 ||
            (industries[index] > 0 &&
             buildingCountIndustryActive[industries[index]] > 0)) {
            ++count;
        } else {
            types[index] = 0;
        }
    }
    if (count == 0) return 0;
    const int32_t choice =
        (int32_t)(CrtRandomNext(random) % (uint32_t)count);
    int32_t seen = 0;
    for (int32_t index = 0; index < 3; ++index) {
        const int32_t type = types[index];
        if (type == BuildingNone) continue;
        if (seen != choice) {
            ++seen;
            continue;
        }
        for (int32_t buildingId = 1;
             buildingId < BuildingRecordCount; ++buildingId) {
            BuildingTypeRecord *const building =
                &buildings[buildingId];
            if (building->state == BuildingStateInUse && building->buildingType == type) {
                int32_t amount =
                    PtahBlessingCapacity(type) - building->loadsStored;
                if (amount < 0) amount = 0;
                (void)BuildingWorkshopAddInput(
                    buildings, buildingId, amount,
                    PtahBlessingResource(building->subtype),
                    workshopState);
            }
        }
        return 1;
    }
    return 0;
}

int32_t ReligionBuildingTypeForGod(
    int32_t god, GodBuildingKind kind)
{
    static const int16_t temples[GodsWithTempleTypes] = {
        TempleOsiris, TempleRa, TemplePtah, TempleSeth, TempleBast, TempleGod5, TempleGod6, TempleGod7, TempleGod8, TempleGod9
    };
    static const int16_t complexes[GodsWithTempleTypes] = {
        TempleComplexOsiris, TempleComplexRa, TempleComplexPtah, TempleComplexSeth, TempleComplexBast, TempleComplexGod5, TempleComplexGod6, TempleComplexGod7, TempleComplexGod8, TempleComplexGod9
    };

    if (god < Osiris || god >= GodsWithTempleTypes) {
        return -1;
    }
    switch (kind) {
        case GodBuildingTemple:
            return temples[god];
        case GodBuildingTempleComplex:
            return complexes[god];
        case GodBuildingShrine:
            return ShrineOsiris + god;
        default:
            return -1;
    }
}

void CityGodsInit(GodState *state)
{
    int32_t god;
    for (god = Osiris; god < GodCount; ++god) {
        state->targetMood[god] = 50;
        state->mood[god] = 50;
        state->wrathBolts[god] = 0;
        state->happyBolts[god] = 0;
        state->extraState1[god] = 0;
        state->extraState2[god] = 0;
        state->extraState3[god] = 0;
        state->monthsSinceFestival[god] = 0;
    }
    state->raTradeBonusMonths = -1;
    state->raTradePenaltyMonths = -1;
    state->raTradeMinorPenaltyMonths = -1;
    state->raExportsBonusMonths = -1;
    state->raNoTradersMonths = -1;
    state->godsAngryMessageDelay = 0;
}

int32_t CityGodWithStatus(
    const int16_t statuses[5], int32_t status)
{
    int32_t god;
    for (god = Osiris; god < GodCount; ++god) {
        if (statuses[god] == status) return god;
    }
    return -1;
}

/* Complete full-EAX C translation of Pharaoh.exe 0x004E9F50. */
uint32_t CityGodsSelectAngriest(
    const int16_t active[5], const int8_t wrath[5], const int8_t mood[5],
    int32_t *selectedGod)
{
    int32_t god;
    int32_t selected = 0;
    int32_t best = 0;
    for (god = Osiris; god < GodCount; ++god) {
        if (active[god] != 0 && wrath[god] > best) {
            best = wrath[god];
            selected = god + 1;
        }
    }
    if (selected == 0) {
        best = 40;
        for (god = Osiris; god < GodCount; ++god) {
            if (active[god] != 0 && mood[god] < best) {
                best = mood[god];
                selected = god + 1;
            }
        }
    }
    *selectedGod = selected;
    return selected > 0 ? 1u : 0u;
}
