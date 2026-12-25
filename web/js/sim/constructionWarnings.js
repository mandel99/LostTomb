/**
 * Warnings of the construction commit (native ConstructionWarnings of ConstructionCommit): after the site checks pass
 * and before the record is allocated, the commit posts the hints of the placed tool to the city warning strip: missing
 * workers, missing companion buildings, the food supply of new housing, an invasion without troops, a tower off the
 * walls, a well without groundwater, the raw materials of the industries and monuments, the venue schools and the
 * road access.
 * Original owners: game/building/ConstructionCommit.c (ConstructionWarnings, the reset of the warning flag at the
 * start of ConstructionCommit), game/building/ConstructionBasicWarnings.c, game/building/ConstructionResourceWarnings.c,
 * game/building/ConstructionCommitSupport.c (ConstructionWarningTower, ConstructionWarningRoadAccess) and
 * game/building/ConstructionSiteChecks.c (ConstructionWarningMilitary), with the ids of game/ui/WarningIds.h.
 *
 * State read: editorActive, warningRedraw (the posted-this-commit flag, native warning redraw cell), city (the player
 * record), buildingModels (laborers by type), activeBuildings (working buildings by type), serviceTotals and
 * serviceActives (industry counts by produced resource), kingdomSuppliesGrain, foodConfig (food supply), grids
 * (terrain), mapOrigin, empire, scenarioEvents, formations, pyramidStyle and the calendar (year, month,
 * scenario.startYear).
 */

import { BuildingType, ResourceId } from "./buildMenu.js";
import { postCityWarning } from "./cityWarnings.js";
import { postVenueSchoolWarnings } from "./venues.js";
import { cityFoodSupply } from "./foodSupply.js";
import { scaleValueToPercent, PERCENTAGE_SCALE_OK } from "./percentage.js";
import { canProduceResource, supplyFromState, ourCitySellsResource } from "./resourceSupply.js";
import { recruiterRoadAccess, roadAccessNearby } from "./military/recruiterSpawn.js";
import { eventIsRunning } from "./military/invasionLaunch.js";
import { legionCount } from "./warehousemanDeliveries.js";
import { roadRingOffset, RING_SLOTS } from "./ringTables.js";
import { PyramidStyle, pyramidStyleOfGoals } from "./pyramidPlacement.js";

/** Warning ids of game/ui/WarningIds.h used by the commit warnings. */
const Warning = Object.freeze({
  BuildingNeedsRoadAccess: 11,
  CityNeedsMoreWorkers: 17,
  BuildBazaarsDistributeFood: 19,
  BuildingNeedsBarley: 27,
  BuildingNeedsFlax: 28,
  BuildingNeedsClay: 29,
  BuildingNeedsGems: 30,
  SetUpTradeRouteImport: 31,
  InstructOverseerCommerceImport: 32,
  BuildBarleyFarm: 34,
  BuildFlaxFarm: 35,
  BuildClayPit: 36,
  BuildGemMine: 37,
  NeedsAccessFullWaterLiftOperate: 38,
  MustNextWallSendOutPatrol: 41,
  NeedsWorkingRecruiterConscriptSoldiers: 42,
  SoldiersNeedSuppliesWeapons: 43,
  BuildJugglingSchool: 44,
  BuildConservatory: 45,
  BuildDanceSchool: 46,
  BuildingNeedsReeds: 80,
  BuildReedGatherer: 81,
  BuildingNeedsStraw: 82,
  BuildGrainFarm: 83,
  PeopleAlreadyEatMoreFoodThanThey: 94,
  WeNoTroopsDefendAgainstImpendingAttack: 104,
  BuildingNeedsBeerFunction: 137,
  BuildBrewery: 138,
  BuildingNeedsPapyrusFunction: 139,
  BuildPapyrusMaker: 140,
  BuildingNeedsLinenFunction: 141,
  BuildWeaver: 142,
  BuildingNeedsWoodFunction: 143,
  BuildWoodCutter: 144,
  BuildingNeedsClayStraw: 145,
  SetUpTradeRouteImportClay: 146,
  InstructOverseerCommerceImportClay: 147,
  SetUpTradeRouteImportStraw: 148,
  InstructOverseerCommerceImportStraw: 149,
  MonumentNeedsPlainStoneLimestone: 150,
  BuildPlainStoneQuarry: 151,
  SetUpTradeRouteImportPlainStone: 152,
  InstructOverseerCommerceImportPlainStone: 153,
  BuildLimestoneQuarry: 154,
  SetUpTradeRouteImportLimestone: 155,
  InstructOverseerCommerceImportLimestone: 156,
  MonumentNeedsPlainStone: 157,
  MonumentNeedsLimestone: 158,
  MonumentNeedsBricksLimestone: 159,
  BuildBrickworks: 160,
  SetUpTradeRouteImportBricks: 161,
  InstructOverseerCommerceImportBricks: 162,
  MonumentNeedsBricks: 163,
  MonumentNeedsSandstone: 164,
  BuildSandstoneQuarry: 165,
  InstructOverseerCommerceImportBarley: 168,
  SetUpTradeRouteImportBarley: 169,
  InstructOverseerCommerceImportReeds: 170,
  SetUpTradeRouteImportReeds: 171,
  InstructOverseerCommerceImportFlax: 174,
  SetUpTradeRouteImportFlax: 175,
  SenetBeerImportDisabled: 191,
  SenetBeerRouteUnavailable: 192,
  PapyrusImportDisabled: 193,
  PapyrusRouteUnavailable: 194,
  BuildWeaverOrOrderThatLinenImported: 195,
  BuildWeaverOrSetUpTradeRoute: 196,
  ShrinesMustWithinTwoSpacesRoadAffect: 207,
  BuildingNeedsGameMeatFunction: 237,
  BuildHuntingLodge: 238,
  BuildHuntingLodgeOrOrderThatGame: 239,
  BuildHuntingLodgeOrImportGameMeat: 240,
  MonumentNeedsCopper: 241,
  MonumentNeedsMarble: 242,
  MonumentNeedsGranite: 248,
  BuildingNeedsOilPotteryFunction: 255,
  BuildPotter: 256,
  LampPotteryImportDisabled: 257,
  LampPotteryRouteUnavailable: 258,
  LampOilImportDisabled: 259,
  LampOilRouteUnavailable: 260,
  BuildingNeedsHennaFunction: 261,
  BuildHennaFarm: 262,
  InstructOverseerCommerceImportHenna: 263,
  SetUpTradeRouteImportHenna: 264,
  BuildingNeedsOilFunction: 265,
  BuildingNeedsPotteryFunction: 266,
  BuildPaintMakerOrSetUpTrade: 267,
  BuildPaintMakerOrOrderOverseerCommerce: 268,
  BuildPaintMaker: 269,
  BuildingNeedsClayPaintFunction: 270,
});

