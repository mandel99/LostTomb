#include "scenario/AllowedBuildings.h"
#include "ui/BuildMenu.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "scenario/DefinitionCounts.h"
#include "building/BuildMenuIds.h"
#include "religion/GodIds.h"

static uint8_t TutorialOk(const BuildMenuContext *c)
{
    return MissionIsUnlocked(c->settings->missionId,
        c->finalMissionId, c->tutorialFlags[13]);
}

static uint32_t CanImport(const BuildMenuContext *c, int32_t resource)
{
    const CityRecord *p =
        &c->supply->players[*c->supply->currentPlayer];
    return EmpireCanImportResourcePotentially(c->supply->cities,
        c->supply->routeLimits, resource, p->raTradeBonusMonths,
        p->raTradePenaltyMonths, p->raTradeMinorPenaltyMonths);
}

enum { TutorialCount = 26 };

enum BuildingMenuPlayerRankLimit {
    BuildingMenuLowerRankMinimum = 0,
    BuildingMenuLowerRankMaximum = 5,
    BuildingMenuMiddleRankMinimum = 6,
    BuildingMenuMiddleRankMaximum = 7,
    BuildingMenuUpperRankMinimum = 8,
    BuildingMenuUpperRankMaximum = 10,
};

static bool ScenarioAllows(BuildMenuContext *c, int32_t slot)
{
    return c->allowedBuildings[slot] != 0;
}

static bool PlayerRankIsBetween(BuildMenuContext *c, int32_t minimum, int32_t maximum)
{
    const int32_t rank = c->supply->players[*c->supply->currentPlayer].initialRank;
    return rank >= minimum && rank <= maximum;
}

static bool EmpireCanProduceAny(BuildMenuContext *c, const int32_t *resources, int32_t count)
{
    int32_t index;

    for (index = 0; index < count; ++index) {
        if (EmpireCanProduceResource(c->supply, resources[index]) != 0) {
            return true;
        }
    }
    return false;
}

static bool BuildingMenuBasicAvailability(BuildMenuContext *c, int32_t type)
{
    if (type >= HouseCrudeHut && type <= HousePalatialEstate) {
        return true;
    }

    switch (type) {
    case ClearLand:
    case Road:
    case ArchitectPost:
    case Firehouse:
    case PoliceStation:
    case Well:
    case SubmenuReserved137:
        return true;
    case WaterSupply:
        return ScenarioAllows(c, AllowedWaterSupply);
    case HuntingLodge:
        return EmpireCanProduceResource(c->supply, GameMeat) != 0;
    case Granary:
        return ScenarioAllows(c, AllowedGranary);
    case ScribalSchool:
        return ScenarioAllows(c, AllowedScribalSchool);
    case Library:
        return ScenarioAllows(c, AllowedLibrary);
    case Physician:
        return ScenarioAllows(c, AllowedPhysician);
    case Apothecary:
        return ScenarioAllows(c, AllowedApothecary);
    case Mortuary:
        return ScenarioAllows(c, AllowedMortuary);
    case Courthouse:
        return ScenarioAllows(c, AllowedCourthouse);
    case FerryLanding:
        return ScenarioAllows(c, AllowedFerryLanding);
    case GoldMine:
        return ScenarioAllows(c, AllowedGoldMine);
    case Booth:
    case JugglerSchool:
        return ScenarioAllows(c, AllowedBoothAndJugglerSchool);
    case FestivalSquare:
        return ScenarioAllows(c, AllowedFestivalSquare);
    case FigFarm:
        return EmpireCanProduceResource(c->supply, Figs) != 0;
    case FlaxFarm:
        return EmpireCanProduceResource(c->supply, Flax) != 0;
    case HennaFarm:
        return EmpireCanProduceResource(c->supply, Henna) != 0;
    case BarleyFarm:
        return EmpireCanProduceResource(c->supply, Barley) != 0;
    case ClayPit:
        return EmpireCanProduceResource(c->supply, Clay) != 0;
    case Potter:
        return EmpireCanProduceResourcePotentially(c->supply, Clay) != 0;
    case Gardens:
        return ScenarioAllows(c, AllowedGardens);
    case Brewery:
        return EmpireCanProduceResourcePotentially(c->supply, Beer) != 0;
    case Roadblock:
        return ScenarioAllows(c, AllowedRoadblock);
    case SmallBridge:
        return ScenarioAllows(c, AllowedSmallBridge);
    case TaxCollector:
        return ScenarioAllows(c, AllowedTaxCollector);
    case PapyrusMaker:
        return EmpireCanProduceResourcePotentially(c->supply, Reeds) != 0;
    case LampMaker:
        return EmpireCanProduceResourcePotentially(c->supply, Oil) != 0 &&
               EmpireCanProduceResourcePotentially(c->supply, Pottery) != 0;
    case PaintMaker:
        return EmpireCanProduceResourcePotentially(c->supply, Henna) != 0;
    case ReedGatherer:
        return EmpireCanProduceResource(c->supply, Reeds) != 0;
    case Bazaar:
        return ScenarioAllows(c, AllowedBazaar);
    case StorageYard:
        return ScenarioAllows(c, AllowedStorageYard);
    case WorkCamp:
        return ScenarioAllows(c, AllowedWorkCamp);
    case Weaver:
        return EmpireCanProduceResourcePotentially(c->supply, Flax) != 0;
    case TempleOsiris:
    case ShrineOsiris:
        return c->godStatus[0] != GodStatusUnknown;
    case TempleBast:
    case ShrineBast:
        return c->godStatus[4] != GodStatusUnknown;
    case CarpentersGuild:
        return EmpireCanProduceResourcePotentially(c->supply, Wood) != 0;
    case BricklayersGuild:
        return EmpireCanProduceResource(c->supply, Bricks) != 0 ||
               EmpireCanProduceResourcePotentially(c->supply, Bricks) != 0;
    case Shipwright:
        return ScenarioAllows(c, AllowedShipyardIndustry) ||
               ScenarioAllows(c, AllowedWarshipWharf) ||
               ScenarioAllows(c, AllowedTransportWharf);
    case Dentist:
        return ScenarioAllows(c, AllowedDentist);
    case VillagePalaceUp:
        return ScenarioAllows(c, AllowedPalaces) &&
               PlayerRankIsBetween(c, BuildingMenuLowerRankMinimum, BuildingMenuLowerRankMaximum);
    default:
        return false;
    }
}

