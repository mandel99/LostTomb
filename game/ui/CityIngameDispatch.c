#include "ui/CityIngameDispatch.h"
#include "population/HouseFreezeIds.h"
#include "building/FerryLinkIds.h"
#include "rendering/OverlayIds.h"
#include "building/BuildingTypeIds.h"
#include "ui/WindowIds.h"

#include "building/KingdomAccess.h"
#include "core/StaticObjects.h"
#include "monuments/Definitions.h"
#include "scenario/DefinitionCounts.h"
#include "ui/WindowLayoutKey.h"

#include <stddef.h>
#include "building/BuildMenuIds.h"
#include "editor/EditorToolIds.h"

static int32_t SignedBits(uint32_t value)
{
    return value <= INT32_MAX ? (int32_t)value :
        (int32_t)((int64_t)value - INT64_C(0x100000000));
}

static int32_t Add(int32_t a, int32_t b)
{
    return SignedBits((uint32_t)a + (uint32_t)b);
}

static uint8_t TutorialUnlocked(const BuildMenuContext *c)
{
    return MissionIsUnlocked(c->settings->missionId,
        c->finalMissionId, c->tutorialFlags[13]);
}

/* Native 403F10: retain the separate category argument and live selected
   category. The religion branch reads both in the original executable. */
int32_t CityBuildMenuNextItem(BuildMenuContext *c,
    int32_t category, int32_t previous)
{
    uint32_t row = (uint32_t)previous + 1u;
    uint32_t phase = row + 1u;

    if (SignedBits(row) >= BuildMenuItems) return 0;
    do {
        const uint32_t index = (uint32_t)category * 30u + row;
        const int32_t kind = c->types[index];
        const CityRecord *player;

        if (kind <= BuildingNone) return 0;
        switch (category) {
            case MenuReligion:
                if (kind == Monuments) {
                    if (TutorialUnlocked(c)) {
                        player = &c->supply->players[*c->supply->currentPlayer];
                        if (NativeThreeNonzeroCount(
                            player->monumentDefinitionIds) <
                            ScenarioGoalTextCount(c->goalTextIds))
                            return SignedBits(row);
                    }
                } else {
                    const uint32_t other =
                        (uint32_t)*c->selectedCategory * 30u + row;
                    if (c->types[other] != SubmenuTempleComplexes) {
                        if (c->enabled[index] != 0) return SignedBits(row);
                    } else {
                        player = &c->supply->players[*c->supply->currentPlayer];
                        if (player->templeComplexPlaced == 0) {
                            if (c->enabled[other] != 0) return SignedBits(row);
                        } else {
                            const BuildingRecord *buildings =
                                c->monuments->demand->complex->buildings;
                            if (!TempleUpgradePresent(buildings,
                                player->templeComplexBuildingId, 1))
                                return SignedBits(row);
                            player = &c->supply->players[
                                *c->supply->currentPlayer];
                            if (!TempleUpgradePresent(buildings,
                                player->templeComplexBuildingId, 2))
                                return SignedBits(row);
                        }
                    }
                }
                break;
            case MenuIndustry:
                if (kind != SubmenuGuilds) {
                    if (c->enabled[index] != 0) return SignedBits(row);
                } else if (TutorialUnlocked(c)) {
                    if (MonumentGuildIsRequired(c->monuments, StonemasonsGuild))
                        return SignedBits(row);
                    if (MonumentGuildIsRequired(c->monuments, BricklayersGuild))
                        return SignedBits(row);
                    if (MonumentGuildIsRequired(c->monuments, CarpentersGuild))
                        return SignedBits(row);
                }
                break;
            case MenuGuilds:
                if (TutorialUnlocked(c) &&
                    MonumentGuildIsRequired(c->monuments, kind))
                    return SignedBits(row);
                break;
            case MenuMonuments:
                if (TutorialUnlocked(c)) {
                    player = &c->supply->players[*c->supply->currentPlayer];
                    if (player->monumentDefinitionIds[row] == 0)
                        return SignedBits(row);
                }
                break;
            case MenuComplexUpgrades:
                player = &c->supply->players[*c->supply->currentPlayer];
                if (!TempleUpgradePresent(
                    c->monuments->demand->complex->buildings,
                    player->templeComplexBuildingId, phase))
                    return SignedBits(row);
                break;
            default:
                if (c->enabled[index] != 0) return SignedBits(row);
                break;
        }
        ++row;
        ++phase;
    } while (SignedBits(phase) < 31);
    return 0;
}

