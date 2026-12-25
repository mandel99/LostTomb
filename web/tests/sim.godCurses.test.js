// Tests for the god curses (js/sim/godCurses.js) and the Bast blessing (js/sim/godBlessings.js), reached through the
// effect table of js/sim/godEffects.js: one test group per curse or blessing.
import { test } from "node:test";
import assert from "node:assert/strict";
import { createGodEffects } from "../js/sim/godEffects.js";
import {
  adjustHouseSentiment, destroyBestHouses, frogPlague, hailstorm, ptahMajorCurse, ptahMinorCurse,
  sethDestroyStrongestFort, sethStorageCurse, sinkAllShips, WalkerKind,
} from "../js/sim/godCurses.js";
import { bastMajorBlessing } from "../js/sim/godBlessings.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { BuildingType, ResourceId } from "../js/sim/buildMenu.js";
import { countActiveBuildings } from "../js/sim/cultureCoverage.js";
import { crtQsort } from "../js/sim/crtQsort.js";
import { listedBuildingIds } from "../js/sim/buildingList.js";

const GRID_SIDE = 228;

/** A random source whose next 15-bit value is fixed. */
function fixedRng(value) {
  return { advance: () => ({ random1_15Bit: value }) };
}

/** Grid arrays of the map, all empty. */
function makeGrids() {
  const size = GRID_SIDE * GRID_SIDE;
  return {
    terrain: new Uint32Array(size), images: new Uint32Array(size), buildingIds: new Uint16Array(size),
    footprints: new Uint8Array(size), edges: new Uint8Array(size), random: new Uint8Array(size),
  };
}

/** A building record with the fields the curses read. */
function building(fields = {}) {
  return {
    state: BuildingState.InUse, buildingType: BuildingType.ClearLand, size: 1, subtype: 0, x: 0, y: 0,
    housePopulation: 0, houseSize: 0, houseSentiment: 50, nextPartBuildingId: 0, prevPartBuildingId: 0,
    resourceId: 0, storedAmount: 0, gridOffset: 0, farmLaborerId: 0, fireRisk: 0, damageRisk: 0, ...fields,
  };
}

/** A walker record in use. */
function walker(fields = {}) {
  return { state: WalkerState.Alive, type: 0, actionState: 0, buildingId: 0, waitTicks: 0, ...fields };
}

/** Tells whether a building type is a house. */
function isHouseType(type) {
  return type >= BuildingType.HouseCrudeHut && type <= BuildingType.HousePalatialEstate;
}

/** Adds a walker in the first unused walker slot. */
function addWalker(state, fields) {
  const id = state.walkers.findIndex((w, index) => index > 0 && w.state === WalkerState.Unused);
  state.walkers[id] = walker(fields);
  return id;
}

/** A city state with buildings (index 0 unused), walkers and grids. */
function makeState(overrides = {}) {
  const buildings = [null];
  return {
    buildings,
    highestBuildingId: 0,
    walkers: [null, ...Array.from({ length: 20 }, () => ({ state: WalkerState.Unused }))],
    grids: makeGrids(),
    rng: fixedRng(0),
    city: { population: 0 },
    cities: [{ population: 0 }],
    currentCity: 0,
    gridStart: 0,
    mapWidth: GRID_SIDE,
    mapHeight: GRID_SIDE,
    ...overrides,
  };
}

/** Adds a building and keeps the highest id up to date. */
function addBuilding(state, fields) {
  const id = state.buildings.length;
  state.buildings.push(building(fields));
  state.highestBuildingId = id;
  return id;
}

test("adjustHouseSentiment changes houses in use only and clamps to 0..100", () => {
  const state = makeState();
  const house = addBuilding(state, { houseSize: 1, housePopulation: 5, houseSentiment: 95 });
  const empty = addBuilding(state, { houseSize: 0, houseSentiment: 95 });
  adjustHouseSentiment(state, 20);
  assert.equal(state.buildings[house].houseSentiment, 100);
  assert.equal(state.buildings[empty].houseSentiment, 95);
  adjustHouseSentiment(state, -150);
  assert.equal(state.buildings[house].houseSentiment, 0);
});