static bool BuildingMenuAggregateAvailability(BuildMenuContext *c, int32_t type, bool tutorialOk)
{
    static const int32_t farmResources[] = {
        Barley, Grain, Lettuce, Chickpeas,
        Flax, Pomegranates, Figs, Henna,
    };
    static const int32_t rawMaterialResources[] = {
        Reeds, Clay, Wood, PlainStone,
        Limestone, Sandstone, Copper, Gems,
    };

    if (tutorialOk && type == SubmenuGuilds) {
        return MonumentGuildIsRequired(c->monuments, StonemasonsGuild) != 0 ||
               MonumentGuildIsRequired(c->monuments, BricklayersGuild) != 0 ||
               MonumentGuildIsRequired(c->monuments, CarpentersGuild) != 0;
    }

    switch (type) {
    case SubmenuFarms:
        return EmpireCanProduceAny(c, farmResources, (int32_t)(sizeof(farmResources) / sizeof(farmResources[0])));
    case SubmenuRawMaterials:
        return EmpireCanProduceAny(c, rawMaterialResources,
                                   (int32_t)(sizeof(rawMaterialResources) / sizeof(rawMaterialResources[0]))) ||
               ScenarioAllows(c, AllowedGoldMine);
    case TempleComplexOsiris:
    case TempleComplexRa:
    case TempleComplexPtah:
    case TempleComplexSeth:
    case TempleComplexBast:
        return c->complexesAllowed[type - TempleComplexOsiris] != 0;
    case SubmenuTempleComplexes:
        return c->complexesAllowed[0] != 0 ||
               c->complexesAllowed[1] != 0 ||
               c->complexesAllowed[2] != 0 ||
               c->complexesAllowed[3] != 0 ||
               c->complexesAllowed[4] != 0;
    case TempleRa:
    case TemplePtah:
    case TempleSeth:
        return c->godStatus[type - TempleOsiris] != GodStatusUnknown;
    case SubmenuTemples:
    case SubmenuShrines:
        return c->godStatus[0] != GodStatusUnknown || c->godStatus[1] != GodStatusUnknown ||
               c->godStatus[2] != GodStatusUnknown || c->godStatus[3] != GodStatusUnknown ||
               c->godStatus[4] != GodStatusUnknown;
    case ShrineRa:
    case ShrinePtah:
    case ShrineSeth:
        return c->godStatus[type - ShrineOsiris] != GodStatusUnknown;
    case SmallStatue:
    case MediumStatue:
    case LargeStatue:
        return ScenarioAllows(c, AllowedStatues);
    case SubmenuBeautification:
        return ScenarioAllows(c, AllowedGardens) ||
               ScenarioAllows(c, AllowedPlaza) ||
               ScenarioAllows(c, AllowedStatues);
    case Plaza:
        return ScenarioAllows(c, AllowedPlaza);
    case WaterCrossings:
        return ScenarioAllows(c, AllowedSmallBridge) ||
               ScenarioAllows(c, AllowedFerryLanding);
    default:
        return false;
    }
}

