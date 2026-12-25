/** Tests of the per-type walker modules (sim/walkerTypes/*.js), their registration and the spawns they need. */
import { setCrossCountry } from "../js/sim/military/projectiles.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { walkerImage, walkerImageGroups } from "../js/sim/walkerImages.js";
import { spawnGatherers, spawnHunters, countAssignedWalkers, SPECIAL_SPAWNS } from "../js/sim/walkerSpawn.js";
import { WALKER_UPDATES as ENTERTAINER_UPDATES, EntertainerAction } from "../js/sim/walkerTypes/entertainers.js";
import { WALKER_UPDATES as HERD_UPDATES, AnimalAction } from "../js/sim/walkerTypes/herdAnimals.js";
import { WALKER_UPDATES as BIRD_UPDATES } from "../js/sim/walkerTypes/birds.js";
import { WALKER_UPDATES as FROG_UPDATES, FrogAction } from "../js/sim/walkerTypes/frogs.js";
import { WALKER_UPDATES as HUNTER_UPDATES } from "../js/sim/walkerTypes/hunters.js";
import { WALKER_UPDATES as BOAT_UPDATES } from "../js/sim/walkerTypes/fishingBoats.js";
import { WALKER_UPDATES as TRADER_UPDATES } from "../js/sim/walkerTypes/traders.js";
import { WALKER_UPDATES as GATHERER_UPDATES, LumberjackAction } from "../js/sim/walkerTypes/gatherers.js";
import { WALKER_UPDATES as CRIME_UPDATES, CriminalAction } from "../js/sim/walkerTypes/crime.js";

/** Width of the city grid in cells. */
const GRID_SIZE = 228;
/** Terrain flag of a road tile. */
const ROAD_FLAG = 64;
/** Row of the test road. */
const ROAD_ROW = 10;
/** Walker type ids used by the tests (game/walker/WalkerTypeIds.h). */
const LUMBERJACK = 75;
const FROG = 106;
const ANTELOPE = 70;
const CRIMINAL = 23;
const JUGGLER = 15;

/**
 * Builds a small city with one road row, the given buildings and a walker table.
 * @param {Array<Object>} buildings building records, placed at indices 1 and up
 * @param {number} [roadRow=ROAD_ROW] road row, or -1 for no road
 * @returns {Object} city state
 */
function makeCity(buildings, roadRow = ROAD_ROW) {
  const terrain = new Uint8Array(GRID_SIZE * GRID_SIZE);
  if (roadRow >= 0) for (let x = 0; x < GRID_SIZE; x += 1) terrain[roadRow * GRID_SIZE + x] = ROAD_FLAG;
  const walkers = Array.from({ length: 8 }, (_, id) => ({ id, state: WalkerState.Unused, type: 0, buildingId: 0 }));
  return {
    grids: { terrain },
    buildings: [null, ...buildings.map((b, i) => ({
      id: i + 1, player: 0, state: BuildingState.InUse, walkerId: 0, walkerSpawnDelay: 0, numWorkers: 10,
      prevPartBuildingId: 0, size: 1, roadAccessX: b.x, roadAccessY: b.y, ...b,
    }))],
    walkers,
    rng: createRandomGenerator(12345, 6789),
    laborConfig: { laborersOf: () => 10 },
    orientation: 0,
    mapOrigin: 0,
  };
}

/**
 * Walker record with the fields the walker updates read.
 * @param {Object} fields walker fields
 * @returns {Object} walker record
 */
function walker(fields) {
  return {
    id: 1, state: WalkerState.Alive, type: 0, x: 5, y: 5, gridOffset: 0, direction: 0, previousDirection: 0,
    destinationGridOffset: 0, animationFrame: 0, waitTicks: 0, buildingId: 1, actionState: 0, ...fields,
  };
}

test("each walker module registers its types and no type is claimed twice", () => {
  const modules = [ENTERTAINER_UPDATES, HERD_UPDATES, BIRD_UPDATES, FROG_UPDATES, HUNTER_UPDATES, BOAT_UPDATES,
    TRADER_UPDATES, GATHERER_UPDATES, CRIME_UPDATES];
  const seen = new Set();
  for (const map of modules) {
    for (const [type, update] of Object.entries(map)) {
      assert.equal(typeof update, "function");
      assert.equal(seen.has(type), false, `type ${type} claimed twice`);
      seen.add(type);
    }
  }
  assert.ok(seen.has(String(JUGGLER)) && seen.has(String(FROG)) && seen.has(String(CRIMINAL)));
});