static void ResetDrag(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    *input->dragStarted = 0;
    *input->startX = 0;
    *input->endX = 0;
    *input->startY = 0;
    *input->endY = 0;
    *input->redraw = 1;
}

static void SelectEditorPair(const CityBuildSelectionContext *c,
    int32_t category, int32_t tool)
{
    *c->editorCategory = category;
    *c->construction->tool = tool;
}

static void ResizePopup(const CityBuildSelectionContext *c)
{
    /* The count is at most BuildMenuItems; the size table holds
       BuildPopupRows entries, so the native indexes it unchecked. */
    const int32_t count = BuildMenuCountItems(c->menu);
    *c->popupCount = count;
    *c->popupYOffset = c->popupSizes[count].yOffset;
    *c->popupWidth = c->popupSizes[count].width;
}

/* Native 403D70. Categories 1,2,3 bypass the popup and select item 1. */
void CitySidebarBuildClick(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    if (*input->currentWindow == WindowCityBuildMenu && *c->menu->editorActive == 1) return;
    *input->currentWindow = WindowCityBuildMenu;
    *c->menu->selectedCategory = SignedBits(*c->buttonParameter);
    if (*c->buttonParameter == 1 && *c->housesFrozen == HousesFrozen)
        *c->menu->selectedCategory = MenuEditorHouses;
    ResizePopup(c);
    const int32_t category = *c->menu->selectedCategory;
    if (category == MenuClearLand || category == MenuRoads || category == MenuHousing) {
        *c->buttonParameter = 1;
        /* setType needs the construction owners; without them the popup still opens. */
        if (c->requirements != NULL) CityBuildMenuSetType(c);
    }
    *input->redraw = 1;
}

/* Native 405200. Existing complete ToolSelector C is normalized without
   retaining its absolute-address macros or its native callback tokens. */