static bool BuildingMenuBrickworksAvailable(BuildMenuContext *c)
{
    if (*c->isCustomScenario == 0 && c->settings->missionId < 7) {
        return false;
    }

    return (((EmpireCanProduceResource(c->supply, Clay) != 0 ||
              EmpireCanProduceResourcePotentially(c->supply, Clay) != 0) &&
             EmpireCanProduceResource(c->supply, Grain) != 0) ||
            ((EmpireCanProduceResource(c->supply, Clay) != 0 ||
              EmpireCanProduceResourcePotentially(c->supply, Clay) != 0) &&
             CanImport(c, Straw) != 0) ||
            (EmpireCanProduceResource(c->supply, Grain) != 0 &&
             CanImport(c, Clay) != 0) ||
            (CanImport(c, Straw) != 0 &&
             CanImport(c, Clay) != 0));
}

static bool BuildingMenuSpecificAvailability(BuildMenuContext *c, int32_t type, bool current)
{
    switch (type) {
    case GrainFarm:
        return EmpireCanProduceResource(c->supply, Grain) != 0;
    case CattleRanch:
        return EmpireCanProduceResource(c->supply, Meat) != 0;
    case IrrigationDitch:
        return ScenarioAllows(c, AllowedIrrigationDitch);
    case TownPalaceUp:
        return ScenarioAllows(c, AllowedPalaces) &&
               PlayerRankIsBetween(c, BuildingMenuMiddleRankMinimum, BuildingMenuMiddleRankMaximum);
    case CityPalace:
        return ScenarioAllows(c, AllowedPalaces) &&
               PlayerRankIsBetween(c, BuildingMenuUpperRankMinimum, BuildingMenuUpperRankMaximum);
    case PersonalMansion:
        return ScenarioAllows(c, AllowedMansions) &&
               PlayerRankIsBetween(c, BuildingMenuLowerRankMinimum, BuildingMenuLowerRankMaximum);
    case FamilyMansion:
        return ScenarioAllows(c, AllowedMansions) &&
               PlayerRankIsBetween(c, BuildingMenuMiddleRankMinimum, BuildingMenuMiddleRankMaximum);
    case DynastyMansion:
        return ScenarioAllows(c, AllowedMansions) &&
               PlayerRankIsBetween(c, BuildingMenuUpperRankMinimum, BuildingMenuUpperRankMaximum);
    case WaterLiftTool:
        return ScenarioAllows(c, AllowedWaterLift);
    case Bandstand:
    case Conservatory:
        return ScenarioAllows(c, AllowedBandstandAndConservatory);
    case Pavilion:
    case DanceSchool:
        return ScenarioAllows(c, AllowedPavilionAndDanceSchool);
    case SenetHouse:
        return ScenarioAllows(c, AllowedSenetHouse);
    case Zoo:
        return ScenarioAllows(c, AllowedZoo);
    case Dock:
    case DockUp:
        return ScenarioAllows(c, AllowedDock);
    case FishingWharf:
        return EmpireCanProduceResource(c->supply, Fish) != 0 &&
               ScenarioAllows(c, AllowedShipyardIndustry);
    case TransportWharf:
        return ScenarioAllows(c, AllowedTransportWharf);
    case WarshipWharf:
        return ScenarioAllows(c, AllowedWarshipWharf);
    case Wall:
        return ScenarioAllows(c, AllowedWalls);
    case Tower:
        return ScenarioAllows(c, AllowedTowers);
    case GatehouseUp:
        return ScenarioAllows(c, AllowedGatehouses);
    case Fort:
        return ScenarioAllows(c, AllowedInfantryFort) ||
               ScenarioAllows(c, AllowedArchersFort) ||
               ScenarioAllows(c, AllowedCharioteersFort);
    case MilitaryAcademy:
        return ScenarioAllows(c, AllowedMilitaryAcademy);
    case FortCharioteers:
        return ScenarioAllows(c, AllowedCharioteersFort);
    case FortArchers:
        return ScenarioAllows(c, AllowedArchersFort);
    case FortInfantry:
        return ScenarioAllows(c, AllowedInfantryFort);
    case Recruiter:
        return ScenarioAllows(c, AllowedRecruiter);
    case BazaarUp:
        return ScenarioAllows(c, AllowedBazaar);
    case GranaryUp:
        return ScenarioAllows(c, AllowedGranary);
    case StorageYardUp:
        return ScenarioAllows(c, AllowedStorageYard);
    case SubmenuStoneDefenses:
        return ScenarioAllows(c, AllowedWalls) ||
               ScenarioAllows(c, AllowedTowers) ||
               ScenarioAllows(c, AllowedGatehouses);
    case LettuceFarm:
        return EmpireCanProduceResource(c->supply, Lettuce) != 0;
    case ChickpeasFarm:
        return EmpireCanProduceResource(c->supply, Chickpeas) != 0;
    case PomegranatesFarm:
        return EmpireCanProduceResource(c->supply, Pomegranates) != 0;
    case Weaponsmith:
        return ScenarioAllows(c, AllowedWeaponsmith);
    case GemstoneMine:
        return EmpireCanProduceResource(c->supply, Gems) != 0;
    case CopperMine:
        return EmpireCanProduceResource(c->supply, Copper) != 0;
    case WoodCutter:
        return EmpireCanProduceResource(c->supply, Wood) != 0;
    case StoneQuarry:
        return EmpireCanProduceResource(c->supply, PlainStone) != 0;
    case SandstoneQuarry:
        return EmpireCanProduceResource(c->supply, Sandstone) != 0;
    case LimestoneQuarry:
        return EmpireCanProduceResource(c->supply, Limestone) != 0;
    case GraniteQuarry:
        return EmpireCanProduceResource(c->supply, Granite) != 0;
    case StonemasonsGuild:
        return EmpireCanProduceResource(c->supply, PlainStone) != 0;
    case ChariotMaker:
        return ScenarioAllows(c, AllowedChariotMaker);
    case Brickworks:
        return BuildingMenuBrickworksAvailable(c);
    case TempleGod5:
    case TempleGod6:
    case TempleGod7:
    case TempleGod8:
    case TempleGod9:
    case TempleComplexGod5:
    case TempleComplexGod6:
    case TempleComplexGod7:
    case TempleComplexGod8:
    case TempleComplexGod9:
    case ShrineGod5:
    case ShrineGod6:
    case ShrineGod7:
    case ShrineGod8:
    case ShrineGod9:
        return false;
    case TempleComplexAltar:
    case TempleComplexOracle:
        return true;
    case Jeweler:
        return EmpireCanProduceResourcePotentially(c->supply, Gems) != 0 &&
               (c->settings->missionId != 5 || *c->isCustomScenario != 0);
    default:
        return current;
    }
}

