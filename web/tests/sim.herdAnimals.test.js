import test from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState } from "../js/sim/cityState.js";
import { advanceTick } from "../js/sim/simulationTick.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { createWalkerRecord } from "../js/sim/walkerSpawn.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** Walker type ids of the animals and the hunter (WalkerTypeIds.h). */
const OSTRICH = 69;
const HUNTER = 73;
/** Action state of a searching hunter (HunterAction searching). */
const HUNTER_SEARCHING = 8;
/** Walker state of a living walker. */
const ALIVE = 1;
/** Meat a carcass adds to the hunting lodge. */
const CARCASS_AMOUNT = 100;

/**
 * Builds the running city of a mission (the first by default), or null without the game files.
 * @param {number} [index] mission index
 * @returns {Object | null} city state ready for advanceTick
 */
function missionCity(index = 0) {
  const missions = gameFile("mission1.pak");
  const building = gameFile("Pharaoh_Model_Normal.txt");
  const figure = gameFile("Figure_model_Normal.txt");
  const tax = gameFile("Tax_Sentiment_Model_Normal.txt");
  if (!missions || !building || !figure || !tax) return null;
  const parsed = parseSaveGame(parseMissionPak(missions).getScenario(index));
  const info = scenarioInfo(parsed);
  const models = { building: parseBuildingModel(building), figure: parseFigureModel(figure), taxSentiment: parseBraceRows(tax) };
  const state = attachHostConfig(createCityState(parsed), { parsed, info, models });
  const grid = (name, Type) => {
    const d = parsed.sections[name].data;
    return new Type(d.buffer.slice(d.byteOffset, d.byteOffset + d.byteLength));
  };
  state.grids = {
    terrain: grid("terrain", Uint32Array), images: grid("images", Uint32Array), buildingIds: grid("buildingIds", Uint16Array),
    footprints: grid("footprints", Uint8Array), edges: grid("edges", Uint8Array), random: grid("random", Uint8Array),
  };
  return state;
}

/**
 * The living herd animals of a city.
 * @param {Object} state city state
 * @returns {Object[]} walker records of the ostriches
 */
function ostriches(state) {
  return state.walkers.filter((w) => w && w.state === ALIVE && w.type === OSTRICH);
}

test("the ostrich herd of the first mission roams away from its starting point", (t) => {
  const state = missionCity();
  if (!state) return t.skip("game files not available");
  const start = ostriches(state).map((w) => [w.x, w.y]);
  assert.equal(start.length, 7);
  const herd = state.formations[ostriches(state)[0].formationIndex];
  const homeX = herd.destinationX;
  const homeY = herd.destinationY;
  let wandered = false;
  for (let tick = 0; tick < 3000; tick += 1) {
    advanceTick(state);
    if (herd.destinationX !== homeX || herd.destinationY !== homeY) wandered = true;
  }
  const moved = ostriches(state).filter((w, i) => Math.abs(w.x - start[i][0]) + Math.abs(w.y - start[i][1]) > 3);
  assert.ok(wandered, "the herd destination moved");
  assert.ok(moved.length >= 1, "an animal ended away from its start");
  assert.equal(ostriches(state).length, 7);
});

test("a hunter shoots an ostrich and delivers the meat to its lodge", (t) => {
  const state = missionCity();
  if (!state) return t.skip("game files not available");
  for (let tick = 0; tick < 60; tick += 1) advanceTick(state);
  const lodgeId = state.buildings.findIndex((b, i) => i > 0 && (!b || b.state === 0));
  const lodge = state.buildings[lodgeId];
  Object.assign(lodge, {
    state: 1, buildingType: BuildingType.HuntingLodge, x: 50, y: 56, size: 2, roadAccessX: 50, roadAccessY: 54,
    numWorkers: 5, assignedWalkerCount: 1, storedAmount: 0,
  });
  const hunterId = createWalkerRecord(state, { type: HUNTER, x: 50, y: 54, direction: 0, owner: 1, maxRoamLength: 0 });
  Object.assign(state.walkers[hunterId], { buildingId: lodgeId, actionState: HUNTER_SEARCHING, waitTicks: 0 });
  let fewest = ostriches(state).length;
  for (let tick = 0; tick < 1500 && lodge.storedAmount === 0; tick += 1) {
    advanceTick(state);
    fewest = Math.min(fewest, ostriches(state).length);
  }
  assert.equal(lodge.storedAmount, CARCASS_AMOUNT);
  assert.equal(fewest, 6, "the hunter killed one ostrich");
});