void CityBuildMenuSetType(const CityBuildSelectionContext *c)
{
    const ConstructionInputContext *input = c->construction;
    ConstructionRequirements *r = c->requirements;
    int32_t category, selection, tool;

    if (*input->ferryState == FerryLinkFirstPlaced)
        ConstructionFerryCancel(input->ferryState,
            input->buildings, *input->ferryFirstBuilding);
    if (*input->ferryState == FerryLinkExistingFirst)
        *input->ferryState = FerryLinkNone;
    category = *c->menu->selectedCategory;
    r->floodplainCount = 0;
    r->road = 0;
    r->wall = 0;
    r->floodplainOrWater = 0;
    r->forest = 0;
    r->floodplainOrMeadow = 0;
    r->marshland = 0;
    *c->terrainRule = NULL;
    *c->selectionTick = (uint32_t)*c->currentTick;
    *c->variation = 0;
    *c->selectedCell = 0;
    *c->anchorCell = 0;
    *c->selectionLocked = 0;
    selection = SignedBits(*c->buttonParameter);

    switch (category) {
        case MenuBrushSize:
            *input->currentWindow = WindowCity;
            *c->editorBrushSize = Add(selection, -1);
            ResetDrag(c);
            return;
        case MenuPredatorPoints:
            *input->currentWindow = WindowCity;
            *c->editorAnimal = (int16_t)((uint32_t)selection - 1u);
            ResetDrag(c);
            return;
        case MenuWaterTerrain:
            switch (selection) {
                case 1: SelectEditorPair(c, EditorActionWater, EditorToolWater); break;
                case 2: SelectEditorPair(c, EditorActionFloodplain, EditorToolFloodplain); break;
                case 3: SelectEditorPair(c, EditorActionMarsh, EditorToolMarsh); break;
                case 4: SelectEditorPair(c, EditorActionIrrigationDitch, IrrigationDitch); break;
            }
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case MenuEntryExit:
            *input->currentWindow = WindowCity;
            *c->editorEntryPoint = selection;
            if (selection == 1) SelectEditorPair(c, EditorActionEntryPoint, EditorToolEntryPoint);
            else if (selection == 2) SelectEditorPair(c, EditorActionExitPoint, EditorToolExitPoint);
            ResetDrag(c);
            return;
        case MenuRiverEntryExit:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, EditorActionRiverEntry, EditorToolRiverEntry);
            else if (selection == 2) SelectEditorPair(c, EditorActionRiverExit, EditorToolRiverExit);
            ResetDrag(c);
            return;
        case MenuNatives:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, EditorActionNativeHut, NativeHut);
            else if (selection == 2) SelectEditorPair(c, EditorActionNativeMeeting, NativeMeeting);
            else if (selection == 3) SelectEditorPair(c, EditorActionNativeCrops, NativeCrops);
            ResetDrag(c);
            return;
        case MenuAnimalPoints:
            if (selection <= 8) {
                SelectEditorPair(c, EditorActionFishingPoint, EditorToolFishingPoint);
                *c->editorSpecialPoint = selection;
            } else if (selection <= 12) {
                SelectEditorPair(c, EditorActionHerdPoint, EditorToolHerdPoint);
                *c->editorRiverPoint = Add(selection, -8);
            } else if (selection <= 16) {
                SelectEditorPair(c, EditorActionPredatorPoint, EditorToolPredatorPoint);
                *c->editorRiverPoint = Add(selection, -12);
            } else {
                SelectEditorPair(c, EditorActionLandingPoint, EditorToolLandingPoint);
                *c->editorOtherPoint = Add(selection, -16);
            }
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case MenuInvasionPoints:
            SelectEditorPair(c, EditorActionInvasionPoint, EditorToolInvasionPoint);
            *c->editorInvasionPoint = selection;
            *input->currentWindow = WindowCity;
            ResetDrag(c);
            return;
        case MenuElevation:
            *input->currentWindow = WindowCity;
            if (selection == 1) SelectEditorPair(c, EditorActionRaiseLand, EditorToolRaiseLand);
            else if (selection == 2) SelectEditorPair(c, EditorActionLowerLand, EditorToolLowerLand);
            else if (selection == 3) SelectEditorPair(c, EditorActionAccessRamp, EditorToolAccessRamp);
            ResetDrag(c);
            return;
        case MenuRocks:
            *input->currentWindow = WindowCity;
            tool = c->menu->types[(uint32_t)selection - 1u];
            *input->tool = tool;
            *c->editorCategory = tool == EditorToolDune ? EditorActionDune : tool == EditorToolMonumentRock ? EditorActionMonumentRock : EditorActionRock;
            ResetDrag(c);
            return;
        case MenuMonuments: {
            const MonumentDefinition *definition =
                &monumentDefinitions[
                    c->goalDefinitionIds[(uint32_t)selection - 1u]];
            if (definition->kind == MonumentKindPyramid) {
                tool = Pyramid;
                *input->tool = tool;
                *c->obeliskSize = definition->size;
                goto ordinaryFlags;
            }
            if (definition->subkind == MonumentSphinx) {
                const uint16_t saved = c->cities[
                    *c->menu->supply->currentPlayer].sphinxStage;
                *input->tool = Sphinx;
                c->cities[*c->menu->supply->currentPlayer].sphinxStage = 1;
                SphinxLoadStageLibraries(c->spriteLibraries,
                    (int16_t)c->cities[
                        *c->menu->supply->currentPlayer].sphinxStage,
                    c->sphinxStageLibraryNames, c->sphinxFixedLibraryName);
                c->cities[*c->menu->supply->currentPlayer].sphinxStage = saved;
                tool = *input->tool;
                goto classify;
            }
            switch (definition->subkind) {
                case MonumentSunTemple: tool = SunTemple; break;
                case MonumentAlexandriaLibrary: tool = AlexandriaLibrary; break;
                case MonumentAbuSimbel: tool = AbuSimbel; break;
                case MonumentCaesareum: tool = Caesareum; break;
                case MonumentSmallRoyalTomb: tool = SmallRoyalTomb; break;
                case MonumentMediumRoyalTomb: tool = MediumRoyalTomb; break;
                case MonumentLargeRoyalTomb: tool = LargeRoyalTomb; break;
                case MonumentGrandRoyalTomb: tool = GrandRoyalTomb; break;
                case MonumentPharosLighthouse: tool = Lighthouse; break;
                case MonumentMausoleum: tool = Mausoleum; break;
                case MonumentObelisk:
                    tool = Add(definition->size, SmallObelisk);
                    *c->pyramidChoice = selection;
                    *input->tool = tool;
                    goto classify;
                default:
                    tool = *input->tool;
                    goto classify;
            }
            *input->tool = tool;
            goto ordinaryFlags;
        }
        default:
            tool = c->menu->types[(uint32_t)category * 30u +
                (uint32_t)selection - 1u];
            *input->tool = tool;
            break;
    }