/** Trade states that import a resource (TradeStatusImport and TradeStatusImportAsNeeded, game/commerce/TradeIds.h). */
const TRADE_IMPORT = 1;
const TRADE_IMPORT_AS_NEEDED = 3;
/** Population from which new housing checks the food supply (native 300). */
const FOOD_WARNING_POPULATION = 300;
/** Food supply percentage at or below which new housing warns (native 95). */
const FOOD_WARNING_PERCENT = 95;
/** Unfilled jobs from which a staffed building warns about workers (native 10). */
const WORKER_WARNING_UNFILLED = 10;
/** Problem messages from which the road access warning stays silent (native 3). */
const ROAD_WARNING_PROBLEM_LIMIT = 3;
/** Player military count slot of the warships (PlayerCountWarships, game/scenario/PlayerRecord.h). */
const MILITARY_COUNT_WARSHIPS = 3;
/** Scenario event type of an invasion (EventInvasion). */
const INVASION_EVENT_TYPE = 2;
/** Terrain flags of the commit checks (game/map/TerrainFlags.h): wall and groundwater. */
const TERRAIN_WALL = 16384;
const TERRAIN_GROUNDWATER = 128;
/** Map side of the grid (native 228). */
const MAP_SIDE = 228;

const T = BuildingType;
const R = ResourceId;

/**
 * Whether the editor runs (native editor flag value 1).
 * @param {Object} state city state
 * @returns {boolean} true in the editor
 */
function editorActive(state) {
  return state.editorActive === 1 || state.editorActive === true;
}

/**
 * Whether a warning was already posted in this commit (native warning redraw cell, cleared when the commit starts).
 * @param {Object} state city state
 * @returns {boolean} true when the flag is set
 */
function warningShown(state) {
  return (state.warningRedraw ?? 0) !== 0;
}

/**
 * Signed stock of a resource in the player's storage (native resourcesStored, a signed DWORD).
 * @param {Object} state city state with city
 * @param {number} resource resource id
 * @returns {number} the stock
 */
function stored(state, resource) {
  return (state.city?.resourcesStored?.[resource] ?? 0) | 0;
}

/**
 * Industry count by produced resource: the staffed ones (active) or all of them (total).
 * @param {Object} state city state with serviceActives and serviceTotals
 * @param {number} resource resource id
 * @param {boolean} active true for the staffed count
 * @returns {number} the count
 */
function industry(state, resource, active) {
  return ((active ? state.serviceActives : state.serviceTotals)?.[resource] ?? 0) | 0;
}

/**
 * Whether the trade state of a resource imports it (native ResourceImportEnabled).
 * @param {Object} state city state with city
 * @param {number} resource resource id
 * @returns {boolean} true when the resource is ordered in
 */
function importEnabled(state, resource) {
  const status = state.city?.tradeStatus?.[resource] ?? 0;
  return status === TRADE_IMPORT || status === TRADE_IMPORT_AS_NEEDED;
}

/**
 * Builds the context of one commit: the supply view and the warning post.
 * @param {Object} state city state
 * @returns {{state: Object, supply: Object, post: (message: number) => void}} the context
 */
function contextOf(state) {
  return { state, supply: supplyFromState(state), post: (message) => postCityWarning(state, message) };
}

/**
 * Working buildings of a type, as the last building count left them (native active building counters by type).
 * @param {Object} state city state with activeBuildings
 * @param {number} type building type
 * @returns {number} the count
 */
function working(state, type) {
  return (state.activeBuildings?.[type] ?? 0) | 0;
}

/**
 * Posts the missing-building warning of a tool when no building of the needed type works (native MissingBuilding).
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @param {number} expected tool the warning belongs to
 * @param {number} neededType building type whose working count is read
 * @param {number} message warning id
 * @returns {void}
 */