/** Walker types of the hippo and the crocodile, and the mission indices whose predator herds they belong to. */
const HIPPO = 84;
const CROCODILE = 82;
const HIPPO_MISSION = 2;
const CROCODILE_MISSION = 7;
/** Action of a resting animal, and of a walker in a fight or dying. */
const RESTING = 18;
const FIGHTING = 5;
const DYING = 4;

/**
 * The living predators of a type.
 * @param {Object} state city state
 * @param {number} type walker type
 * @returns {Object[]} walker records
 */
function predators(state, type) {
  return state.walkers.filter((w) => w && w.state === ALIVE && w.type === type);
}

test("the hippos of the second mission rest, swim and roam and keep their herd", (t) => {
  const state = missionCity(HIPPO_MISSION);
  if (!state) return t.skip("game files not available");
  const start = predators(state, HIPPO).map((w) => [w.x, w.y]);
  assert.equal(start.length, 6);
  const seen = new Set();
  for (let tick = 0; tick < 1500; tick += 1) {
    advanceTick(state);
    for (const w of predators(state, HIPPO)) seen.add(w.actionState);
  }
  assert.equal(predators(state, HIPPO).length, 6);
  assert.ok(seen.has(RESTING), "a hippo rests");
  assert.ok(seen.size >= 4, "a hippo also walks, wades and yawns");
  const moved = predators(state, HIPPO).filter((w, i) => Math.abs(w.x - start[i][0]) + Math.abs(w.y - start[i][1]) > 1);
  assert.ok(moved.length >= 1, "a hippo changed its place");
});

test("a hippo attacks and kills a herd animal next to it", (t) => {
  const state = missionCity(HIPPO_MISSION);
  if (!state) return t.skip("game files not available");
  for (let tick = 0; tick < 5; tick += 1) advanceTick(state);
  const hippo = predators(state, HIPPO)[0];
  const preyId = createWalkerRecord(state, { type: OSTRICH, x: hippo.x + 1, y: hippo.y, direction: 0, owner: 1, maxRoamLength: 0 });
  Object.assign(state.walkers[preyId], { actionState: RESTING, waitTicks: 9000, formationIndex: 0 });
  let fought = false;
  let died = false;
  for (let tick = 0; tick < 1500 && !died; tick += 1) {
    advanceTick(state);
    const prey = state.walkers[preyId];
    if (prey.actionState === FIGHTING || hippo.actionState === FIGHTING) fought = true;
    if (prey.actionState === DYING || prey.state !== ALIVE) died = true;
  }
  assert.ok(fought, "the fight started");
  assert.ok(died, "the prey died");
});

test("the crocodile herd refills after its crocodile dies", (t) => {
  const state = missionCity(CROCODILE_MISSION);
  if (!state) return t.skip("game files not available");
  /* The scenario's sweep countdown of 1 ends on the first tick and attaches the fish to their tiles again, although
   * they are already listed there; native WalkerAttachToTile then links a fish and the seagulls of its tile in a loop
   * (kept as the native does). A hunt search over such a tile never ends, so this test leaves the sweep out. */
  state.sweepCountdown = 0;
  const before = predators(state, CROCODILE).length;
  assert.ok(before >= 3);
  const victim = predators(state, CROCODILE)[0];
  victim.state = 0;
  const herd = state.formations[victim.formationIndex];
  let refilled = false;
  for (let tick = 0; tick < 2500 && !refilled; tick += 1) {
    advanceTick(state);
    refilled = predators(state, CROCODILE).length >= before && herd.memberCount >= 1;
  }
  assert.ok(refilled, "a new crocodile appeared");
});
