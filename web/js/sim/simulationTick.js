/**
 * City simulation tick: the per-tick dispatcher, the tick phases, the day step and the monthly and yearly finance.
 * Original owners: game/runtime/SimulationTick.c (SimulationTickRun), game/simulation/TickPhases.c
 * (CityTickPhase, RunPhase), game/simulation/DayTick.c (GameDayTick), game/simulation/FinanceCalendar.c
 * (FinancePayMonthlyWages, FinancePayMonthlySalary, FinanceRollover*) and game/platform/WindowsSimulation.c
 * (FinanceLoad/FinanceStore, which map the CityRecord fields to the ledger).
 */
import { advanceTickCounter, advanceDay, advanceYear, emitCalendarEvent } from "./gameTime.js";
import { AGE_BUCKET_COUNT, WalkerState } from "./cityState.js";
import { attachToTile, ensureTileChain } from "./tileChain.js";
import {
  collectMonthlyTaxes, payMonthlyInterest, payMonthlySalary, payMonthlyWages, rolloverYearlyFinance,
} from "./finance.js";
import { updateRatings } from "./ratings.js";
import {
  runLaborAssignStep, runLaborDemandStep, runLaborSharesStep, runLaborUnemploymentStep,
} from "./labor.js";
import { runSentimentStep } from "./sentiment.js";
import { stepWaterLifts as runWaterLiftsStep } from "./waterLifts.js";
import { runHealthStep } from "./health.js";
import { runFoodStep, runGranarySupplyStep, runHouseFoodStep } from "./food.js";
import { updateWalkers, registerWalkerUpdate, setRouteArrivalHook, setTerrainCheckHook, setMoveContactHook, setGenericCombatHook } from "./walkers.js";
import { checkNextTerrain } from "./walkerRouteSlots.js";
import * as migration from "./migration.js";
import { CARGO_WALKER_UPDATES } from "./cargoWalkers.js";
import { WALKER_UPDATES as LABORER_UPDATES } from "./laborerWalkers.js";
import { WALKER_UPDATES as ENTERTAINER_UPDATES } from "./walkerTypes/entertainers.js";
import { WALKER_UPDATES as SERVICE_ROAMER_UPDATES } from "./walkerTypes/serviceRoamers.js";
import { WALKER_UPDATES as CROSS_COUNTRY_ROAMER_UPDATES } from "./walkerTypes/crossCountryRoamers.js";
import { WALKER_UPDATES as FIREMAN_UPDATES } from "./walkerTypes/firemen.js";
import { WALKER_UPDATES as MINOR_WALKER_UPDATES } from "./walkerTypes/minorWalkers.js";
import { WALKER_UPDATES as WATER_WALKER_UPDATES } from "./walkerTypes/waterWalkers.js";
import { WALKER_UPDATES as ENEMY_SHIP_UPDATES } from "./military/enemyShips.js";
import { WALKER_UPDATES as HERD_ANIMAL_UPDATES } from "./walkerTypes/herdAnimals.js";
import { WALKER_UPDATES as BIRD_UPDATES } from "./walkerTypes/birds.js";
import { WALKER_UPDATES as FROG_UPDATES } from "./walkerTypes/frogs.js";
import { WALKER_UPDATES as MAP_FLAG_UPDATES } from "./walkerTypes/mapFlags.js";
import { WALKER_UPDATES as PLAGUE_CITIZEN_UPDATES } from "./walkerTypes/plagueCitizen.js";
import { WALKER_UPDATES as HUNTER_UPDATES } from "./walkerTypes/hunters.js";
import "./walkerTypes/hunterSpear.js";
import { WALKER_UPDATES as PREDATOR_UPDATES } from "./walkerTypes/predators.js";
import { WALKER_UPDATES as STALKER_UPDATES } from "./walkerTypes/stalkers.js";
import { moveContact } from "./military/contact.js";
import { meleeTick, corpseWaitTick } from "./military/combat.js";
import { WALKER_UPDATES as FISHING_BOAT_UPDATES } from "./walkerTypes/fishingBoats.js";
import { WALKER_UPDATES as TRADER_UPDATES } from "./walkerTypes/traders.js";
import { WALKER_UPDATES as TRADE_SHIP_UPDATES } from "./walkerTypes/tradeShips.js";
import { DOCK_PUSHER_UPDATES } from "./walkerTypes/dockPushers.js";
import { beginNativeCycle } from "./natives.js";
import "./military/towerSentry.js";
import { FERRY_BOAT_TYPE, createFerryBoatUpdate, createFerryHooks, ferryRouteArrival } from "./ferry.js";
import { stepTraders as runTradersStep, yearlyTrade } from "./trade.js";
import { stepMonuments as runMonumentsStep, advancePyramidSpeedupCountdown } from "./monuments.js";
import { stepPyramidConstruction } from "./pyramidConstructionTick.js";
import { rebuildDestinationCounters } from "./destinationCounters.js";
import { publish, sortMessages } from "./cityMessages.js";
import { setTutorialFlag } from "./tutorialFlags.js";
import "./monumentWorkers.js"; /* registers the guild spawns of the walker generation */
import "./workCamp.js"; /* registers the work camp spawn of the walker generation */
import { checkMonumentCompletion } from "./monumentCompletion.js";
import { animateMonumentGroups } from "./monumentAnimation.js";
import { createCrtRandom } from "./random.js";
import { WALKER_UPDATES as GATHERER_UPDATES } from "./walkerTypes/gatherers.js";
import { WALKER_UPDATES as CRIME_UPDATES } from "./walkerTypes/crime.js";
import { WALKER_UPDATES as MUMMY_UPDATES } from "./walkerTypes/mummy.js";
import { updateImmigrant, updateEmigrant, updateHomeless } from "./migrantWalkers.js";
import { spawnWalkers } from "./walkerSpawn.js";
import "./storageWalkerSpawn.js"; /* registers the storage warehouseman spawn of the walker generation */
import "./shipyardRepair.js"; /* registers the shipwright step of the walker generation */
import { evolveHouses, decayHouseCulture, calculateHouseCulture, updateBuildingDesirability } from "./houseEvolve.js";
import { updateDesirabilityGrid } from "./desirability.js";
import { countActiveBuildings } from "./cultureCoverage.js";
import { updateServiceCoverage } from "./cultureRatings.js";
import { updateFlood, floodPredictionNotification, FloodState } from "./flood.js";
import "./industrySpawn.js"; /* registers the producer spawns of the walker generation */
import { flushFloodSurface } from "./floodWorld.js";
import { updateIndustry } from "./industry.js";
import { stepVegetationGrowth } from "./vegetationGrowth.js";
import { updateFire, updateBurningRuins } from "./fire.js";
import { stepLifecycle as runLifecycle } from "./lifecycle.js";
import * as cityPhases from "./cityPhases.js";
import * as cityPhasesB from "./cityPhasesB.js";
import { runEarthquakeSteps, runScenarioEvents } from "./events.js";
import { checkCityVictory as runVictoryCheck } from "./victory.js";
import { festivalMonthlyUpdate } from "./gods.js";
import {
  recordPopulationHistory, requestYearlyPopulationUpdate, updateFireDirection, updateHouseCrimeRisk, updateYearlyTradeStats,
} from "./calendarSteps.js";
import { runInvasionEvents } from "./military/invasionLaunch.js";
import { stepDebtBailout as runDebtBailout, stepDebtPenalty, payYearlyTribute } from "./debtSteps.js";
import { healRestingSoldiers, legionUpdate, setLegionMaximumWalkers, updateFormationDirections } from "./military/armyUpdate.js";
import { updateLegionPlaces } from "./fortLegion.js";
import { updateEnemyArmies } from "./military/enemyArmyPlan.js";
import { updateHerds } from "./herdUpdate.js";
import { WALKER_UPDATES as SOLDIER_UPDATES } from "./military/soldiers.js";
import { ENEMY_SOLDIER_UPDATES } from "./military/enemySoldiers.js";
import { decayServiceVisits } from "./serviceDecay.js";
import { updateTombMaterialRequests } from "./tombMaterials.js";
import { updateKingdomGroup } from "./kingdomGroup.js";
import { updateMonthlyMoraleDeployed, updateMoraleLive } from "./military/formationMorale.js";
import { updateRecruitType } from "./military/recruitment.js";
import { isEnemyCompany } from "./military/formations.js";
import { calculateFigures, stepSoldierStrengthTicks } from "./military/formationFigures.js";
import { BuildingType } from "./buildMenu.js";
import { updateRoadNetworks } from "./roadNetworks.js";
import { buildCitizenRouting, ensureRoutingGrids } from "./routingGrids.js";
import { updateKingdomAccess } from "./kingdomAccess.js";
import { stepLocusts, tickSoundCountdowns } from "./locusts.js";
import { updateUndoTimer } from "./undoTimer.js";
import { refreshDockWaterAccess } from "./dockAccess.js";
import { updateExportKeep } from "./exportKeep.js";