function missingBuilding(state, tool, expected, neededType, message) {
  if (editorActive(state) || warningShown(state)) return;
  if (tool === expected && working(state, neededType) <= 0) postCityWarning(state, message);
}

/**
 * Warns that a staffed building needs workers when ten or more jobs are unfilled (ConstructionWarningWorkers).
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {void}
 */
export function warnWorkers(state, tool) {
  if (editorActive(state)) return;
  if (tool === T.Well || warningShown(state)) return;
  if ((state.buildingModels?.[tool]?.laborers ?? 0) <= 0) return;
  if ((state.city?.laborUnfilled ?? 0) < WORKER_WARNING_UNFILLED) return;
  postCityWarning(state, Warning.CityNeedsMoreWorkers);
}

/**
 * Warns that a fort needs a working recruiter when no recruiter works (ConstructionWarningFort).
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnFort(state, tool) {
  if (editorActive(state) || warningShown(state)) return;
  if ((tool === T.FortCharioteers || tool === T.FortArchers || tool === T.FortInfantry) && working(state, T.Recruiter) <= 0) {
    postCityWarning(state, Warning.NeedsWorkingRecruiterConscriptSoldiers);
  }
}

/**
 * Warns that a recruiter needs weapons when none are stored (ConstructionWarningRecruiter).
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnRecruiter(state, tool) {
  if (editorActive(state) || warningShown(state)) return;
  if (tool !== T.Recruiter) return;
  if (stored(state, R.Weapons) <= 0) postCityWarning(state, Warning.SoldiersNeedSuppliesWeapons);
}

/**
 * Warns that a well (or a water lift) needs groundwater under its tile (ConstructionWarningWell).
 * @param {Object} state city state with grids and mapOrigin
 * @param {number} tool placed building type
 * @param {number} x tile column in map tiles
 * @param {number} y tile row in map tiles
 * @returns {void}
 */
export function warnWell(state, tool, x, y) {
  if (editorActive(state) || warningShown(state)) return;
  if (tool !== T.Well) return;
  const tile = (state.mapOrigin ?? 0) + y * MAP_SIDE + x;
  if (((state.grids?.terrain?.[tile] ?? 0) & TERRAIN_GROUNDWATER) === 0) {
    postCityWarning(state, Warning.NeedsAccessFullWaterLiftOperate);
  }
}

/**
 * Warns that the people eat more food than the farms make when new housing is laid (ConstructionWarningFoodSupply):
 * with 300 people or more and no kingdom grain, a food supply at or below 95 percent of last month's consumption.
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {number} the percentage status (PERCENTAGE_SCALE_OK, or the overflow status that stops the commit)
 */
export function warnFoodSupply(state, tool) {
  if (editorActive(state) || warningShown(state) || tool !== T.HouseCrudeHut) return PERCENTAGE_SCALE_OK;
  if ((state.city?.population ?? 0) < FOOD_WARNING_POPULATION) return PERCENTAGE_SCALE_OK;
  if ((state.kingdomSuppliesGrain ?? 0) !== 0) return PERCENTAGE_SCALE_OK;
  const maximum = state.city?.foodConsumedLastMonth ?? 0;
  const percent = scaleValueToPercent(cityFoodSupply(state), maximum);
  if (percent.status !== PERCENTAGE_SCALE_OK) return percent.status;
  if (percent.value <= FOOD_WARNING_PERCENT) postCityWarning(state, Warning.PeopleAlreadyEatMoreFoodThanThey);
  return PERCENTAGE_SCALE_OK;
}

/** Tools besides the temples and shrines that warn about an invasion without troops (ConstructionWarningMilitary). */
const MILITARY_WARNING_TOOLS = new Set([
  T.Bandstand, T.Booth, T.SenetHouse, T.Pavilion, T.Conservatory, T.DanceSchool, T.JugglerSchool, T.PoliceStation,
  T.PersonalMansion, T.FamilyMansion, T.DynastyMansion, T.ArchitectPost, T.TaxCollector, T.Roadblock, T.Firehouse,
  T.Courthouse, T.VillagePalaceUp, T.TownPalaceUp, T.CityPalace, T.Zoo,
]);

/**
 * Next invasion event after a previous one (native ScenarioInvasionNext without creation): sets the search flag, the
 * event id and the current event index, and steps the index back when the table ends.
 * @param {Object} state city state with scenarioEvents
 * @param {Object | null} previous previous event, or null to start
 * @returns {Object | null} the event, or null
 */
export function invasionNext(state, previous) {
  const events = state.scenarioEvents ?? [];
  state.invasionSearchFlag = 1;
  for (let index = previous ? previous.id + 1 : 0; index < events.length; index++) {
    const event = events[index];
    if (event.type === INVASION_EVENT_TYPE) {
      event.id = index;
      state.currentEventIndex = index;
      return event;
    }
  }
  state.currentEventIndex = (state.currentEventIndex ?? 0) - 1;
  return null;
}

/**
 * Whether an invasion event is running (MessageInvasionRunning): walks the invasion events until a running one.
 * @param {Object} state city state with scenarioEvents and the calendar
 * @returns {boolean} true when an invasion runs
 */
export function invasionRunning(state) {
  let event = invasionNext(state, null);
  while (event && !eventIsRunning(state, event)) event = invasionNext(state, event);
  return Boolean(event);
}