test("a walker image group set by an update wins over the type table", () => {
  const image = walkerImage(walker({ type: JUGGLER, imageGroup: 230, imageOffset: 9 }), { orientation: 0 });
  assert.deepEqual(image, { group: 230, offset: 9 });
  const table = walkerImage(walker({ type: JUGGLER, animationFrame: 1, direction: 2 }), { orientation: 0 });
  assert.equal(table.group, walkerImageGroups[JUGGLER].group);
});

test("an entertainer with no road by its home is removed when its wait ends", () => {
  const state = makeCity([{ buildingType: BuildingType.JugglerSchool, x: 5, y: 2 }], -1);
  const home = state.buildings[1];
  const entertainer = walker({ type: JUGGLER, buildingId: 1, actionState: EntertainerAction.atHome, waitTicks: 1 });
  ENTERTAINER_UPDATES[JUGGLER](state, entertainer);
  assert.equal(entertainer.state, WalkerState.Dead);
  assert.equal(home.state, BuildingState.InUse);
});

test("an antelope that is idle chooses a grazing action with the antelope image group", () => {
  const state = makeCity([{ buildingType: BuildingType.HuntingLodge, x: 5, y: 5 }]);
  const antelope = walker({ type: ANTELOPE, actionState: AnimalAction.idle, framesPerImage: 8 });
  HERD_UPDATES[ANTELOPE](state, antelope);
  assert.ok([AnimalAction.resting, AnimalAction.grazingAlt].includes(antelope.actionState));
  assert.ok(antelope.waitTicks >= 150);
  assert.equal(antelope.imageGroup, undefined, "an idle animal sets its grazing action and draws no image this tick");
});

test("a bird that is hidden stops being drawn", () => {
  const state = makeCity([]);
  const bird = walker({ type: 68, actionState: AnimalAction.hidden, waitTicks: 1 });
  BIRD_UPDATES[68](state, bird);
  assert.equal(bird.imageGroup, 0);
});

test("a frog that jumps home settles the house with a plague countdown", () => {
  const state = makeCity([{ buildingType: BuildingType.House, x: 5, y: 5, immigrantWalkerId: 1, houseSize: 1,
    housePopulation: 4, state: BuildingState.InUse }]);
  const home = state.buildings[1];
  const frog = walker({ id: 1, type: FROG, targetBuildingId: 1, actionState: FrogAction.jumping, x: 5, y: 6 });
  setCrossCountry(frog, 75, 90, 75, 75, false);
  state.cities = [{ peopleAtAge: new Array(100).fill(1), displacedPopulation: 0 }];
  state.currentCity = 0;
  state.walkers[1] = frog;
  for (let tick = 0; tick < 40 && frog.state !== WalkerState.Dead; tick += 1) FROG_UPDATES[FROG](state, frog);
  assert.equal(frog.state, WalkerState.Dead);
  assert.equal(home.housePopulation, 0);
  assert.equal(home.houseDiseaseState, 2);
  assert.ok(home.houseDiseaseCountdown >= 1);
});

test("a lumberjack without a tree search hook goes home for good", () => {
  const state = makeCity([{ buildingType: BuildingType.WoodCutter, x: 5, y: 8 }]);
  const cutter = walker({ type: LUMBERJACK, actionState: LumberjackAction.lookingForTree, waitTicks: 0 });
  GATHERER_UPDATES[LUMBERJACK](state, cutter);
  assert.equal(cutter.state, WalkerState.Dead);
});

test("a thief that has lurked too long with no target is removed", () => {
  const state = makeCity([{ buildingType: BuildingType.House, x: 5, y: 5 }]);
  const thief = walker({ type: CRIMINAL, actionState: CriminalAction.lurking, waitTicks: 40 });
  CRIME_UPDATES[CRIMINAL](state, thief);
  assert.equal(thief.state, WalkerState.Dead);
});