static bool TutorialOverridesBuilding(BuildMenuContext *c, int32_t type, bool available)
{
    int32_t tutorialIndex;

    if (c->settings->missionId > TutorialLastMission || *c->isCustomScenario != 0) {
        return available;
    }

    for (tutorialIndex = 0; tutorialIndex < TutorialCount; ++tutorialIndex) {
        const TutorialRule *entry = &c->tutorialRules[tutorialIndex];
        int32_t buildingIndex;

        if (entry->missionThreshold != c->settings->missionId || entry->buildingTypeCount <= 0) {
            continue;
        }
        for (buildingIndex = 0; buildingIndex < entry->buildingTypeCount; ++buildingIndex) {
            if (entry->buildingTypes[buildingIndex] == type) {
                available = c->tutorialFlags[tutorialIndex] != 0;
            }
        }
    }
    return available;
}

void BuildMenuUpdate(BuildMenuContext *c)
{
    int32_t group;

    for (group = 0; group < BuildMenuGroups; ++group) {
        int32_t row;

        for (row = 0; row < BuildMenuItems; ++row) {
            const int32_t index = row + group * BuildMenuItems;
            const int32_t type = (int32_t)c->types[index];
            bool available;

            if (*c->cheatAllowAll == 1 || *c->editorActive == 1) {
                c->enabled[index] = 1;
                continue;
            }

            available = BuildingMenuBasicAvailability(c, type);
            if (BuildingMenuAggregateAvailability(c, type, (uint8_t)TutorialOk(c) != 0)) {
                available = true;
            }
            available = BuildingMenuSpecificAvailability(c, type, available);
            if (*c->isCustomScenario == 0 && c->settings->missionId == 0 && type == PoliceStation) {
                available = false;
            }
            available = TutorialOverridesBuilding(c, type, available);
            c->enabled[index] = available ? 1 : 0;
        }
    }
}