/**
 * Warns that no troops defend against a running invasion when a civic building is placed (ConstructionWarningMilitary):
 * a running invasion event, no legion and no warship.
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnMilitary(state, tool) {
  if (editorActive(state)) return;
  const temple = (tool >= T.TempleComplexOsiris && tool <= T.TempleComplexBast) || (tool >= T.TempleOsiris && tool <= T.TempleBast)
    || (tool >= T.ShrineOsiris && tool <= T.ShrineGod9);
  if (!temple && !MILITARY_WARNING_TOOLS.has(tool)) return;
  if (!invasionRunning(state)) return;
  // Native legion total cell (FormationCalculateLegionTotals); counted here from the same formations.
  if (legionCount(state) !== 0) return;
  if ((state.city?.militaryCounts?.[MILITARY_COUNT_WARSHIPS] ?? 0) !== 0) return;
  postCityWarning(state, Warning.WeNoTroopsDefendAgainstImpendingAttack);
}

/**
 * Warns that a tower must stand next to a wall (ConstructionWarningTower): no wall tile on the ring of the footprint.
 * @param {Object} state city state with grids and mapOrigin
 * @param {number} tool placed building type
 * @param {number} x tile column in map tiles
 * @param {number} y tile row in map tiles
 * @param {number} layout ring table index (the footprint)
 * @returns {void}
 */
function warnTower(state, tool, x, y, layout) {
  if (editorActive(state) || warningShown(state)) return;
  if (tool !== T.MudTower && tool !== T.BrickTower && tool !== T.Tower) return;
  const terrain = state.grids?.terrain;
  const base = (state.mapOrigin ?? 0) + y * MAP_SIDE + x;
  for (let slot = 0; slot < RING_SLOTS; slot++) {
    const delta = roadRingOffset(layout, slot);
    if (delta === 0) break;
    if (((terrain?.[base + delta] ?? 0) & TERRAIN_WALL) !== 0) return;
  }
  postCityWarning(state, Warning.MustNextWallSendOutPatrol);
}

/** Tools without the road access warning (ConstructionWarningRoadAccess switch). */
const NO_ROAD_WARNING_TOOLS = new Set([
  T.SmallStatue, T.MediumStatue, T.LargeStatue, T.Well, T.Fort, T.MudGatehouse, T.BrickGatehouse, T.Gatehouse,
  T.MudGatehouseUp, T.BrickGatehouseUp, T.GatehouseUp, T.TriumphalArch, T.HouseCrudeHut, T.FortCharioteers,
  T.FortArchers, T.FortInfantry, T.TempleComplexAltar, T.TempleComplexOracle, T.Pyramid, T.Sphinx, T.Caesareum,
  T.AlexandriaLibrary, T.AbuSimbel, T.Lighthouse, T.Mausoleum, T.SmallObelisk, T.LargeObelisk, T.SunTemple,
  T.SmallRoyalTomb, T.MediumRoyalTomb, T.GrandRoyalTomb, T.LargeRoyalTomb,
]);

/**
 * Warns that a building needs road access (ConstructionWarningRoadAccess): no road on its ring, a storage yard also
 * tried on the size 3 ring, temple complexes never warn and shrines take a road within two tiles. The native problem
 * message counter it checks is only ever cleared, so it reads 0 unless the state sets messageProblemCount.
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @param {number} x tile column in map tiles
 * @param {number} y tile row in map tiles
 * @param {number} size footprint size
 * @returns {void}
 */
function warnRoadAccess(state, tool, x, y, size) {
  if (editorActive(state)) return;
  if (NO_ROAD_WARNING_TOOLS.has(tool)) return;
  if (recruiterRoadAccess(state, x, y, size)) return;
  if ((tool === T.StorageYard || tool === T.StorageYardUp) && recruiterRoadAccess(state, x, y, 3)) return;
  if (tool >= T.TempleComplexOsiris && tool <= T.TempleComplexBast) return;
  const shrine = tool >= T.ShrineOsiris && tool <= T.ShrineGod9;
  if (shrine && roadAccessNearby(state, x, y)) return;
  if ((state.messageProblemCount ?? 0) >= ROAD_WARNING_PROBLEM_LIMIT) return;
  postCityWarning(state, shrine ? Warning.ShrinesMustWithinTwoSpacesRoadAffect : Warning.BuildingNeedsRoadAccess);
}

/**
 * Resource production rules (native ResourceProductionWarning): tool, alternate tool, industry input, stored product,
 * stored input, locally produced input, imported input, then the missing, local producer, import disabled and no route
 * messages.
 */
const PRODUCTION_RULES = [
  [T.Brewery, T.Brewery, R.Barley, R.Beer, R.Barley, R.Barley, R.Barley,
    Warning.BuildingNeedsBarley, Warning.BuildBarleyFarm, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport],
  [T.Weaver, T.Weaver, R.Flax, R.Linen, R.Flax, R.Flax, R.Flax,
    Warning.BuildingNeedsFlax, Warning.BuildFlaxFarm, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport],
  [T.Jeweler, T.Jeweler, R.Gems, R.LuxuryGoods, R.Gems, R.Gems, R.Gems,
    Warning.BuildingNeedsGems, Warning.BuildGemMine, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport],
  [T.Potter, T.Potter, R.Clay, R.Pottery, R.Clay, R.Clay, R.Clay,
    Warning.BuildingNeedsClay, Warning.BuildClayPit, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport],
  [T.PapyrusMaker, T.PapyrusMaker, R.Reeds, R.Papyrus, R.Reeds, R.Reeds, R.Reeds,
    Warning.BuildingNeedsReeds, Warning.BuildReedGatherer, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport],
];
const PAINT_RULE = [T.PaintMaker, T.PaintMaker, R.Henna, R.Paint, R.Henna, R.Henna, R.Henna,
  Warning.BuildingNeedsHennaFunction, Warning.BuildHennaFarm, Warning.InstructOverseerCommerceImportHenna, Warning.SetUpTradeRouteImportHenna];
