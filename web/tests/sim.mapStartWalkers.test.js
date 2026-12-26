import test from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseScenarioFile, scenarioInfo } from "../js/assets/saveFile.js";
import { newGameFromMap } from "../js/sim/newGame.js";
import { WalkerField, createCityState } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { initializeHerds, spawnFishingPointFish, spawnRiverEffects } from "../js/sim/mapStartWalkers.js";
import { finishMapStart, prepareMapStart } from "../js/sim/mapStart.js";
import { routeBytes } from "../js/sim/routeSlotTable.js";

/** Scenario map of the test. */
const MAP = "Maps/Alexandria.map";
/** Action of a member that waits hidden at its point (AnimalActionHidden). */
const HIDDEN = 24;
/** Walker types of the fish and the seagulls of a fishing point. */
const FISH = 95;
const SEAGULLS = 65;

/**
 * Builds the new game of a scenario map with its terrain grid, or null without the game files.
 * @returns {Object | null} city state
 */
function mapCity() {
  const bytes = gameFile(MAP);
  const building = gameFile("Pharaoh_Model_Normal.txt");
  const figure = gameFile("Figure_model_Normal.txt");
  const tax = gameFile("Tax_Sentiment_Model_Normal.txt");
  if (!bytes || !building || !figure || !tax) return null;
  const parsed = newGameFromMap(parseScenarioFile(bytes), { difficulty: 2 });
  const info = scenarioInfo(parsed);
  const models = { building: parseBuildingModel(building), figure: parseFigureModel(figure), taxSentiment: parseBraceRows(tax) };
  const state = attachHostConfig(createCityState(parsed), { parsed, info, models });
  const data = parsed.sections.terrain.data;
  const terrain = new Uint32Array(data.buffer.slice(data.byteOffset, data.byteOffset + data.byteLength));
  state.grids = { terrain };
  return state;
}

test("a scenario map start places a herd at every animal point", (t) => {
  const state = mapCity();
  if (!state) return t.skip("game files not present");
  const entries = state.scenarioEntries;
  initializeHerds(state);
  const points = [];
  for (let i = 0; i < 4; i += 1) {
    if (entries.primaryX[i] > 0) points.push({ kind: 1, x: entries.primaryX[i], y: entries.primaryY[i] });
  }
  for (let i = 0; i < 4; i += 1) {
    if (entries.secondaryX[i] > 0) points.push({ kind: 2, x: entries.secondaryX[i], y: entries.secondaryY[i] });
  }
  const herds = state.formations.filter((f) => f && f.state === 1 && f.herdKind);
  assert.equal(herds.length, points.length);
  herds.forEach((f, index) => {
    assert.equal(f.herdKind, points[index].kind);
    assert.deepEqual([f.homeX, f.homeY, f.destinationX, f.destinationY], [points[index].x, points[index].y, points[index].x, points[index].y]);
    assert.equal(f.waitTicks, 24);
    const id = state.formations.indexOf(f);
    const members = state.walkers.filter((w) => w.state === 1 && w.formationIndex === id);
    assert.equal(members.length, f.maximumWalkers);
    members.forEach((w, ordinal) => {
      assert.equal(w.actionState, HIDDEN);
      assert.equal(w.type, f.walkerType);
      assert.equal(w.indexInFormation, ordinal);
      assert.ok(w.waitTicks < (f.herdKind === 2 ? 25 : 100));
    });
  });
});

test("a scenario map start places a fish at every fishing point", (t) => {
  const state = mapCity();
  if (!state) return t.skip("game files not present");
  const points = state.fishingPoints.filter((p) => p.x > 0);
  spawnFishingPointFish(state);
  const fish = state.walkers.filter((w) => w.state === 1 && w.type === 95);
  assert.deepEqual(fish.map((w) => [w.x, w.y, w.direction]), points.map((p) => [p.x, p.y, 0]));
  fish.forEach((w) => assert.ok(w.animationFrame < 32));
});

test("a construction alerts the herds with members within six tiles", async () => {
  const { alertHerdsNear } = await import("../js/sim/herdUpdate.js");
  const herd = (x, y, memberCount) => ({ state: 1, isLegion: 0, herdKind: 2, memberCount, x, y, waitTicks: 0, herdMoveDirection: 0 });
  const formations = [null, herd(16, 10, 3), herd(17, 10, 3), herd(12, 10, 0)];
  alertHerdsNear({ formations }, 10, 10);
  assert.deepEqual(formations.slice(1).map((f) => [f.waitTicks, f.herdMoveDirection]), [[50, 2], [0, 0], [0, 0]]);
});