/**
 * Adds a native storage yard: a staffed root and eight bays chained after it; the first bay holds the given stock.
 * @param {Object} state city state
 * @param {{resource: number, amount: number}} [stock] goods of the first bay
 * @returns {{yard: number, room: number}} the root id and the first bay id
 */
function addYard(state, stock) {
  const yard = addBuilding(state, { buildingType: BuildingType.StorageYard, storageId: 0, numWorkers: 1 });
  let previous = yard;
  let room = 0;
  for (let k = 0; k < 8; k += 1) {
    const id = addBuilding(state, { buildingType: BuildingType.StorageRoom, prevPartBuildingId: previous });
    state.buildings[previous].nextPartBuildingId = id;
    if (k === 0) room = id;
    previous = id;
  }
  if (stock) {
    state.buildings[room].subtype = stock.resource;
    state.buildings[room].storedAmount = stock.amount;
  }
  state.laborConfig = { laborersOf: () => 1 };
  return { yard, room };
}

test("Seth storage curse refills the least-stocked luxury of the poorest yard", () => {
  const state = makeState();
  const { yard, room } = addYard(state, { resource: ResourceId.Gems, amount: 4 });
  state.storages = [{ resourceState: [], acceptAmount: { [ResourceId.Gems]: 16 } }];
  assert.equal(sethStorageCurse(state), yard);
  assert.equal(state.buildings[room].storedAmount, 16);
});

test("Seth storage curse returns 0 when no yard holds a luxury", () => {
  const state = makeState();
  addBuilding(state, { buildingType: BuildingType.StorageYard });
  assert.equal(sethStorageCurse(state), 0);
});

test("minor Ptah curse removes sixteen loads from the fullest yard's rooms", () => {
  const state = makeState();
  const { room } = addYard(state, { resource: ResourceId.Grain, amount: 20 });
  ptahMinorCurse(state, 0);
  assert.equal(state.buildings[room].storedAmount, 4);
});

test("minor Ptah curse with destroy 1 destroys the fullest yard, with the collapse sound and no whole-map route rebuild", () => {
  const state = makeState();
  const yard = addBuilding(state, { buildingType: BuildingType.StorageYard });
  const sounds = [];
  let rebuilds = 0;
  state.fireHooks = { sound: (_state, slot) => sounds.push(slot), refreshRouting: () => { rebuilds += 1; } };
  ptahMinorCurse(state, 1);
  assert.notEqual(state.buildings[yard].buildingType, BuildingType.StorageYard);
  assert.deepEqual(sounds, [17]);
  assert.equal(rebuilds, 0);
});

test("major Ptah curse destroys every building of one present industry", () => {
  const state = makeState({ rng: fixedRng(0) });
  const mine1 = addBuilding(state, { buildingType: BuildingType.GoldMine, numWorkers: 1 });
  const mine2 = addBuilding(state, { buildingType: BuildingType.GoldMine, numWorkers: 1 });
  const clay = addBuilding(state, { buildingType: BuildingType.ClayPit, numWorkers: 1 });
  const sounds = [];
  let rebuilds = 0;
  state.fireHooks = { sound: (_state, slot) => sounds.push(slot), refreshRouting: () => { rebuilds += 1; } };
  countActiveBuildings(state);
  assert.equal(ptahMajorCurse(state), 1);
  assert.deepEqual(sounds, [17]);
  // The routes of the whole map are rebuilt once, after the last building fell.
  assert.equal(rebuilds, 1);
  const destroyed = [mine1, mine2, clay].filter((id) => state.buildings[id].buildingType !== BuildingType.GoldMine ||
    state.buildings[id].state !== BuildingState.InUse);
  assert.ok(destroyed.includes(mine1) && destroyed.includes(mine2));
  assert.equal(state.buildings[clay].state, BuildingState.InUse);
});

test("major Ptah curse returns 0 without industries", () => {
  const state = makeState();
  addBuilding(state, { buildingType: BuildingType.Bazaar });
  assert.equal(ptahMajorCurse(state), 0);
});