const CATTLE_RULE = [T.CattleRanch, T.CattleRanch, R.Grain, R.Straw, R.ResourceNone, R.Grain, R.Straw,
  Warning.BuildingNeedsStraw, Warning.BuildGrainFarm, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport];
const CARPENTERS_RULE = [T.CarpentersGuild, T.CarpentersGuild, R.Wood, R.Wood, R.ResourceNone, R.Wood, R.Wood,
  Warning.BuildingNeedsWoodFunction, Warning.BuildWoodCutter, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport];
const SANDSTONE_RULE = [T.SunTemple, T.Mausoleum, R.Sandstone, R.Sandstone, R.ResourceNone, R.Sandstone, R.Sandstone,
  Warning.MonumentNeedsSandstone, Warning.BuildSandstoneQuarry, Warning.InstructOverseerCommerceImport, Warning.SetUpTradeRouteImport];

/**
 * One production rule (native ConstructionWarningCheckResource): with no staffed input industry and neither the product
 * nor the input in storage, the missing warning, then the local producer, the trade route or the import order hint.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @param {Array<number>} rule production rule
 * @returns {void}
 */
function checkResource(c, tool, rule) {
  const [expected, alternate, industryInput, storedProduct, storedInput, local, imported, missing, producer, disabled, noRoute] = rule;
  const s = c.state;
  if (editorActive(s) || (tool !== expected && tool !== alternate) || industry(s, industryInput, true) > 0) return;
  if (stored(s, storedProduct) > 0 || (storedInput !== R.ResourceNone && stored(s, storedInput) > 0)) return;
  c.post(missing);
  if (canProduceResource(c.supply, local)) c.post(producer);
  else if (!c.supply.canImport(imported)) c.post(noRoute);
  else if (!importEnabled(s, imported)) c.post(disabled);
}

/**
 * A required input (native RequiredInputWarning): active industry, stored resource, locally produced resource (none
 * for 0), imported resource, then the missing, local producer, dedicated no route and dedicated import disabled
 * messages.
 */
const CLAY_INPUT = [R.Clay, R.Clay, R.Clay, R.Clay, Warning.BuildingNeedsClay, Warning.BuildClayPit,
  Warning.SetUpTradeRouteImportClay, Warning.InstructOverseerCommerceImportClay];
const STRAW_INPUT = [R.Grain, R.Straw, R.Grain, R.Straw, Warning.BuildingNeedsStraw, Warning.BuildGrainFarm,
  Warning.SetUpTradeRouteImportStraw, Warning.InstructOverseerCommerceImportStraw];
const OIL_INPUT = [R.Oil, R.Oil, R.ResourceNone, R.Oil, Warning.BuildingNeedsOilFunction, 0,
  Warning.LampOilRouteUnavailable, Warning.LampOilImportDisabled];
const POTTERY_INPUT = [R.Pottery, R.Pottery, R.Pottery, R.Pottery, Warning.BuildingNeedsPotteryFunction, Warning.BuildPotter,
  Warning.LampPotteryRouteUnavailable, Warning.LampPotteryImportDisabled];
const STONE_INPUT = [R.PlainStone, R.PlainStone, R.PlainStone, R.PlainStone, Warning.MonumentNeedsPlainStone,
  Warning.BuildPlainStoneQuarry, Warning.SetUpTradeRouteImportPlainStone, Warning.InstructOverseerCommerceImportPlainStone];
const LIMESTONE_INPUT = [R.Limestone, R.Limestone, R.Limestone, R.Limestone, Warning.MonumentNeedsLimestone,
  Warning.BuildLimestoneQuarry, Warning.SetUpTradeRouteImportLimestone, Warning.InstructOverseerCommerceImportLimestone];
const BRICKS_INPUT = [R.Bricks, R.Bricks, R.Bricks, R.Bricks, Warning.MonumentNeedsBricks, Warning.BuildBrickworks,
  Warning.SetUpTradeRouteImportBricks, Warning.InstructOverseerCommerceImportBricks];

/**
 * Whether a required input is at hand: a staffed industry or a stock (native RequiredInputAvailable).
 * @param {Object} c commit context
 * @param {Array<number>} input required input
 * @returns {boolean} true when available
 */
function inputAvailable(c, input) {
  return industry(c.state, input[0], true) > 0 || stored(c.state, input[1]) > 0;
}

/**
 * Hint of a missing input with its own messages (native WarnDedicatedInput).
 * @param {Object} c commit context
 * @param {Array<number>} input required input
 * @returns {void}
 */
