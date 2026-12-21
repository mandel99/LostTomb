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
import { predatorRule } from "../js/sim/animalTerrain.js";

/** Walker types of the stalkers and of an ostrich (WalkerTypeIds.h). */
const HYENA = 83;
const ASP = 102;
const LION = 103;
const SCORPION = 104;
const OSTRICH = 69;
/** Walker state of a living walker, and the actions the tests look for. */
const ALIVE = 1;
const RESTING = 18;
const FIGHTING = 5;
const DYING = 4;
/** Missions whose predator herds are hyena or scorpion herds (the other rows are tried by switching the scenario row). */
const HYENA_MISSION = 21;
const SCORPION_MISSION = 38;
/** Offsets of the climate (32-bit) and the predator variant (16-bit) in the scenario metadata. */
const CLIMATE_OFFSET = 984;
const VARIANT_OFFSET = 700;

/**
 * Builds the running city of a mission, or null without the game files.
 * @param {number} index mission index
 * @returns {Object | null} city state ready for advanceTick
 */
function missionCity(index) {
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
 * The living predators of a type.
 * @param {Object} state city state
 * @param {number} type walker type
 * @returns {Object[]} walker records
 */
function living(state, type) {
  return state.walkers.filter((w) => w && w.state === ALIVE && w.type === type);
}

/**
 * Switches the scenario to the predator row of a walker type (the row index is variant + 2 * climate).
 * @param {Object} state city state
 * @param {number} row predator row 0 to 5
 * @returns {void}
 */
function useRow(state, row) {
  const view = new DataView(state.scenarioMetadata.data.buffer, state.scenarioMetadata.data.byteOffset);
  view.setInt32(CLIMATE_OFFSET, row >> 1, true);
  view.setInt16(VARIANT_OFFSET, row & 1, true);
}

test("the hyena herd of the first mission fills up, roams and rests", (t) => {
  const state = missionCity(HYENA_MISSION);
  if (!state) return t.skip("game files not available");
  assert.equal(predatorRule(state).walkerType, HYENA);
  const seen = new Set();
  for (let tick = 0; tick < 2500; tick += 1) {
    advanceTick(state);
    for (const w of living(state, HYENA)) seen.add(w.actionState);
  }
  assert.ok(living(state, HYENA).length >= 1, "hyenas live");
  assert.ok(seen.has(RESTING), "a hyena rests");
  assert.ok(seen.size >= 3, "a hyena also idles, sits or walks");
});

test("the scorpion herd of the last missions spawns scorpions", (t) => {
  const state = missionCity(SCORPION_MISSION);
  if (!state) return t.skip("game files not available");
  for (let tick = 0; tick < 2500; tick += 1) advanceTick(state);
  assert.ok(living(state, SCORPION).length >= 1);
});

/**
 * Starts a melee between a stalker and a resting ostrich on the next tile, as the contact of a hunt does, and runs it until the
 * ostrich dies.
 * @param {Object} state city state with a living stalker
 * @param {Object} stalker the stalker record
 * @returns {{fought: boolean, died: boolean, resumed: boolean}} what happened
 */
function fightPrey(state, stalker) {
  const preyId = createWalkerRecord(state, { type: OSTRICH, x: stalker.x + 1, y: stalker.y, direction: 0, owner: 1, maxRoamLength: 0 });
  const prey = state.walkers[preyId];
  Object.assign(prey, { actionState: FIGHTING, actionStateBeforeWait: RESTING, formationIndex: 0, attackerCount: 1, opponentId: stalker.id, firstAttackerId: stalker.id, combatDelay: 12 });
  Object.assign(stalker, { actionStateBeforeWait: stalker.actionState, actionState: FIGHTING, attackerCount: 1, opponentId: preyId, firstAttackerId: preyId, combatDelay: 12 });
  let fought = false;
  let died = false;
  for (let tick = 0; tick < 600 && !died; tick += 1) {
    advanceTick(state);
    if (stalker.actionState === FIGHTING) fought = true;
    if (prey.actionState === DYING || prey.state !== ALIVE) died = true;
  }
  for (let tick = 0; tick < 3; tick += 1) advanceTick(state);
  return { fought, died, resumed: stalker.actionState !== FIGHTING };
}

test("the asp herd refills after its asps die, and an asp kills a herd animal next to it", (t) => {
  const state = missionCity(SCORPION_MISSION);
  if (!state) return t.skip("game files not available");
  useRow(state, 1);
  assert.equal(predatorRule(state).walkerType, ASP);
  for (const w of living(state, SCORPION)) w.state = 0;
  for (let tick = 0; tick < 3000 && living(state, ASP).length === 0; tick += 1) advanceTick(state);
  const asp = living(state, ASP)[0];
  assert.ok(asp, "an asp spawned");
  const result = fightPrey(state, asp);
  assert.ok(result.fought, "the fight started");
  assert.ok(result.died, "the prey died");
  assert.ok(result.resumed, "the stalker left the fight");
});

test("a lion of the hyena herds sits, rests, walks and kills a herd animal next to it", (t) => {
  const state = missionCity(HYENA_MISSION);
  if (!state) return t.skip("game files not available");
  useRow(state, 3);
  for (const w of living(state, HYENA)) w.type = LION;
  for (const f of state.formations) if (f && f.herdKind === 1) f.walkerType = LION;
  const seen = new Set();
  for (let tick = 0; tick < 1500; tick += 1) {
    advanceTick(state);
    for (const w of living(state, LION)) seen.add(w.actionState);
  }
  assert.ok(seen.size >= 3, "a lion changes its action");
  const lion = living(state, LION)[0];
  assert.ok(lion, "lions live");
  const result = fightPrey(state, lion);
  assert.ok(result.fought, "the fight started");
  assert.ok(result.died, "the prey died");
  assert.ok(result.resumed, "the stalker left the fight");
});