test("Seth fort curse kills the strongest legion's members and destroys its fort", () => {
  const state = makeState();
  const fort = addBuilding(state, { buildingType: BuildingType.Fort });
  addWalker(state, { type: WalkerKind.infantry });
  addWalker(state, { type: WalkerKind.infantry });
  const members = new Array(16).fill(0);
  members[0] = 1;
  members[1] = 2;
  state.formations = [null, { state: 1, isLegion: 1, strength: 30, buildingId: fort, memberIds: members }];
  assert.equal(sethDestroyStrongestFort(state), 1);
  assert.equal(state.walkers[1].state, WalkerState.Dead);
  assert.equal(state.walkers[2].state, WalkerState.Dead);
  assert.notEqual(state.buildings[fort].buildingType, BuildingType.Fort);
});

test("Seth fort curse returns 0 without a legion", () => {
  const state = makeState({ formations: [null] });
  assert.equal(sethDestroyStrongestFort(state), 0);
});

test("best-houses curse destroys the twenty highest-level houses", () => {
  const state = makeState();
  const ids = [];
  for (let level = 0; level < 22; level += 1) {
    ids.push(addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, subtype: level, houseSize: 1,
      housePopulation: 1 }));
  }
  destroyBestHouses(state);
  const survivors = ids.filter((id) => isHouseType(state.buildings[id].buildingType));
  // Native order: the list is sorted by level, then each later higher house is inserted at the first entry lower
  // than it, so the two survivors are the houses of levels 18 and 19.
  assert.equal(survivors.length, 2);
  assert.deepEqual(survivors.map((id) => state.buildings[id].subtype), [18, 19]);
});

test("hail kills idle animals on a 25 percent roll and starts the countdown", () => {
  const state = makeState({ rng: fixedRng(30) });
  addWalker(state, { type: 1, actionState: 8 });
  addWalker(state, { type: 1, actionState: 0 });
  hailstorm(state);
  assert.equal(state.walkers[1].actionState, 8);
  assert.equal(state.walkers[2].actionState, 4);
  assert.equal(state.hailstormCountdown, 408);
});

test("sinking all ships turns boats into shipwrecks and leaves other walkers", () => {
  const state = makeState();
  const dock = addBuilding(state, { buildingType: BuildingType.Shipwright, farmLaborerId: 9 });
  addWalker(state, { type: WalkerKind.warship, buildingId: dock });
  addWalker(state, { type: WalkerKind.infantry, buildingId: dock });
  sinkAllShips(state);
  assert.equal(state.walkers[1].type, WalkerKind.shipwreck);
  assert.equal(state.walkers[1].buildingId, 0);
  assert.equal(state.walkers[2].type, WalkerKind.infantry);
  assert.equal(state.buildings[dock].farmLaborerId, 0);
});

test("frog plague sets the frog countdown and spawns frogs only when water is near", () => {
  const state = makeState({ rng: fixedRng(0) });
  const big = addBuilding(state, { buildingType: BuildingType.HousePalatialEstate, houseSize: 1, housePopulation: 5,
    x: 10, y: 10 });
  const small = addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, houseSize: 1, housePopulation: 5,
    x: 20, y: 20 });
  state.grids.terrain[11 * GRID_SIDE + 12] = 4;
  frogPlague(state, 6);
  assert.equal(state.frogsCountdown, 6 * 816);
  assert.equal(state.locustSound.track, "AUDIO/ambient/frogs.mp3");
  const frogs = state.walkers.filter((w) => w && w.type === WalkerKind.frog);
  assert.equal(frogs.length, 1);
  assert.equal(frogs[0].targetBuildingId, big);
  assert.equal(state.buildings[big].houseSentiment, 35);
  assert.equal(state.buildings[small].houseSentiment, 35);
});