registerWalkerUpdate(migration.MigrantWalkerType.immigrant, updateImmigrant);
registerWalkerUpdate(migration.MigrantWalkerType.emigrant, updateEmigrant);
registerWalkerUpdate(migration.MigrantWalkerType.homeless, updateHomeless);
for (const [type, update] of Object.entries(CARGO_WALKER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(LABORER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(ENTERTAINER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(SERVICE_ROAMER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(CROSS_COUNTRY_ROAMER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(FIREMAN_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(MINOR_WALKER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(WATER_WALKER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(ENEMY_SHIP_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(HERD_ANIMAL_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(BIRD_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(ENEMY_SOLDIER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(FROG_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(MAP_FLAG_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(PLAGUE_CITIZEN_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(HUNTER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(PREDATOR_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(STALKER_UPDATES)) registerWalkerUpdate(Number(type), update);
setMoveContactHook(moveContact);
setGenericCombatHook((state, walker) => (walker.actionState === 5 ? meleeTick(state, walker) : corpseWaitTick(state, walker)));
for (const [type, update] of Object.entries(FISHING_BOAT_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(TRADER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(TRADE_SHIP_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(DOCK_PUSHER_UPDATES)) registerWalkerUpdate(Number(type), update);
registerWalkerUpdate(FERRY_BOAT_TYPE, createFerryBoatUpdate(createFerryHooks));
setRouteArrivalHook(ferryRouteArrival);
setTerrainCheckHook(checkNextTerrain);
for (const [type, update] of Object.entries(GATHERER_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(CRIME_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(MUMMY_UPDATES)) registerWalkerUpdate(Number(type), update);
for (const [type, update] of Object.entries(SOLDIER_UPDATES)) registerWalkerUpdate(Number(type), update);

export { SALARY_TREASURY_FLOOR, payMonthlyWages, payMonthlySalary } from "./finance.js";
/** Value of the temple god bonus after a decayed culture step of a Bast complex (TickPhases case 35). */
const TEMPLE_GOD_BONUS_VALUE = 10;
/** Value of the Osiris farm destruction flag while the flood destroys farms (SimulationTickRun). */
const OSIRIS_FARM_DESTRUCTION_PENDING = 2;
/** Last month index of a year (native: a month above 11 wraps). */
const LAST_MONTH_OF_YEAR = 11;
/** Months that set the city state word (DayTick: months 0 and 6). */
const CITY_STATE_WORD_MONTHS = Object.freeze([0, 6]);
/** Value written to the city state word at those months. */
const CITY_STATE_WORD_VALUE = 2;
/** Value of the monthly autosave setting that turns the autosave on (GameDayTick autosaveEnabled == 1). */
const MONTHLY_AUTOSAVE_ON = 1;
/** File the month-end autosave passes to the host (DayTick autosaveFile). */
const AUTOSAVE_FILE = "last.sav";

/* ---- Per-tick dispatcher (SimulationTickRun order) ---- */

/** Random generator step of the tick (RandomGeneratorAdvance, random.js). */
function advanceRandomGenerator(state) { state.rng?.advance(); }
/** Periods of the animation tick counters (AnimationTickCounters.c), in the native field order. */
const ANIMATION_COUNTER_PERIODS = Object.freeze({
  every4Ticks: 4, every8Ticks: 8, every16Ticks: 16, every24Ticks: 24, every32Ticks: 32,
  every64Ticks: 64, every128Ticks: 128, every256Ticks: 256, every384Ticks: 384, every768Ticks: 768,
});
/**
 * Animation tick counters (AnimationTickCountersAdvance): each counter counts up and returns to zero at its period.
 * @param {Object} state city state; the counters are kept in state.animationCounters
 */
function advanceAnimationCounters(state) {
  const counters = (state.animationCounters ??= {});
  for (const [name, period] of Object.entries(ANIMATION_COUNTER_PERIODS)) {
    const next = (counters[name] ?? 0) + 1;
    counters[name] = next >= period ? 0 : next;
  }
}
/**
 * Undo timer of the last construction (NativeUndo, MapUpdateUndoTimer; undoTimer.js).
 * @param {Object} state city state
 */
function reduceUndoTime(state) { updateUndoTimer(state); }
/**
 * Countdown of the flood city of player one (CityPlayerOneCountdownAdvance on players[1]): one step down while above zero.
 * @param {Object} state city state with cities
 */
export function advancePlayerOneCountdown(state) {
  const player = state.cities?.[1];
  if (player && player.floodCityCountdown > 0) player.floodCityCountdown -= 1;
}
/** Flood update of the tick (updateFloods, flood.js; game/simulation/FloodSimulation.c). */
function updateFloods(state) {
  if (state.rng) updateFlood(state);
  flushFloodSurface(state);
  /* SimulationTickRun: at the flood crest the pending Osiris farm destruction (value 2) ends. */
  if (state.flood?.state === FloodState.Crest && state.city?.osirisFloodDestroysFarms === OSIRIS_FARM_DESTRUCTION_PENDING) {
    state.city.osirisFloodDestroysFarms = 0;
  }
}
/**
 * Work-spot animation of the monuments (MonumentAnimateAll, monumentAnimation.js). Runs only when the city has a
 * registry in state.monumentAnimation; the scene scripts and the spot bindings are not registered yet.
 * @param {Object} state city state (monumentAnimation registry, walkers, crtRandom)
 */
function animateMonuments(state) {
  const registry = state.monumentAnimation;
  if (!registry) return;
  state.crtRandom ??= createCrtRandom(state.crtSeed ?? 0);
  animateMonumentGroups(registry, registry.scripts ?? [], state.walkers ?? [], state.crtRandom);
}
/** Earthquake step of every earthquake event (events.js; EarthquakeStep.c). */
function processEarthquakes(state) { runEarthquakeSteps(state); }
/** City victory and defeat check (victory.js; MissionEvaluateOutcomeLive); emits state.onEvent. */
function checkCityVictory(state) { runVictoryCheck(state); }

/* ---- Tick phase steps (TickStep enum, game/simulation/TickPhases.h) ---- */

/** TickStepGodsMood / GodsMoodStep (game/religion, phase 1); cityPhases.js. */
function stepGodsMood(state) { cityPhases.stepGodsMood(state); }
/** TickStepExportKeep (phase 2): the table of kept stock per resource (exportKeep.js; ExportKeep.c). */
function stepExportKeep(state) { updateExportKeep(state); }
/** TickStepDebtBailout (phase 4): bailout and debt warning (debtSteps.js; DebtBailout.c). */
function stepDebtBailout(state) { runDebtBailout(state); }
/**
 * Threat counts of the player legions (ArmyLegionUpdate): enemies, rioters and attacking natives of the city, and the
 * in-use enemy companies (state.formations).
 * @param {Object} state city state
 * @returns {{enemies: number, rioters: number, attackingNatives: number, enemyFormations: number}} threat counts
 */
function armyThreats(state) {
  let enemyFormations = 0;
  for (const f of state.formations) if (f && isEnemyCompany(f)) enemyFormations += 1;
  return {
    enemies: state.city.enemiesInCity ?? 0,
    rioters: state.city.rioters ?? 0,
    attackingNatives: state.city.attackingNatives ?? 0,
    enemyFormations,
  };
}
/**
 * TickStepArmies / ArmyUpdateAll (phases 5 and 29): the legion places, the recount, the facings and the healing at rest,
 * then in phase 5 (second 0) the monthly deployed morale, and in both phases the legion size, the player legions
 * (legionUpdate, with the city threats), the enemy companies and the herds.
 * @param {Object} state city state
 * @param {number} second 0 for phase 5, 1 for phase 29
 */
export function stepArmies(state, second) {
  if (state.formations?.length) {
    if (state.walkers) updateLegionPlaces(state);
    calculateFigures(state);
    if (state.walkers) {
      updateFormationDirections(state);
      healRestingSoldiers(state);
    }
    if (second === 0) updateMonthlyMoraleDeployed(state.formations);
    setLegionMaximumWalkers(state.formations);
    if (state.walkers) legionUpdate(state, armyThreats(state));
  }
  stepSoldierStrengthTicks(state);
  updateEnemyArmies(state);
  updateHerds(state);
}
/**
 * Recruit type of each legion at a fort (GenRecruitType; recruitment.js), for all forts at once. The walker generation
 * runs the same step per fort in building order (walkerSpawn.js SPECIAL_SPAWNS); this helper serves tests and tools.
 * @param {Object} state city state
 */
export function updateFortRecruitTypes(state) {
  if (!state.formations?.length || !state.buildings || !state.walkers) return;
  for (const building of state.buildings) {
    if (!building || building.buildingType !== BuildingType.Fort || !(building.formationId > 0)) continue;
    const legion = state.formations[building.formationId];
    if (legion) updateRecruitType(legion, building, state.walkers);
  }
}
/**
 * Phase 7: road regions of the city (TickStepRoadNetworks; roadNetworks.js).
 * @param {Object} state city state
 */
function stepRoadNetworks(state) { ensureRoutingGrids(state); updateRoadNetworks(state); }
/**
 * Phase 8: granary distribution candidates (GranarySupply.c). Port in food.js.
 * @param {Object} state city state
 */
function stepGranarySupply(state) { runGranarySupplyStep(state); }
/** TickStepFlagReset (phase 9); cityPhases.js. */
function stepFlagReset(state) { cityPhases.stepFlagReset(state); }
/** TickStepHighestIds (phase 10); cityPhasesB.js. */
function stepHighestIds(state) { cityPhasesB.stepHighestIds(state); }

/**
 * Phase 11: population is the sum of the age buckets and the highest population is kept.
 * Port of the inline case in game/simulation/TickPhases.c (RunPhase).
 * @param {Object} state city state
 */
function stepPopulationCensus(state) {
  const city = state.city;
  let total = 0;
  for (let i = 0; i < AGE_BUCKET_COUNT; i += 1) total = (total + city.peopleAtAge[i]) | 0;
  city.population = total;
  if (city.highestPopulation < total) city.highestPopulation = total;
}

/** TickStepHousesCovered (phase 12); cityPhases.js. */
function stepHousesCovered(state) { cityPhases.stepHousesCovered(state); }
/** TickStepWarehouseStock (phase 16); cityPhasesB.js. */
function stepWarehouseStock(state) { cityPhasesB.stepWarehouseStock(state); }
/**
 * Phase 17: granary and house food totals (FoodSupply.c). Port in food.js.
 * @param {Object} state city state
 */
function stepFood(state) { runFoodStep(state); }
/** TickStepWorkshopStock (phase 18); cityPhasesB.js. */
function stepWorkshopStock(state) { cityPhasesB.stepWorkshopStock(state); }
/**
 * Dock water access (TickStepDockWater, phase 19; dockAccess.js).
 * @param {Object} state city state
 */
function stepDockWater(state) { refreshDockWaterAccess(state); }
/** Workshop and raw-material production (TickStepProduction, phase 20; industry.js). */
function stepProduction(state) { updateIndustry(state); }
/**
 * Vegetation regrowth and the gatherer search (TickStepVegetation, phase 20; vegetationGrowth.js).
 * @param {Object} state city state
 */
function stepVegetation(state) { stepVegetationGrowth(state); }
/**
 * Phase 21: kingdom entry flood and house road access (TickStepKingdomAccess; kingdomAccess.js).
 * @param {Object} state city state
 */
function stepKingdomAccess(state) { updateKingdomAccess(state); }
/** TickStepHousingCapacity (phase 22); migration.js. */
function stepHousingCapacity(state) { migration.stepHousingCapacity(state); }
/** TickStepMigration (phase 23); migration.js. */
function stepMigration(state) { migration.stepMigration(state); }
/** TickStepOvercrowding (phase 24); migration.js. */
function stepOvercrowding(state) { migration.stepOvercrowding(state); }
/**
 * Phase 25: worker demand per category (Labor.c). Port in labor.js.
 * @param {Object} state city state
 */
function stepLaborDemand(state) { runLaborDemandStep(state); }
/**
 * Phase 25: allocation of the workers and the senate unemployment (LaborUnemployment.c). Port in labor.js.
 * @param {Object} state city state
 */
function stepUnemployment(state) { runLaborUnemploymentStep(state); }
/**
 * Phase 25: labour share per building (Labor.c). Port in labor.js.
 * @param {Object} state city state
 */
function stepLaborShares(state) { runLaborSharesStep(state); }
/**
 * Phase 25: workers assigned to the buildings (Labor.c). Port in labor.js.
 * @param {Object} state city state
 */
function stepLaborAssign(state) { runLaborAssignStep(state); }
/** TickStepWaterLifts (phase 27): lift intakes, canal irrigation and canal water images (waterLifts.js). */
function stepWaterLifts(state) { runWaterLiftsStep(state); }
/** TickStepWaterAccess (phase 28); cityPhasesB.js. */
function stepWaterAccess(state) { cityPhasesB.stepWaterAccess(state); }
/** Walker generation and farm harvest deliveries (TickStepWalkerGeneration, phase 31). */
function stepWalkerGeneration(state) {
  if (state.grids) spawnWalkers(state);
}
/** Trade tick (TickStepTraders, phase 32; trade.js): the trade hooks and the land caravan spawn (tradeSpawn.js). */
function stepTraders(state) { runTradersStep(state); }
/** Completion of one ready monument per tick (TickStepMonuments, phase 32; monuments.js). */
function stepMonuments(state) { runMonumentsStep(state); checkMonumentCompletion(state); }
/** Active building counts of the venues and houses (TickStepBuildingCounts, phase 33; partial, see cultureCoverage.js). */
function stepBuildingCounts(state) { countActiveBuildings(state); }
/** Service coverage percentages (TickStepServiceCoverage, phase 33; CityUpdateServiceCoverage, see cultureRatings.js). */
function stepServiceCoverage(state) { updateServiceCoverage(state); }
/** TickStepMoneyValues (phase 34); cityPhases.js. */
function stepMoneyValues(state) { cityPhases.stepMoneyValues(state); }
/** House culture decay (TickStepCultureDecay, phase 35; HouseDecayCulture lowers every access cell by one). */
function stepCultureDecay(state) {
  const city = state.city;
  const type = state.buildings[city.templeComplexBuildingId]?.buildingType;
  const bast = type === BuildingType.TempleBast || type === BuildingType.TempleComplexBast;
  if (!city.templeComplexPlaced || !bast) {
    decayHouseCulture(state);
  } else if ((city.templeGodBonus ?? 0) === 0) {
    decayHouseCulture(state);
    city.templeGodBonus = TEMPLE_GOD_BONUS_VALUE;
  } else {
    city.templeGodBonus = 0;
  }
}
/** House culture access (TickStepHouseCulture, phase 36): entertainment, education, health and god counts. */
function stepHouseCulture(state) { calculateHouseCulture(state, state.venueCoverage ?? []); }
/** Desirability grid from the buildings and the terrain (TickStepDesirabilityBuildings and Terrain, phase 37; desirability.js). */
function stepDesirability(state) { updateDesirabilityGrid(state); }
/** Desirability of every building from the grid and the elevation (TickStepBuildingDesirability, phase 38). */
function stepBuildingDesirability(state) {
  updateBuildingDesirability(state, { desirability: state.desirabilityGrid ?? [], elevation: state.grids?.elevation ?? [] });
}
/** House evolution (TickStepHouseEvolve, phase 39; houseEvolve.js). */
function stepHouseEvolve(state) { if (state.grids) evolveHouses(state, state.evolveContext ?? {}); }
/** Removal of deleted buildings and rubble (TickStepLifecycle, phase 40; lifecycle.js). */
function stepLifecycle(state) { if (state.grids) runLifecycle(state, state.lifecycleContext ?? null); }
/** Burning ruins (TickStepBurningRuins, phase 43; fire.js). */
function stepBurningRuins(state) { if (state.rng) updateBurningRuins(state); }
/** Fire and collapse risk (TickStepFireDamage, phase 44; fire.js). */
function stepFireDamage(state) { if (state.rng && state.grids?.random) updateFire(state); }
/** TickStepCriminals (phase 45); cityPhases.js. */
function stepCriminals(state) { cityPhases.stepCriminals(state); }
/** Service visit decay every twenty ticks (TickStepServiceDecay, phase 45; serviceDecay.js). */
function stepServiceDecay(state) { decayServiceVisits(state); }
/** TickStepResetCounters (phase 47); cityPhases.js. */
function stepResetCounters(state) { cityPhases.stepResetCounters(state); }
/** TickStepTaxCollectorDecay (phase 48); cityPhases.js. */
function stepTaxCollectorDecay(state) { cityPhases.stepTaxCollectorDecay(state); }
/** TickStepEntertainment (phase 49); cityPhasesB.js. */
function stepEntertainment(state) { cityPhasesB.stepEntertainment(state); }
/**
 * Pyramid construction step of the speedup (TickStepPyramids, native PyramidConstructionTick): every pyramid lays one
 * block or complex temple piece, or levels one corner (pyramidConstructionTick.js).
 * @param {Object} state city state
 */
function stepPyramids(state) { stepPyramidConstruction(state); }

/**
 * Runs the update of the current tick phase (RunPhase in TickPhases.c).
 * @param {Object} state city state
 */
function runTickPhase(state) {
  switch (state.tick) {
    case 1: stepGodsMood(state); break;
    case 2: stepExportKeep(state); break;
    case 3: state.phaseFlag = 1; break;
    case 4: stepDebtBailout(state); break;
    case 5: stepArmies(state, 0); break;
    case 7: stepRoadNetworks(state); break;
    case 8: stepGranarySupply(state); break;
    case 9: stepFlagReset(state); break;
    case 10: stepHighestIds(state); break;
    case 11: stepPopulationCensus(state); break;
    case 12: stepHousesCovered(state); break;
    case 16: stepWarehouseStock(state); break;
    case 17: stepFood(state); break;
    case 18: stepWorkshopStock(state); break;
    case 19: stepDockWater(state); break;
    case 20: stepProduction(state); stepVegetation(state); break;
    case 21: stepKingdomAccess(state); break;
    case 22: stepHousingCapacity(state); break;
    case 23: stepMigration(state); break;
    case 24: stepOvercrowding(state); break;
    case 25:
      stepLaborDemand(state);
      stepUnemployment(state);
      stepLaborShares(state);
      stepLaborAssign(state);
      break;
    case 27: stepWaterLifts(state); break;
    case 28: stepWaterAccess(state); break;
    case 29: stepArmies(state, 1); break;
    case 30: state.phaseFlag = 1; break;
    case 31: stepWalkerGeneration(state); break;
    case 32: stepTraders(state); stepMonuments(state); break;
    case 33: stepBuildingCounts(state); stepServiceCoverage(state); break;
    case 34: stepMoneyValues(state); break;
    case 35: stepCultureDecay(state); break;
    case 36: stepHouseCulture(state); break;
    case 37: stepDesirability(state); break;
    case 38: stepBuildingDesirability(state); break;
    case 39: stepHouseEvolve(state); break;
    case 40: stepLifecycle(state); break;
    case 43: stepBurningRuins(state); break;
    case 44: stepFireDamage(state); break;
    case 45: stepCriminals(state); stepServiceDecay(state); break;
    case 47: stepResetCounters(state); break;
    case 48: stepTaxCollectorDecay(state); break;
    case 49: stepEntertainment(state); break;
    default: break;
  }
}

/* ---- Finance and ratings (ported in finance.js and ratings.js) ---- */

/**
 * Daily sentiment on days 0 and 8 (DayStepSentiment, sentiment.js); on day 8 the flood prediction follows
 * (DayStepFloodPrediction, floodPredictionNotification in flood.js).
 * @param {Object} state city state
 */
function dailySentiment(state) {
  runSentimentStep(state);
  if (state.day === 8) floodPredictionNotification(state);
}
/**
 * Daily house crime risk (DayStepHousePopulation, calendarSteps.js).
 * @param {Object} state city state
 */
function dailyHousePopulation(state) { updateHouseCrimeRisk(state); }

/** Tutorial flag bytes the day tick reads (native DayTickContext tutorialA, tutorialB and tutorialC). */
const DayTutorialFlag = Object.freeze({ fire: 0, food: 1, healthcare: 6 });
/** Population from which the day tick sets the food tutorial (native DayTick). */
const FOOD_TUTORIAL_POPULATION = 150;
/** Health message the day tick posts with the healthcare tutorial (native MessageHealth). */
const MESSAGE_HEALTH = 318;

/**
 * Tutorial checks of the day tick after the house population step (native DayTick): the fire and healthcare tutorials
 * latch once with an event popup (the healthcare one also posts the health message), and a city of 150 people with the
 * food tutorial unset gets it, which unlocks the food buildings of the first mission.
 * @param {Object} state city state with city, tutorialFlags and cityMessages
 * @returns {void}
 */
function dailyTutorials(state) {
  const city = state.city;
  const flags = state.tutorialFlags ?? [];
  if (!city) return;
  if (flags[DayTutorialFlag.fire] && !city.tutorialActiveA) {
    city.tutorialActiveA = 1;
    state.eventPopup = 1;
  }
  if (flags[DayTutorialFlag.healthcare] && !city.tutorialActiveB) {
    city.tutorialActiveB = 1;
    state.eventPopup = 1;
    if (state.cityMessages) publish(state, MESSAGE_HEALTH);
  }
  if (!flags[DayTutorialFlag.food] && (city.population ?? 0) >= FOOD_TUTORIAL_POPULATION) {
    setTutorialFlag(state, DayTutorialFlag.food);
  }
}
/**
 * Monthly counters reset at the start of the month end (GameDayTick): the newcomers of the month move to the previous
 * month, the crime level and the criminal count are cleared and the months since the last festival go up by one.
 * @param {Object} state city state with the city record
 */
function monthlyCounterReset(state) {
  const city = state.city;
  city.migrationNewcomersPrevious = city.migrationNewcomers | 0;
  city.migrationNewcomers = 0;
  city.crimeLevel = 0;
  city.criminals = 0;
  city.monthsSinceFestival = ((city.monthsSinceFestival ?? 0) + 1) | 0;
}
/**
 * Health rating step of the month end (DayStepHealthRating, health.js with the disease roll, the plague countdown and the disease messages).
 * @param {Object} state city state
 */
function monthlyHealth(state) { runHealthStep(state); }
/**
 * House food consumption (DayStepHouseFood, food.js) and the formation morale (DayStepMorale, formationMorale.js).
 * @param {Object} state city state
 */
function monthlyFoodStep(state) { runHouseFoodStep(state); }
/**
 * Counts the message delays down (DayStepMessageDelays, NativePositiveCountersDecrement): every positive counter of the 20
 * goes down by one.
 * @param {Object} state city state with messageDelays
 */
function decrementMessageDelays(state) {
  const delays = state.messageDelays;
  if (!delays) return;
  for (let slot = 0; slot < delays.length; slot++) if (delays[slot] > 0) delays[slot] -= 1;
}
/**
 * Formation morale step of the month end (DayStepMorale).
 * @param {Object} state city state
 */
function monthlyMorale(state) { if (state.formations?.length) updateMoraleLive(state.formations); }
/**
 * Survival countdown (DayStepSurvivalCountdown, ActiveCounterStep): while the player's countdown is active its value
 * goes down by one every month (the native value wraps as an unsigned 32-bit count, read back as signed).
 * @param {Object} state city state with city.countdownActive and city.countdownValue
 */
function stepSurvivalCountdown(state) {
  const city = state.city;
  if (city?.countdownActive) city.countdownValue = (city.countdownValue - 1) | 0;
}
/**
 * Monthly debt penalty (DayStepDebt, debtSteps.js) and the trade statistics (DayStepTradeStats, calendarSteps.js).
 * @param {Object} state city state
 */
function monthlyDebtAndTradeStats(state) {
  stepDebtPenalty(state);
  updateYearlyTradeStats(state);
}
/**
 * Monthly invasion pass (DayStepInvasions, invasionLaunch.js), the scenario event pass (DayStepEvents; events.js) and
 * the survival countdown (DayStepSurvivalCountdown).
 * @param {Object} state city state
 */
function monthlyInvasionsAndEvents(state) {
  runInvasionEvents(state);
  runScenarioEvents(state);
  stepSurvivalCountdown(state);
}
/**
 * Month steps after the month increment (DayStepLocusts, DayStepTombMaterials): the locust start reads the new month,
 * which is 12 at a year end.
 * @param {Object} state city state
 */
function monthlyAfterIncrement(state) {
  stepLocusts(state);
  rebuildDestinationCounters(state);
  updateTombMaterialRequests(state);
}
/**
 * Yearly steps of the year wrap in the native order (GameDayTick, DayStepYearHousePopulation to DayStepFireDirection):
 * the house population request, the tax and finance rollovers (finance.js), the tribute, the yearly trade reset
 * (trade.js) and the fire direction (calendarSteps.js).
 * @param {Object} state city state
 */
function runYearlySteps(state) {
  requestYearlyPopulationUpdate(state);
  rolloverYearlyFinance(state);
  payYearlyTribute(state);
  yearlyTrade(state);
  updateFireDirection(state);
}
/**
 * Monthly autosave of the month end (GameDayTick): when no save has been done this year (autosaveDone, cleared at the year
 * wrap) and the monthly autosave setting is 1, the host hook state.autosave is called with the native file name. The hook
 * is a host service (native WindowsSimulationBindAutosave); without it nothing is written.
 * @param {Object} state city state with hostSettings.monthlyAutosave and the optional autosave hook
 * @returns {void}
 */
function runMonthlyAutosave(state) {
  if ((state.autosaveDone ?? 0) === 0 && state.hostSettings?.monthlyAutosave === MONTHLY_AUTOSAVE_ON) {
    state.autosave?.(AUTOSAVE_FILE);
  }
}
/**
 * Map refresh of the month end (GameDayTick): the water images of the whole map (refreshWater, MapRefreshWater) and the
 * citizen routing grid built anew with its bridge and ferry links (DayStepLandRoutes, MapRoutingInitializeCitizen).
 * @param {Object} state city state with the optional waterRefresh hook and the grids
 * @returns {void}
 */
function monthlyMapRefresh(state) {
  state.waterRefresh?.(state);
  if (state.grids?.terrain && state.grids.buildingIds) buildCitizenRouting(state);
}
/**
 * Monthly population history (DayStepPopulationHistory, calendarSteps.js) and the festival month step
 * (DayStepFestivals, gods.js).
 * @param {Object} state city state
 */
function monthlyTail(state) { recordPopulationHistory(state); festivalMonthlyUpdate(state); }

/**
 * Monthly taxes of the day step (DayStepTaxes): collection from the house tax table and the treasury update.
 * @param {Object} state city state
 */
function monthlyTaxes(state) {
  collectMonthlyTaxes(state, state.houseTaxMultipliers);
}

/**
 * Monthly interest of the day step (DayStepInterest): interest on a negative treasury, Ra group reduction.
 * The Ra group flag comes from state.raTempleComplex (hostConfig.js: BuildingGroupIndex of the temple complex building).
 * @param {Object} state city state with scenario.debtInterestRate
 */
function monthlyInterest(state) {
  payMonthlyInterest(state, {
    interestRate: state.scenario?.debtInterestRate ?? 0,
    raTempleComplex: state.raTempleComplex === true,
  });
}

/**
 * Runs the day step (GameDayTick order): day and month finance, the rating and calendar updates, the events.
 * Emits newMonth at every month end and newYear at the year end, then newDay.
 * @param {Object} state city state
 */
export function runDayStep(state) {
  const monthEnded = advanceDay(state);
  if (monthEnded) {
    monthlyCounterReset(state);
    monthlyHealth(state);
    monthlyTaxes(state);
    payMonthlyWages(state);
    monthlyInterest(state);
    payMonthlySalary(state);
    monthlyDebtAndTradeStats(state);
    monthlyFoodStep(state);
    monthlyInvasionsAndEvents(state);
    monthlyMorale(state);
    decrementMessageDelays(state);
    state.roadRefresh?.(state); // DayStepRoads (MapRefreshRoads): roads turn paved or dirt with the desirability
    monthlyMapRefresh(state);
    if (state.cityMessages) sortMessages(state.cityMessages);
    state.month += 1;
    monthlyAfterIncrement(state);
    const yearEnded = state.month > LAST_MONTH_OF_YEAR;
    if (!yearEnded) {
      updateRatings(state, { yearly: false, hooks: state.ratingHooks });
    } else {
      state.month = 0;
      state.autosaveDone = 0;
      advanceYear(state);
      if (state.undoTimer) state.undoTimer.mode = 0; // The year wrap clears the undo available cell.
      runYearlySteps(state);
      updateRatings(state, { yearly: true, hooks: state.ratingHooks });
      updateKingdomGroup(state);
    }
    if (CITY_STATE_WORD_MONTHS.includes(state.month)) {
      state.city.cityStateWord = CITY_STATE_WORD_VALUE;
    }
    monthlyTail(state);
    runMonthlyAutosave(state);
    emitCalendarEvent(state, "newMonth", { month: state.month, year: state.year });
    if (yearEnded) emitCalendarEvent(state, "newYear", { year: state.year });
  }
  dailySentiment(state);
  dailyHousePopulation(state);
  dailyTutorials(state);
  emitCalendarEvent(state, "newDay", { day: state.day, month: state.month, year: state.year, totalDays: state.totalDays });
}

/** Map column bound and the two columns of the sweep front strip (native CityTickPhase: 228, 229 and 230 minus the column). */
const SWEEP_COLUMN_LIMIT = 228;
const SWEEP_STRIP_LEFT = 229;
const SWEEP_STRIP_RIGHT = 230;
/** Walker type of the fish shoals (walker/WalkerTypeIds.h FishWalker). */
const FISH_WALKER_TYPE = 95;

/**
 * Advances the map sweep of the river of blood (native CityTickPhase sweep branch). While it runs, the water and marsh
 * images of the two-column strip at the front are rewritten; when it ends, the whole map is rewritten and every fish
 * shoal is attached to its tile again (when the city has a tile chain). The image rewrites go through state.sweepRefresh(state, rect), with rect in map
 * tiles ({left, top, right, bottom}) or null for the whole map; without the hook only the countdown runs.
 * @param {Object} state city state with sweepCountdown, sweepTotal, mapWidth, mapHeight and walkers
 * @returns {void}
 */
export function advanceMapSweep(state) {
  if ((state.sweepCountdown ?? 0) <= 0) return;
  // The chain is built (on first use) while the sweep still runs, so the shoals are not on it yet.
  const chain = ensureTileChain(state);
  state.sweepCountdown -= 1;
  if (state.sweepCountdown === 0) {
    state.sweepRefresh?.(state, null);
    for (const walker of chain ? state.walkers : []) {
      if (walker && walker.id > 0 && walker.state !== WalkerState.Unused && walker.type === FISH_WALKER_TYPE) attachToTile(chain, walker);
    }
  } else {
    const column = Math.trunc(((state.sweepTotal ?? 0) - state.sweepCountdown) / 2);
    if (column < SWEEP_COLUMN_LIMIT) {
      state.sweepRefresh?.(state, {
        left: SWEEP_STRIP_LEFT - column, top: 0, right: SWEEP_STRIP_RIGHT - column, bottom: (state.mapHeight ?? 0) - 1,
      });
    }
  }
}

/**
 * City tick dispatcher: runs the current phase, the sound and sweep countdowns, advances the tick counter and
 * runs the day step after the last phase, then the pyramid step while it is active (CityTickPhase).
 * @param {Object} state city state
 */
export function cityTickPhase(state) {
  runTickPhase(state);
  advanceMapSweep(state);
  advancePyramidSpeedupCountdown(state);
  tickSoundCountdowns(state);
  if (advanceTickCounter(state)) runDayStep(state);
  if (state.pyramidSpeedupActive) stepPyramids(state);
}

/**
 * Advances the simulation by one tick in the native order of SimulationTickRun.
 * The city phases run unless the flood event suppresses them (state.suppressFloodEvent).
 * @param {Object} state city state created by createCityState
 */
export function advanceTick(state) {
  advanceRandomGenerator(state);
  advanceAnimationCounters(state);
  reduceUndoTime(state);
  if ((state.suppressFloodEvent ?? 0) === 0) {
    cityTickPhase(state);
    advancePlayerOneCountdown(state);
    updateFloods(state);
  }
  beginNativeCycle(state);
  updateWalkers(state);
  animateMonuments(state);
  processEarthquakes(state);
  checkCityVictory(state);
}