classify:
    {
        int32_t submenu = -1;
        switch (tool) {
            case SubmenuFarms: submenu = MenuFarms; break;
            case SubmenuRawMaterials: submenu = MenuRawMaterials; break;
            case SubmenuGuilds: submenu = MenuGuilds; break;
            case Monuments: submenu = MenuMonuments; break;
            case WaterCrossings: submenu = MenuWaterCrossings; break;
            case SubmenuBeautification: submenu = MenuBeautification; break;
            case SubmenuMudDefenses: submenu = MenuMudDefenses; break;
            case SubmenuBrickDefenses: submenu = MenuBrickDefenses; break;
            case SubmenuStoneDefenses: submenu = MenuStoneDefenses; break;
            case SubmenuTemples: submenu = MenuTemples; break;
            case SubmenuTempleComplexes: {
                const CityRecord *player =
                    &c->menu->supply->players[*c->menu->supply->currentPlayer];
                submenu = player->templeComplexPlaced != 0 ? MenuComplexUpgrades : MenuTempleComplexes;
                break;
            }
            case SubmenuShrines: submenu = MenuShrines; break;
            case Fort: submenu = MenuForts; break;
        }
        if (submenu != -1) {
            *c->menu->selectedCategory = submenu;
            ResizePopup(c);
            *input->tool = BuildingNone;
            ResetDrag(c);
            return;
        }
    }
    switch (tool) {
        case GrainFarm: case BarleyFarm: case LettuceFarm: case PomegranatesFarm: case FlaxFarm:
        case HennaFarm: case ChickpeasFarm: case FigFarm:
            r->floodplainOrMeadow = 1;
            goto selected;
        case CattleRanch:
            r->floodplainOrMeadow = 0;
            goto selected;
        case StoneQuarry:
            *c->terrainRule = ConstructionTerrainRuleRock;
            goto selected;
        case SandstoneQuarry: case LimestoneQuarry: case GraniteQuarry: case GemstoneMine:
            *c->terrainRule = ConstructionTerrainRulePlainRock;
            goto selected;
        case GoldMine: case CopperMine:
            *c->terrainRule = ConstructionTerrainRuleOre;
            goto selected;
        case ClayPit:
            r->floodplainOrWater = 1;
            goto selected;
        case MudGatehouse: case BrickGatehouse: case Gatehouse: case MudGatehouseUp: case BrickGatehouseUp: case GatehouseUp:
            *c->variation = 1;
            goto selected;
    }

ordinaryFlags:
    if (tool >= ShrineOsiris && tool <= ShrineGod9) *c->variation = 1;
    else switch (tool) {
        case TriumphalArch: *c->variation = 1; break;
        case MudTower: case BrickTower: case Tower: r->wall = 1; break;
        case Roadblock: r->road = 1; break;
        case Well: case WaterSupply: case PersonalMansion: case FamilyMansion: case DynastyMansion:
        case VillagePalaceUp: case TownPalaceUp: case CityPalace:
            r->floodplainCount = 1;
            break;
        default:
            if (tool >= TempleComplexOsiris && tool <= TempleComplexBast)
                *c->variation = (uint32_t)*c->orientation;
            else if (tool >= SmallStatue && tool <= LargeStatue) *c->variation = 0;
            break;
    }
selected:
    *input->currentWindow = WindowCity;
    ResetDrag(c);
}

/* Native 403E00 uses half-open signed rectangles and fresh popup counts. */
uint32_t CityBuildMenuHandleInput(
    const CityBuildMenuInputContext *c)
{
    const CityBuildSelectionContext *selection = c->selection;
    const int32_t original = Add(*c->expandedX, -258);
    int32_t x = original;
    int32_t previous = -1;
    uint32_t row = 0;

    if (*c->sidebarCollapsed == 1) x = Add(*c->collapsedX, -258);
    if (*selection->menu->editorActive == 1) x = original;
    const int32_t y = Add(*selection->popupYOffset, 110);
    x = Add(x, SignedBits(UINT32_C(161) -
        (uint32_t)UiLayoutLabelWidth(*c->labelWidth)));
    *c->focusedButton = GenericRectsGetFocus(x, y,
        c->rectangles, *selection->popupCount, *c->mouseX, *c->mouseY,
        c->focus);
    if (*selection->popupCount <= 0) return 0;
    do {
        const MenuRect *rectangle = &c->rectangles[row];
        previous = CityBuildMenuNextItem(selection->menu,
            *selection->menu->selectedCategory, previous);
        if (Add(x, rectangle->left) <= *c->mouseX &&
            *c->mouseX < Add(x, rectangle->right) &&
            Add(y, rectangle->top) <= *c->mouseY &&
            *c->mouseY < Add(y, rectangle->bottom) &&
            *c->leftPressed != 0) {
            const uint32_t item = (uint32_t)previous + 1u;
            *selection->buttonParameter = item;
            /* setType needs the construction owners; the item is still selected. */
            if (selection->requirements != NULL) CityBuildMenuSetType(selection);
            return item;
        }
        ++row;
    } while (SignedBits(row) < *selection->popupCount);
    return 0;
}