test("frog plague rebuilds the house list of the city", () => {
  const state = makeState({ rng: fixedRng(0) });
  addBuilding(state, { buildingType: BuildingType.WaterLift, houseSize: 0, x: 30, y: 30 });
  const house = addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, houseSize: 1, housePopulation: 5,
    x: 20, y: 20 });
  frogPlague(state, 6);
  assert.deepEqual([...listedBuildingIds(state)], [house]);
});

test("frog plague with no water creates no frog", () => {
  const state = makeState({ rng: fixedRng(0) });
  addBuilding(state, { buildingType: BuildingType.HousePalatialEstate, houseSize: 1, housePopulation: 10, x: 5, y: 5 });
  frogPlague(state, 6);
  assert.equal(state.walkers.filter((w) => w && w.type === WalkerKind.frog).length, 0);
});

test("plague curse empties the chosen house and starts a plagued citizen", () => {
  const state = makeState({ rng: { ...fixedRng(0), pool: new Array(128).fill(0), poolIndex: 0 } });
  state.cities[0].peopleAtAge = Array.from({ length: 128 }, (_, i) => (i === 3 ? 10 : 0));
  const house = addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, houseSize: 1, housePopulation: 6,
    housePlagueRisk: 90, x: 3, y: 4 });
  const effects = createGodEffects();
  assert.equal(effects.cityStartPlague(state, 0), 1);
  assert.equal(state.buildings[house].housePopulation, 0);
  assert.equal(state.buildings[house].houseDiseaseState, 1);
  assert.equal(state.plagueHouse, house);
  assert.ok(state.walkers.some((w) => w && w.type === WalkerKind.plaguedCitizen && w.buildingId === house));
});

test("Bast major blessing fills house food and goods, and raises bazaar food", () => {
  const state = makeState();
  const house = addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, subtype: 1, houseSize: 1,
    housePopulation: 4, houseInventory: [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0] });
  const bazaar = addBuilding(state, { buildingType: BuildingType.Bazaar, resourceStock: [1, 5, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0] });
  // Grain and beer are known to the city, meat is not.
  state.city.resourceKnown = [];
  state.city.resourceKnown[ResourceId.Grain] = 1;
  state.city.resourceKnown[ResourceId.Beer] = 1;
  state.houseModels = [{}, { beer: 10, pottery: 0, linen: 0, jewelry: 0 }];
  bastMajorBlessing(state);
  assert.equal(state.buildings[house].houseInventory[8], 20);
  assert.deepEqual(state.buildings[bazaar].resourceStock.slice(0, 9), [800, 5, 0, 0, 0, 0, 0, 0, 400]);
});

test("Bast major blessing gives the house goods the model requirement times the house factor", () => {
  const state = makeState();
  const house = addBuilding(state, { buildingType: BuildingType.HouseCrudeHut, subtype: 0, size: 2, houseSize: 1,
    housePopulation: 4, houseInventory: [0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0] });
  state.houseModels = [{ beer: 10 }];
  bastMajorBlessing(state);
  assert.equal(state.buildings[house].houseInventory[8], 80);
});

test("god effect table sets the Ra and Osiris counters", () => {
  const state = makeState({ city: { population: 0 } });
  const effects = createGodEffects();
  effects.raExportsBonusMonths(state, 12);
  effects.raTradePenaltyMonths(state, 12);
  effects.osirisFloodDestroysFarms(state, 1);
  effects.osirisDoubleFarmYield(state, 1);
  assert.equal(state.city.raExportsBonusMonths, 12);
  assert.equal(state.city.raTradePenaltyMonths, 12);
  assert.equal(state.city.osirisFloodDestroysFarms, 1);
  assert.equal(state.city.osirisDoubleFarmYield, 1);
});

test("the runtime quicksort sorts, and leaves equal elements in the native order", () => {
  const values = Array.from({ length: 20 }, (_, i) => ({ key: (i * 7) % 20, i }));
  assert.deepEqual(crtQsort(values, (a, b) => a.key - b.key).map((v) => v.key), Array.from({ length: 20 }, (_, i) => i));
  const equal = [0, 1, 2].map((i) => ({ i }));
  assert.deepEqual(crtQsort(equal, () => 0).map((v) => v.i), [1, 2, 0]);
});
