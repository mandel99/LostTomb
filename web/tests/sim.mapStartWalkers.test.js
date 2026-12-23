import test from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseScenarioFile, scenarioInfo } from "../js/assets/saveFile.js";
import { newGameFromMap } from "../js/sim/newGame.js";
import { createCityState } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createRandomGenerator } from "../js/sim/random.js";
import { initializeHerds, spawnFishingPointFish, spawnRiverEffects } from "../js/sim/mapStartWalkers.js";

/** Scenario map of the test. */
const MAP = "Maps/Alexandria.map";
/** Action of a member that waits hidden at its point (AnimalActionHidden). */
const HIDDEN = 24;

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