function warnDedicatedInput(c, input) {
  if (input[2] !== R.ResourceNone && canProduceResource(c.supply, input[2])) c.post(input[5]);
  else if (!c.supply.canImport(input[3])) c.post(input[6]);
  else if (!importEnabled(c.state, input[3])) c.post(input[7]);
}

/**
 * Hint of a missing input with the generic trade messages (native WarnGenericInput).
 * @param {Object} c commit context
 * @param {Array<number>} input required input
 * @returns {void}
 */
function warnGenericInput(c, input) {
  if (input[2] !== R.ResourceNone && canProduceResource(c.supply, input[2])) c.post(input[5]);
  else if (!c.supply.canImport(input[3])) c.post(Warning.SetUpTradeRouteImport);
  else if (!importEnabled(c.state, input[3])) c.post(Warning.InstructOverseerCommerceImport);
}

/**
 * Two required inputs (native CheckTwoRequiredInputs): both missing post the joint message and both dedicated hints,
 * one missing posts its own message and its generic hint.
 * @param {Object} c commit context
 * @param {Array<number>} first first input
 * @param {Array<number>} second second input
 * @param {number} bothMissing joint message
 * @returns {void}
 */
function checkTwoInputs(c, first, second, bothMissing) {
  const firstAvailable = inputAvailable(c, first);
  const secondAvailable = inputAvailable(c, second);
  if (firstAvailable && secondAvailable) return;
  if (!firstAvailable && !secondAvailable) {
    c.post(bothMissing);
    warnDedicatedInput(c, first);
    warnDedicatedInput(c, second);
  } else if (!firstAvailable) {
    c.post(first[4]);
    warnGenericInput(c, first);
  } else {
    c.post(second[4]);
    warnGenericInput(c, second);
  }
}

/**
 * Brickworks inputs (ConstructionWarningBricks): clay and straw while no bricks are stored.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnBricks(c, tool) {
  if (editorActive(c.state) || tool !== T.Brickworks) return;
  if (stored(c.state, R.Bricks) > 0) return;
  checkTwoInputs(c, CLAY_INPUT, STRAW_INPUT, Warning.BuildingNeedsClayStraw);
}

/**
 * Lamp maker inputs (ConstructionWarningLamps): oil and pottery while no lamps are stored.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnLamps(c, tool) {
  if (editorActive(c.state) || tool !== T.LampMaker) return;
  if (stored(c.state, R.Lamps) > 0) return;
  checkTwoInputs(c, OIL_INPUT, POTTERY_INPUT, Warning.BuildingNeedsOilPotteryFunction);
}

/**
 * The shared hint of a product made from a raw input (the second half of the native senet, mortuary and artisans
 * warnings): with our city selling the input or its potential import, and no producing industry, the build or order
 * hints of the product (with its three messages); otherwise the trade hints of the input or of the product.
 * @param {Object} c commit context
 * @param {number} input raw input resource
 * @param {number} product product resource
 * @param {number} inputRoute message for a missing input route
 * @param {number} inputOrder message for an input not ordered in
 * @param {Array<number>} productHints build, route and order messages of the product
 * @returns {void}
 */
function warnMadeProduct(c, input, product, inputRoute, inputOrder, productHints) {
  const s = c.state;
  if ((!ourCitySellsResource(c.supply, input) && !c.supply.canImportPotentially(input)) || industry(s, product, false) !== 0) {
    if (!c.supply.canImportPotentially(input) || industry(s, product, false) === 0) {
      if (c.supply.canImportPotentially(product)) {
        if (!c.supply.canImport(product)) c.post(Warning.SetUpTradeRouteImport);
        else if (!importEnabled(s, product)) c.post(Warning.InstructOverseerCommerceImport);
      }
    } else if (!c.supply.canImport(input)) c.post(inputRoute);
    else if (!importEnabled(s, input)) c.post(inputOrder);
    return;
  }
  if (!c.supply.canImportPotentially(product)) c.post(productHints[0]);
  else if (!c.supply.canImport(product)) c.post(productHints[1]);
  else if (!importEnabled(s, product)) c.post(productHints[2]);
}