void CitySidebarCollapse(const CitySidebarActionContext *c)
{
    *c->slideStep = 0;
    *c->currentWindow = WindowCitySidebarSlide;
    CityViewSetViewportWithoutSidebar(c->view);
    CityViewCheckCameraBoundaries(c->view);
    (void)NativeReturnZero();
    SoundEffectRequestPlay(c->sound, c->soundDevice, 6);
}

void CityOverlayMenuOpen(const CitySidebarActionContext *c)
{
    *c->currentWindow = WindowCityOverlayMenu;
    *c->popupCount = 20;
    *c->popupYOffset = 40;
    *c->popupWidth = 12;
    *c->popupFocus = 0;
    *c->overlaySubmenuOpen = 0;
    *c->overlaySubmenuCount = 0;
    *c->submenuFocus = 0;
    *c->overlaySubmenuIndex = 40;
    *c->submenuWidth = 12;
    *c->redraw = 1;
}

void CityButtonMessageHelp(const CityMessageQueueContext *c,
    const uint32_t *secondaryParameter, uint8_t *redraw)
{
    CityMessageDialogShow(c, SignedBits(*secondaryParameter), 0);
    *redraw = 1;
}

void CityRefreshTombOverlay(const CityOverlayRefreshContext *c)
{
    for (int32_t building = 1; building <= *c->highestBuildingId;
        building = Add(building, 1)) {
        int32_t receiver;
        switch (c->buildings[building].buildingType) {
            case SmallRoyalTomb: receiver = 0; break;
            case MediumRoyalTomb: receiver = 1; break;
            case LargeRoyalTomb: receiver = 2; break;
            case GrandRoyalTomb: receiver = 3; break;
            default: continue;
        }
        RoyalTombUpdateMap(c->tombs[receiver], building);
    }
}

const int32_t overlayMenuRows[10]={OverlayNone,OverlayProblems,OverlayWater,OverlayRisksMenu,OverlayEntertainmentMenu,OverlayEducationMenu,OverlayHealthMenu,OverlayAdministrationMenu,OverlayReligion,OverlayHideCliffs};
const int32_t overlayMenuSubmenus[6][30]={
    {OverlayNone},{OverlayFire,OverlayCrime,OverlayDisease,OverlayMalaria,OverlayDamage},{OverlayEntertainment,OverlayJuggler,OverlayMusician,OverlayDancer,OverlaySenetPlayers,OverlayZookeepers},{OverlayEducation,OverlayScribalSchools,OverlayLibrary},{OverlayDentist,OverlayApothecary,OverlayPhysician,OverlayMortuary},{OverlayTaxIncome,OverlayBazaarAccess,OverlayDesirability,OverlayCityDefenses,OverlayMagistrate}};
const int32_t overlayMenuRowSubmenu[11]={373,0,0,0,1,2,3,4,5,0,0};

/* Shared tail of 0x00409DA0/0x00409E00: back to the city, redraw and the
   tomb refresh 0x00547A60 they jump to. */
static void OverlayMenuClose(const OverlayMenuSelectContext *c)
{
    *c->currentWindow = WindowCity;
    *c->redraw = 1;
    if (c->refresh != NULL) CityRefreshTombOverlay(c->refresh);
}