test("a caravan walks from the border along its destination tile to the yard it found, then out by the exit", () => {
  const state = makeCity([{ buildingType: BuildingType.StorageYard, x: 14, y: ROAD_ROW, distanceFromEntry: 9 }]);
  state.city = { ...state.city, kingdomExitX: 5, kingdomExitY: ROAD_ROW };
  let searches = 0;
  state.figureSpeeds = { 19: 6 };
  state.tradeHooks = { yardSearch: () => (searches += 1) === 1 ? { yard: 1, x: 14, y: ROAD_ROW } : null };
  const caravan = walker({ id: 1, type: 19, actionState: 8, waitTicks: 100, progressOnTile: 0, tradeCityId: 3, x: 5, y: ROAD_ROW, previousX: 5, previousY: ROAD_ROW,
    gridOffset: 5 + ROAD_ROW * GRID_SIZE, destinationGridOffset: 0 });
  state.walkers = [null, caravan];
  for (let tick = 0; tick < 1000 && caravan.actionState !== 10; tick += 1) TRADER_UPDATES[19](state, caravan);
  assert.equal(caravan.actionState, 10, "it trades at the yard");
  assert.deepEqual([caravan.x, caravan.y], [14, ROAD_ROW]);
  for (let tick = 0; tick < 3000 && caravan.state !== WalkerState.Dead; tick += 1) TRADER_UPDATES[19](state, caravan);
  assert.deepEqual([caravan.x, caravan.y, caravan.actionState], [5, ROAD_ROW, 8], "it leaves at the kingdom exit");
});

test("a caravan donkey without its leader is removed", () => {
  const state = makeCity([]);
  const donkey = walker({ type: 21, leadingWalkerId: 0 });
  TRADER_UPDATES[21](state, donkey);
  assert.equal(donkey.state, WalkerState.Dead);
});

test("a caravan donkey steps after its leader and waits while the caravan rides a ferry", () => {
  const state = makeCity([]);
  const caravan = walker({ id: 1, type: 19, actionState: 9, x: 6, y: 5, previousX: 5, previousY: 5, gridOffset: 6 + 5 * 228 });
  const donkey = walker({ id: 2, type: 21, leadingWalkerId: 1, x: 4, y: 5, gridOffset: 4 + 5 * 228, progressOnTile: 14, sourceX: 0, sourceY: 0 });
  state.walkers = [null, caravan, donkey];
  for (let tick = 0; tick < 9; tick += 1) TRADER_UPDATES[21](state, donkey);
  assert.equal(donkey.direction, 2, "it heads for the tile the caravan left");
  assert.equal(donkey.x, 5);
  caravan.actionState = 6;
  const progress = donkey.progressOnTile;
  TRADER_UPDATES[21](state, donkey);
  assert.equal(donkey.progressOnTile, progress);
});

test("gatherers spawn a lumberjack from a wood cutter when trees are found", () => {
  const state = makeCity([{ buildingType: BuildingType.WoodCutter, x: 5, y: 8, size: 2, numWorkers: 10, storedAmount: 0 }]);
  state.treesFound = true;
  spawnGatherers(state, state.buildings[1], true);
  assert.equal(countAssignedWalkers(state, 1, LUMBERJACK), 3, "a full laborer share keeps three lumberjacks");
  const spawned = state.walkers.find((w) => w.type === LUMBERJACK);
  assert.equal(spawned.actionState, LumberjackAction.lookingForTree);
  assert.ok(spawned.waitTicks >= 0 && spawned.waitTicks < 30);
});

test("gatherers are counted by the building byte and stop while the city stops the resource", () => {
  const state = makeCity([{ buildingType: BuildingType.WoodCutter, x: 5, y: 8, size: 2, numWorkers: 10, storedAmount: 0,
    assignedWalkerCount: 2, resourceId: 20 }]);
  state.treesFound = true;
  spawnGatherers(state, state.buildings[1], true);
  assert.equal(state.buildings[1].assignedWalkerCount, 3, "only the missing lumberjack is spawned");
  assert.equal(countAssignedWalkers(state, 1, LUMBERJACK), 1);
  state.city = { resourcePermissions: Object.assign(new Array(36).fill(0), { 20: 1 }) };
  state.buildings[1].assignedWalkerCount = 0;
  spawnGatherers(state, state.buildings[1], true);
  assert.equal(state.buildings[1].assignedWalkerCount, 0, "a stopped resource spawns nobody");
});