/**
 * Senet house beer (ConstructionWarningSenet): no beer stored, then the barley and beer hints.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnSenet(c, tool) {
  if (editorActive(c.state) || tool !== T.SenetHouse) return;
  if (stored(c.state, R.Beer) > 0) return;
  c.post(Warning.BuildingNeedsBeerFunction);
  if (industry(c.state, R.Barley, false) > 0) return;
  warnMadeProduct(c, R.Barley, R.Beer, Warning.SetUpTradeRouteImportBarley, Warning.InstructOverseerCommerceImportBarley,
    [Warning.BuildBrewery, Warning.SenetBeerRouteUnavailable, Warning.SenetBeerImportDisabled]);
}

/**
 * Zoo game meat and straw (ConstructionWarningZoo). The original checks the meat trade slot, not game meat, in the
 * last import test.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnZoo(c, tool) {
  const s = c.state;
  if (editorActive(s) || tool !== T.Zoo) return;
  if (stored(s, R.GameMeat) > 0) return;
  c.post(Warning.BuildingNeedsGameMeatFunction);
  if (industry(s, R.GameMeat, false) > 0) return;
  if ((!ourCitySellsResource(c.supply, R.GameMeat) && !c.supply.canImportPotentially(R.GameMeat))
    || industry(s, R.GameMeat, false) !== 0) {
    if (c.supply.canImportPotentially(R.GameMeat) && !c.supply.canImport(R.GameMeat)) c.post(Warning.SetUpTradeRouteImport);
    else if (c.supply.canImportPotentially(R.GameMeat) && !importEnabled(s, R.GameMeat)) c.post(Warning.InstructOverseerCommerceImport);
  } else if (!c.supply.canImportPotentially(R.GameMeat)) c.post(Warning.BuildHuntingLodge);
  else if (!c.supply.canImport(R.GameMeat)) c.post(Warning.BuildHuntingLodgeOrImportGameMeat);
  else if (!importEnabled(s, R.Meat)) c.post(Warning.BuildHuntingLodgeOrOrderThatGame);

  if (industry(s, R.Grain, true) < 1 && stored(s, R.Straw) < 1) {
    c.post(Warning.BuildingNeedsStraw);
    if (canProduceResource(c.supply, R.Grain)) c.post(Warning.BuildGrainFarm);
    else if (!c.supply.canImport(R.Straw)) c.post(Warning.SetUpTradeRouteImportStraw);
    else if (!importEnabled(s, R.Straw)) c.post(Warning.InstructOverseerCommerceImportStraw);
  }
}

/**
 * Papyrus of the scribal school and library (ConstructionWarningPapyrusUsers). The import-disabled test of papyrus
 * accepts only the plain import state, as in the original.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnPapyrusUsers(c, tool) {
  const s = c.state;
  if (editorActive(s) || (tool !== T.ScribalSchool && tool !== T.Library)) return;
  if (stored(s, R.Papyrus) > 0) return;
  c.post(Warning.BuildingNeedsPapyrusFunction);
  if (industry(s, R.Reeds, false) >= 1) return;
  if ((ourCitySellsResource(c.supply, R.Reeds) || c.supply.canImportPotentially(R.Reeds)) && industry(s, R.Papyrus, false) === 0) {
    if (!c.supply.canImportPotentially(R.Papyrus)) c.post(Warning.BuildPapyrusMaker);
    else if (c.supply.canImport(R.Papyrus)) {
      if ((s.city?.tradeStatus?.[R.Papyrus] ?? 0) !== TRADE_IMPORT) c.post(Warning.PapyrusImportDisabled);
    } else c.post(Warning.PapyrusRouteUnavailable);
    return;
  }
  if (!c.supply.canImportPotentially(R.Reeds) || industry(s, R.Papyrus, false) === 0) {
    if (c.supply.canImportPotentially(R.Papyrus)) {
      if (!c.supply.canImport(R.Papyrus)) c.post(Warning.SetUpTradeRouteImport);
      else if (!importEnabled(s, R.Papyrus)) c.post(Warning.InstructOverseerCommerceImport);
    }
  } else if (!c.supply.canImport(R.Reeds)) c.post(Warning.SetUpTradeRouteImportReeds);
  else if (!importEnabled(s, R.Reeds)) c.post(Warning.InstructOverseerCommerceImportReeds);
}

/**
 * Mortuary linen (ConstructionWarningMortuary): no linen stored, then the flax and linen hints.
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnMortuary(c, tool) {
  if (editorActive(c.state) || tool !== T.Mortuary) return;
  if (stored(c.state, R.Linen) > 0) return;
  c.post(Warning.BuildingNeedsLinenFunction);
  if (industry(c.state, R.Flax, false) > 0) return;
  warnMadeProduct(c, R.Flax, R.Linen, Warning.SetUpTradeRouteImportFlax, Warning.InstructOverseerCommerceImportFlax,
    [Warning.BuildWeaver, Warning.BuildWeaverOrSetUpTradeRoute, Warning.BuildWeaverOrOrderThatLinenImported]);
}

/**
 * Artisans guild clay and paint (ConstructionWarningArtisans).
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnArtisans(c, tool) {
  const s = c.state;
  if (editorActive(s) || tool !== T.ArtisansGuild) return;
  const clay = industry(s, R.Clay, true) > 0 || stored(s, R.Clay) > 0;
  const paint = industry(s, R.Paint, true) > 0 || stored(s, R.Paint) > 0;
  if (clay && paint) return;
  c.post(Warning.BuildingNeedsClayPaintFunction);
  if (industry(s, R.Clay, true) === 0 && stored(s, R.Clay) === 0) {
    if (canProduceResource(c.supply, R.Clay)) c.post(Warning.BuildClayPit);
    else if (!c.supply.canImport(R.Clay)) c.post(Warning.SetUpTradeRouteImportClay);
    else if (!importEnabled(s, R.Clay)) c.post(Warning.InstructOverseerCommerceImportClay);
  }
  if (industry(s, R.Paint, true) !== 0 || stored(s, R.Paint) !== 0) return;
  warnMadeProduct(c, R.Henna, R.Paint, Warning.SetUpTradeRouteImportHenna, Warning.InstructOverseerCommerceImportHenna,
    [Warning.BuildPaintMaker, Warning.BuildPaintMakerOrSetUpTrade, Warning.BuildPaintMakerOrOrderOverseerCommerce]);
}

/**
 * Pyramid stone by the scenario's pyramid style (ConstructionWarningPyramid).
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnPyramid(c, tool) {
  if (editorActive(c.state) || tool !== T.Pyramid) return;
  // Native ScenarioGetPyramidStyle: the style is read from the goals of the scenario here, not from the style of the scene
  // load; it falls back to the pyramid style when the goals name no pyramid.
  switch (pyramidStyleOfGoals(c.state.goalDefinitionIds)) {
    case PyramidStyle.bent:
    case PyramidStyle.pyramid:
      checkTwoInputs(c, STONE_INPUT, LIMESTONE_INPUT, Warning.MonumentNeedsPlainStoneLimestone);
      break;
    case PyramidStyle.mudbrick:
      checkTwoInputs(c, BRICKS_INPUT, LIMESTONE_INPUT, Warning.MonumentNeedsBricksLimestone);
      break;
    case PyramidStyle.stepped:
      if (!inputAvailable(c, STONE_INPUT)) {
        c.post(STONE_INPUT[4]);
        warnGenericInput(c, STONE_INPUT);
      }
      break;
    case PyramidStyle.mastaba:
      if (!inputAvailable(c, BRICKS_INPUT)) {
        c.post(BRICKS_INPUT[4]);
        warnGenericInput(c, BRICKS_INPUT);
      }
      break;
    default:
      break;
  }
}

/**
 * Marble, copper and granite of the Ptolemaic monuments (ConstructionWarningPtolemaic).
 * @param {Object} c commit context
 * @param {number} tool placed building type
 * @returns {void}
 */