/* Complete C translation of Pharaoh.exe 0x00409DA0. */
void OverlayMenuSelectRow(const OverlayMenuSelectContext *c)
{
    const int32_t overlay = overlayMenuRows[*c->buttonParameter];
    if (overlay == OverlayNone) {
        *c->previousOverlay = *c->overlay;
        *c->overlay = 0;
    } else if (overlay == OverlayReligion || overlay == OverlayWater || overlay == OverlayProblems || overlay == OverlayHideCliffs) {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    OverlayMenuClose(c);
}

/* Complete C translation of Pharaoh.exe 0x00409E00. */
void OverlayMenuSelectSubmenuRow(const OverlayMenuSelectContext *c)
{
    const int32_t overlay =
        overlayMenuSubmenus[*c->submenu][*c->buttonParameter];
    if (overlay != OverlayNone) {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    OverlayMenuClose(c);
}

void CityHotkeyToggleOverlay(const CityHotkeyContext *c,
    int32_t overlay)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand || window == WindowTransportCommand || window == WindowWarshipCommand)
        *c->currentWindow = WindowCity;
    else if (window == WindowCityAlternate || window == WindowTooltip) {
        if (*c->messageReturnWindow != WindowCity) return;
    } else if (window != WindowCity) return;

    if (*c->overlay == overlay) {
        *c->previousOverlay = overlay;
        *c->overlay = 0;
    } else {
        *c->previousOverlay = 0;
        *c->overlay = overlay;
    }
    *c->redraw = 1;
    CityRefreshTombOverlay(c->overlayRefresh);
}

PercentageScaleStatus CityHotkeyShowAdvisor(
    const CityHotkeyContext *c, uint32_t advisor)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand || window == WindowTransportCommand || window == WindowWarshipCommand)
        *c->currentWindow = WindowCity;
    else if (window == WindowAdvisors) {
        if (*c->advisors->activeAdvisor == advisor) {
            *c->currentWindow = WindowCity;
            *c->redraw = 1;
            AdvisorOpenClearListFilter(c->advisors,
                *c->advisors->initialize->currentPlayer);
            return PercentageScaleValue;
        }
    } else if (window != WindowCity) return PercentageScaleValue;
    *c->buttonParameter = advisor;
    return AdvisorsShowChecked(c->advisors);
}

void CityHotkeyGoToBookmark(const CityHotkeyContext *c,
    int32_t bookmark)
{
    const uint8_t window = *c->currentWindow;
    if (window == WindowLegionCommand || window == WindowFortLegionCommand) *c->currentWindow = WindowCity;
    else if (window != WindowCity) return;
    if (bookmark >= 0 && bookmark < 5 && c->bookmarks[bookmark * 2] >= 0) {
        CityViewFocusTile(c->view, c->bookmarks[bookmark * 2],
            c->focusX, c->focusY);
        *c->redraw = 1;
    }
}

static CityIngameResult InputResult(CityIngameDisposition kind)
{
    const CityIngameResult result = {kind, PercentageScaleValue};
    return result;
}

static CityIngameResult ArithmeticResult(PercentageScaleStatus status)
{
    const CityIngameResult result = {
        status == PercentageScaleValue ? CityInputHandled :
            CityInputArithmeticFault,
        status
    };
    return result;
}

CityIngameResult CityConstructionDrag(
    const CityConstructionDragContext *c)
{
    const ConstructionInputContext *input = c->input;
    if (*input->dragStarted == 0 || *c->selectedCell == 0)
        return InputResult(CityInputHandled);
    *input->dragMoved = 1;
    int32_t x, y;
    if (*c->placementLocked == 0) {
        y = *c->mapY;
        *c->fallbackCell = *c->selectedCell;
        x = *c->mapX;
        *input->startY = y;
        *input->startX = x;
    } else {
        x = *input->startX;
        y = *input->startY;
    }
    const int32_t tool = *input->tool;
    if (*c->editorActive != 0 && tool != Road && tool != NativeHut && tool != NativeMeeting &&
        tool != NativeCrops) return InputResult(CityInputEditorPaintRequired);
    return ArithmeticResult(ConstructionPreview(c->preview,
        *input->endX, *input->endY, x, y, tool));
}

static void PrepareImageInput(const CityIngameDispatchContext *c)
{
    ImageButtonInputState *input = c->imageInput;
    input->cursorX = *c->frame->mouseX;
    input->cursorY = *c->frame->mouseY;
    input->leftPressed = *c->frame->leftPressed;
    input->rightPressed = *c->frame->rightReleased;
    input->leftDown = *c->frame->leftDown;
}

static int32_t ImageMouse(const CityIngameDispatchContext *c,
    const CityInputImageTable *table, int32_t x, int32_t y, int32_t count)
{
    PrepareImageInput(c);
    return ImageButtonsHandleMouse(x, y, table->records, count,
        *table->trailingTrigger, c->imageInput);
}