/* Native provenance: Pharaoh.exe VA 00404350. */

/* Native00404120, reused complete Unit00037 C with typed owners. */
int32_t BuildMenuCountItems(BuildMenuContext *c)
{
    const int32_t category = *c->selectedCategory;
    const CityRecord *p =
        &c->supply->players[*c->supply->currentPlayer];
    int32_t count = 0;
    for (int32_t row = 0; row < BuildMenuItems; ++row) {
        const int32_t index = category * BuildMenuItems + row;
        const int32_t kind = c->types[index];
        uint8_t enabled = 0;
        if (kind <= BuildingNone) return count;
        switch (category) {
        case MenuReligion:
            if (kind == Monuments) {
                if (TutorialOk(c)) {
                    const int32_t have = NativeThreeNonzeroCount(
                        p->monumentDefinitionIds);
                    if (have < ScenarioGoalTextCount(c->goalTextIds))
                        enabled = 1;
                }
            } else if (kind == SubmenuTempleComplexes && p->templeComplexPlaced != 0) {
                const BuildingRecord *buildings = c->monuments->demand->complex->buildings;
                if (!TempleUpgradePresent(buildings,
                        p->templeComplexBuildingId, 1)) enabled = 1;
                else enabled = !TempleUpgradePresent(buildings,
                    p->templeComplexBuildingId, 2);
            } else enabled = c->enabled[index] != 0;
            break;
        case MenuIndustry:
            if (kind == SubmenuGuilds) {
                if (TutorialOk(c))
                    enabled = MonumentGuildIsRequired(c->monuments, StonemasonsGuild) ||
                        MonumentGuildIsRequired(c->monuments, BricklayersGuild) ||
                        MonumentGuildIsRequired(c->monuments, CarpentersGuild);
            } else enabled = c->enabled[index] != 0;
            break;
        case MenuGuilds:
            if (TutorialOk(c))
                enabled = MonumentGuildIsRequired(c->monuments, kind) != 0;
            break;
        case MenuMonuments:
            if (TutorialOk(c))
                enabled = c->goalTextIds[kind - 1] != 0 &&
                    p->monumentDefinitionIds[kind - 1] == 0;
            break;
        case MenuComplexUpgrades:
            enabled = !TempleUpgradePresent(c->monuments->demand->complex->buildings,
                p->templeComplexBuildingId, (uint32_t)row + 1u);
            break;
        default:
            enabled = c->enabled[index] != 0;
            break;
        }
        if (enabled) ++count;
    }
    return count;
}

/* Native004051A0 writes bytes, leaving all adjacent table metadata intact. */
void SidebarUpdateBuildButtons(BuildMenuContext *c)
{
    for (int32_t index = 0; index < 12; ++index) {
        for (int32_t table = 0; table < 2; ++table) {
            SidebarBuildButton *b = &c->sidebarButtons[table][index];
            b->enabled = 1;
            *c->selectedCategory = b->category;
            if (BuildMenuCountItems(c) < 1) b->enabled = 0;
        }
    }
}