test("a map whose river carries traffic starts with twenty river walkers at the entry", () => {
  const makeState = () => ({
    rng: createRandomGenerator(1, 2), fishingPoints: [{ x: 7, y: 9 }, { x: -1, y: -1 }], buildings: [null], gridStart: 0, mapOrigin: 0,
    walkers: Array.from({ length: 40 }, (_, id) => ({ id, state: 0 })),
    city: { riverEntryX: 3, riverEntryY: 4, riverExitX: 20, riverExitY: 4 },
  });
  const state = makeState();
  spawnRiverEffects(state, true);
  const boats = state.walkers.filter((w) => w.state && w.type === 37);
  assert.equal(boats.length, 20);
  assert.deepEqual([boats[0].x, boats[0].y, boats[0].actionState, boats[0].resourceId, boats[0].waitTicks], [3, 4, 8, 3, 10]);
  assert.equal(boats[19].waitTicks, 1300);
  assert.equal(state.walkers.filter((w) => w.state && w.type === 65).length, 1);
  const quiet = makeState();
  spawnRiverEffects(quiet, false);
  assert.equal(quiet.walkers.some((w) => w.type === 37), false);
});

test("the seagull setup goes to the current walker: record 0 at the first map start, the start of the route table after a walker cycle", async () => {
  const { updateWalkers } = await import("../js/sim/walkers.js");
  const makeState = (extra = {}) => ({
    rng: createRandomGenerator(1, 2), fishingPoints: [{ x: 7, y: 9 }], buildings: [null], gridStart: 0, mapOrigin: 0, city: {},
    walkers: Array.from({ length: 10 }, (_, id) => ({
      id, state: 0, direction: 0, crossCountryX: 0, crossCountryY: 0, destinationX: 0, destinationY: 0,
    })),
    ...extra,
  });
  const first = makeState();
  spawnRiverEffects(first, false);
  assert.equal(first.walkers[0].direction, 8, "the zero record stands on its target");
  assert.equal(first.walkers[0].crossCountrySetup.axis, 1);
  assert.equal(first.walkers[1].direction, 0, "the seagulls keep their facing");
  const named = makeState({ currentWalkerId: 5 });
  Object.assign(named.walkers[5], { crossCountryX: 30, crossCountryY: 45, destinationX: 6, destinationY: 3 });
  spawnRiverEffects(named, false);
  const { targetX, targetY, deltaX, deltaY, error, axis } = named.walkers[5].crossCountrySetup;
  assert.deepEqual([targetX, targetY, deltaX, deltaY, error, axis, named.walkers[5].direction], [90, 45, 60, 0, -60, 1, 2]);
  updateWalkers({ grids: { terrain: new Uint32Array(1) }, walkers: [{}] });
  const later = makeState();
  spawnRiverEffects(later, false);
  assert.equal(later.walkers[0].crossCountrySetup, undefined);
  // One past the walker table lies the first route row: the facing and the axis of the setup land in its bytes.
  const row = routeBytes(later);
  assert.deepEqual([row[WalkerField.direction.offset], row[WalkerField.crossCountryAxis.offset]], [8, 1]);
  assert.equal(row.reduce((count, byte) => count + (byte !== 0 ? 1 : 0), 0), 2, "nothing else of the table changes");
  // The setup reads its start and its target from the same bytes.
  const read = makeState();
  const view = new DataView(routeBytes(read).buffer);
  const word = (name) => view.getInt16(WalkerField[name].offset, true);
  [["crossCountryX", 30], ["crossCountryY", 45], ["destinationX", 6], ["destinationY", 3]].forEach(([name, value]) => {
    view.setInt16(WalkerField[name].offset, value, true);
  });
  view.setUint8(WalkerField.crossCountrySpeedMultiplier.offset, 7);
  spawnRiverEffects(read, false);
  assert.deepEqual(["monumentToBuilding", "monumentToPosition", "monumentTravelProgress", "monumentTravelLength", "crossCountryError"].map(word), [90, 45, 60, 0, -60]);
  assert.deepEqual(["crossCountryAxis", "direction", "crossCountrySpeedMultiplier"].map((name) => view.getUint8(WalkerField[name].offset)), [1, 2, 7]);
  assert.equal(later.walkers[0].direction, 0);
});

test("a new map creates its fish with the map loader and its seagulls after it", (t) => {
  const state = mapCity();
  if (!state) return t.skip("game files not present");
  prepareMapStart(state);
  const typesAfterLoad = state.walkers.filter((walker, id) => id > 0 && walker?.state).map((walker) => walker.type);
  assert.ok(typesAfterLoad.includes(FISH), "the map has fishing points");
  assert.ok(!typesAfterLoad.includes(SEAGULLS));
  finishMapStart(state, { riverTraffic: false });
  const ids = (type) => state.walkers.map((walker, id) => (id > 0 && walker?.state && walker.type === type ? id : 0)).filter(Boolean);
  assert.equal(ids(SEAGULLS).length, ids(FISH).length);
  assert.ok(Math.max(...ids(FISH)) < Math.min(...ids(SEAGULLS)));
});