static void ImageTooltip(const CityIngameDispatchContext *c,
    const CityInputImageTable *table, int32_t x, int32_t y,
    int32_t count, int32_t first)
{
    ImageButtonsSetTooltip(x, y, table->records, count, first,
        *c->frame->mouseX, *c->frame->mouseY, c->tooltip);
}

static int32_t ProblemMouse(const CityIngameDispatchContext *c,
    int32_t x, int32_t y)
{
    c->genericInput->originX = x;
    c->genericInput->originY = y;
    /* The generic input owner also carries double-click/release/hold slots;
       they are the full live native state supplied by the host. */
    return GenericButtonsHandleMouse(c->genericInput,
        c->buttons->problem, 1);
}

static void SidebarHover(const CityIngameDispatchContext *c)
{
    const MinimapClickContext *click = c->minimap;
    const Minimap *minimap = click->minimap;
    /* hovered is shared by the hover writer and the minimap click reader. */
    BuildSidebarHoverUpdate(*c->frame->mouseX, *c->frame->mouseY,
        minimap->left, minimap->top, minimap->right, minimap->bottom,
        c->minimapHover);
}

static uint32_t MinimapMouse(const CityIngameDispatchContext *c)
{
    MinimapClickContext click = *c->minimap;
    click.mouseX = c->frame->mouseX;
    click.mouseY = c->frame->mouseY;
    click.hovered = c->minimapHover;
    /* Native 4061E0 reads LEFT PRESS, despite the older member name. */
    click.leftDown = c->frame->leftPressed;
    click.rightWentDown = c->frame->rightPressed;
    return MinimapSidebarClick(&click);
}

static void DispatcherPrefix(const CityIngameDispatchContext *c)
{
    *c->keyboardField = 0;
    *c->imageFocus = 0;
    *c->arrowFocus = 0;
    *c->menuFocus = 0;
    *c->uiMouseX = *c->frame->mouseX;
    *c->uiMouseY = *c->frame->mouseY;
    if (*c->mouseDragState == 2) {
        *c->mouseDragState = 0;
        *c->redraw = 1;
    }
}