function warnPtolemaic(c, tool) {
  const s = c.state;
  if (editorActive(s) || (tool !== T.Lighthouse && tool !== T.Caesareum && tool !== T.AlexandriaLibrary)) return;
  if (stored(s, R.Marble) === 0) {
    c.post(Warning.MonumentNeedsMarble);
    if (!c.supply.canImport(R.Marble)) c.post(Warning.SetUpTradeRouteImport);
    else if (!importEnabled(s, R.Marble)) c.post(Warning.InstructOverseerCommerceImport);
  }
  let resource;
  if (tool === T.AlexandriaLibrary) {
    resource = R.Copper;
    if (industry(s, resource, true) !== 0 || stored(s, resource) !== 0) return;
    c.post(Warning.MonumentNeedsCopper);
  } else {
    if (tool !== T.Caesareum) return;
    resource = R.Granite;
    if (industry(s, resource, true) !== 0 || stored(s, resource) !== 0) return;
    c.post(Warning.MonumentNeedsGranite);
  }
  if (c.supply.canImport(resource)) {
    if (!importEnabled(s, resource)) c.post(Warning.InstructOverseerCommerceImport);
    return;
  }
  c.post(Warning.SetUpTradeRouteImport);
}

/**
 * Clears the posted-this-commit flag at the start of a construction commit (native ConstructionCommit first write).
 * @param {Object} state city state
 * @returns {void}
 */
export function beginConstructionCommit(state) {
  state.warningRedraw = 0;
}

/**
 * Runs the resource warnings of a placed tool (game/building/ConstructionResourceWarnings.c) in the native order: the
 * production rules, the required inputs, the made products, the monuments and the trade hints.
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @returns {void}
 */
export function constructionResourceWarnings(state, tool) {
  const c = contextOf(state);
  for (const rule of PRODUCTION_RULES.slice(0, 4)) checkResource(c, tool, rule);
  checkResource(c, tool, PRODUCTION_RULES[4]);
  warnBricks(c, tool);
  checkResource(c, tool, PAINT_RULE);
  warnLamps(c, tool);
  checkResource(c, tool, CATTLE_RULE);
  warnSenet(c, tool);
  warnZoo(c, tool);
  warnPapyrusUsers(c, tool);
  warnMortuary(c, tool);
  checkResource(c, tool, CARPENTERS_RULE);
  warnArtisans(c, tool);
  warnPyramid(c, tool);
  checkResource(c, tool, SANDSTONE_RULE);
  warnPtolemaic(c, tool);
}

/**
 * Runs the warnings of a construction commit in the native order (ConstructionWarnings). A food supply fault stops
 * the sequence and is returned.
 * @param {Object} state city state
 * @param {number} tool placed building type
 * @param {number} x tile column in map tiles (the commit's last cell)
 * @param {number} y tile row in map tiles
 * @param {number} footprint footprint size
 * @returns {number} PERCENTAGE_SCALE_OK, or the fault status of the food supply percentage
 */
export function constructionWarnings(state, tool, x, y, footprint) {
  const status = warnFoodSupply(state, tool);
  if (status !== PERCENTAGE_SCALE_OK) return status;
  warnWorkers(state, tool);
  missingBuilding(state, tool, T.Granary, T.Bazaar, Warning.BuildBazaarsDistributeFood);
  missingBuilding(state, tool, T.Booth, T.JugglerSchool, Warning.BuildJugglingSchool);
  missingBuilding(state, tool, T.Bandstand, T.Conservatory, Warning.BuildConservatory);
  missingBuilding(state, tool, T.Pavilion, T.DanceSchool, Warning.BuildDanceSchool);
  warnFort(state, tool);
  warnMilitary(state, tool);
  warnRecruiter(state, tool);
  warnTower(state, tool, x, y, footprint);
  warnWell(state, tool, x, y);
  constructionResourceWarnings(state, tool);
  postVenueSchoolWarnings(state, tool);
  warnRoadAccess(state, tool, x, y, footprint);
  return PERCENTAGE_SCALE_OK;
}