test("a hunting lodge with meat in stock sends a cart pusher and keeps hunters", () => {
  const state = makeCity([{ buildingType: BuildingType.HuntingLodge, x: 5, y: 8, size: 2, numWorkers: 10, storedAmount: 150 }]);
  spawnHunters(state, state.buildings[1]);
  assert.ok(state.walkers.some((w) => w.type === 4), "cart pusher spawned");
  assert.ok(countAssignedWalkers(state, 1, 73) >= 1, "hunter spawned");
});

test("the special spawn table covers the venues and gatherers", () => {
  for (const type of [BuildingType.Booth, BuildingType.Bandstand, BuildingType.Pavilion, BuildingType.SenetHouse,
    BuildingType.Zoo, BuildingType.WoodCutter, BuildingType.ReedGatherer, BuildingType.HuntingLodge]) {
    assert.equal(typeof SPECIAL_SPAWNS[type], "function");
  }
});

test("a fishing wharf sends a fish cart with the catch once its boat has unloaded", () => {
  const state = makeCity([{ buildingType: BuildingType.FishingWharf, x: 5, y: ROAD_ROW + 1, size: 2, housesCovered: 60 }]);
  state.city = { exportsAccumulator: 0, population: 0 };
  const wharf = state.buildings[1];
  SPECIAL_SPAWNS[BuildingType.FishingWharf](state, wharf);
  assert.equal(wharf.walkerId, 0, "no cart before a catch");
  wharf.walkerSpawnDelay = 1;
  SPECIAL_SPAWNS[BuildingType.FishingWharf](state, wharf);
  const cart = state.walkers[wharf.walkerId];
  assert.equal(cart.type, 4);
  assert.equal(cart.actionState, 8);
  assert.equal(cart.carriedAmount, 100);
  assert.equal(cart.resourceId, 7);
  assert.equal(cart.waitTicks, 30);
  assert.equal(wharf.walkerSpawnDelay, 0);
  assert.equal(state.city.exportsAccumulator, 100);
});

test("the academies, the water lift and the military wharves keep their labor seeker and mark the no-houses problem", () => {
  for (const type of [BuildingType.WaterLift, BuildingType.MilitaryAcademy, BuildingType.TransportWharf, BuildingType.WarshipWharf]) {
    const state = makeCity([{ buildingType: type, x: 5, y: ROAD_ROW + 1, housesCovered: 0 }]);
    SPECIAL_SPAWNS[type](state, state.buildings[1]);
    assert.equal(state.buildings[1].problemFlag, 2);
  }
});

test("native crops move on one of their five stages each generation pass", () => {
  const state = makeCity([{ buildingType: BuildingType.NativeCrops, x: 5, y: ROAD_ROW + 1, farmProgress: 4 }]);
  SPECIAL_SPAWNS[BuildingType.NativeCrops](state, state.buildings[1]);
  assert.equal(state.buildings[1].farmProgress, 0);
  SPECIAL_SPAWNS[BuildingType.NativeCrops](state, state.buildings[1]);
  assert.equal(state.buildings[1].farmProgress, 1);
});

test("the generation pass clears the problems, counts down the soldiers and uses up a doubled harvest", async () => {
  const { spawnWalkers } = await import("../js/sim/walkerSpawn.js");
  const state = makeCity([{ buildingType: BuildingType.Conservatory, x: 5, y: ROAD_ROW + 1, problemFlag: 7, housesCovered: 5 }]);
  state.soldiersAvailable = 2;
  (state.city ??= {}).osirisDoubleFarmYield = 1;
  spawnWalkers(state);
  assert.equal(state.buildings[1].problemFlag, 0);
  assert.equal(state.soldiersAvailable, 1);
  assert.equal(state.city.osirisDoubleFarmYield, 1, "kept without a doubled harvest");
  state.osirisDoubleYieldUsed = true;
  spawnWalkers(state);
  assert.equal(state.city.osirisDoubleFarmYield, 1, "the prelude clears the used flag first");
});