CityIngameResult CityIngameDispatch(
    const CityIngameDispatchContext *c)
{
    const uint8_t window = *c->currentWindow;
    if (window != WindowCity && window != WindowCityTopMenu && window != WindowCityBuildMenu && window != WindowCityAlternate)
        return InputResult(CityInputOtherWindow);
    DispatcherPrefix(c);
    PrepareImageInput(c);

    if (window == WindowCityTopMenu) {
        const MenuBarFocusRecord *headers = *c->editorActive == 1 ?
            c->editorHeaders : c->gameHeaders;
        if (MenuDropdownHandleInput(c->dropdown, headers, 4) == 0 &&
            *c->frame->rightReleased != 0) MenuBarClose(c->menuBar);
        return InputResult(CityInputHandled);
    }
    if (window == WindowCityAlternate) {
        if (*c->editorActive != 1 && *c->sidebarCollapsed == 0)
            (void)ProblemMouse(c, *c->expandedX, 24);
        return InputResult(CityInputHandled);
    }
    if (window == WindowCityBuildMenu) {
        if (*c->frame->rightReleased != 0) {
            *c->currentWindow = WindowCity;
            *c->redraw = 1;
            return InputResult(CityInputHandled);
        }
        if (c->buildMenu != NULL &&
            CityBuildMenuHandleInput(c->buildMenu) != 0)
            return InputResult(CityInputHandled);
        if (*c->editorActive == 1) {
            const uint8_t preview = (uint8_t)(*c->editorMapPreview != 0);
            if (ImageMouse(c, preview ? &c->buttons->editorPreview :
                &c->buttons->editorFull, *c->expandedX, 30, preview ? 3 : 15)) {
                *c->uiRedraw = 1;
                return InputResult(CityInputHandled);
            }
        }
        if (*c->sidebarCollapsed == 0) {
            if (ProblemMouse(c, *c->expandedX, 30))
                return InputResult(CityInputHandled);
            if (ImageMouse(c, &c->buttons->expandedBuild,
                *c->expandedX, 30, 16)) *c->uiRedraw = 1;
        } else if (*c->sidebarCollapsed == 1) {
            if (ImageMouse(c, &c->buttons->collapsedBuild,
                *c->collapsedX, 24, 12)) *c->uiRedraw = 1;
        }
        return InputResult(CityInputHandled);
    }

    *c->cityTransient = 0;
    const MenuBarFocusRecord *headers = *c->editorActive == 1 ?
        c->editorHeaders : c->gameHeaders;
    *c->menuFocus = MenuBarFocus(headers, 4,
        *c->frame->mouseX, *c->frame->mouseY);
    /* 0x00425F20 normally publishes the hovered header to 705730 while the
       menu chrome is drawn.  The Windows host draws that chrome separately,
       so retain the same live selection before 0x00426030 derives its active
       header pointer.  Without this, the first click indexes header -1. */
    if (*c->menuFocus != 0)
        *c->menuBar->selectedHeader = (uint32_t)*c->menuFocus;
    if (MenuBarSelect(c->menuBar, headers))
        return InputResult(CityInputHandled);
    if (*c->editorActive == 0 && c->tutorial != NULL)
        TutorialUpdateMissionMessages(c->tutorial);
    CameraScrollApply(c->scroll,
        CameraScrollDirection(c->scrollInput));
    if (*c->editorActive == 1)
        return InputResult(CityInputEditorDispatchRequired);

    if (*c->sidebarCollapsed == 0) {
        SidebarHover(c);
        if (MinimapMouse(c) != 0)
            return InputResult(CityInputHandled);
        if (CityRotateButtonInput(c->rotate) != 0)
            return InputResult(CityInputHandled);
        TopMenuHoverIndex(*c->frame->mouseX, *c->frame->mouseY,
            c->topInfoLeftEdges, c->topInfoFocus);
        if (*c->topInfoFocus != 0 && *c->frame->rightReleased != 0) {
            if (c->messages != NULL)
                CityTopMenuHelp(c->topInfoFocus, c->messages, c->redraw);
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedExtra, *c->expandedX, 30, 2, 10);
        if (ImageMouse(c, &c->buttons->expandedExtra, *c->expandedX, 30, 2)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedBuild, *c->expandedX, 30, 16, 30);
        if (ProblemMouse(c, *c->expandedX, 30))
            return InputResult(CityInputHandled);
        if (ImageMouse(c, &c->buttons->expandedBuild, *c->expandedX, 30, 16)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->expandedTop, *c->expandedX, 30, 2, 50);
        if (ImageMouse(c, &c->buttons->expandedTop, *c->expandedX, 30, 2)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
    } else if (*c->sidebarCollapsed == 1) {
        if (CityRotateButtonInput(c->rotate) != 0)
            return InputResult(CityInputHandled);
        TopMenuHoverIndex(*c->frame->mouseX, *c->frame->mouseY,
            c->topInfoLeftEdges, c->topInfoFocus);
        if (*c->topInfoFocus != 0 && *c->frame->rightReleased != 0) {
            if (c->messages != NULL)
                CityTopMenuHelp(c->topInfoFocus, c->messages, c->redraw);
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->collapsedExpand, *c->collapsedX, 24, 1, 10);
        if (ImageMouse(c, &c->buttons->collapsedExpand, *c->collapsedX, 24, 1)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
        ImageTooltip(c, &c->buttons->collapsedBuild, *c->collapsedX, 24, 12, 30);
        if (ImageMouse(c, &c->buttons->collapsedBuild, *c->collapsedX, 24, 12)) {
            *c->uiRedraw = 1;
            return InputResult(CityInputHandled);
        }
    }

    CityViewMouseSelect(c->map);
    *c->constructionPlaceOk = 0;
    /* Map input needs selection, construction, drag and finish owners. Until
       they are bound the map path is skipped and the legacy path handles it. */
    if (c->selection == NULL || c->construction == NULL ||
        c->drag == NULL || c->finish == NULL)
        return InputResult(CityInputUnboundSkipped);
    if (*c->selection->selectedGrid == 0)
        return InputResult(CityInputHandled);
    if (*c->frame->leftPressed != 0) {
        if (CitySelectLegion(c->selection) != 0 ||
            CitySelectTransportLive(c->selection) != 0 ||
            CitySelectWarshipLive(c->selection) != 0)
            return InputResult(CityInputHandled);
        ConstructionBegin(c->construction);
        return InputResult(CityInputHandled);
    }
    if (*c->frame->leftDown != 0) return CityConstructionDrag(c->drag);
    if (*c->frame->leftReleased != 0)
        return ArithmeticResult(ConstructionFinish(c->finish));
    if (*c->frame->rightReleased == 0)
        return InputResult(CityInputHandled);
    if (ConstructionCancelLive(c->construction) != 0)
        return InputResult(CityInputHandled);
    return InputResult(CityInputOpenBuildingInfo);
}
