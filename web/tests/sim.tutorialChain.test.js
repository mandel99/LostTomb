// Tests of the tutorial chain of the first campaign missions: every tutorial flag is set by its own trigger on the real
// mission files, started like the city screen starts them, and the build menu, the hint and the message follow it.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo, sectionDword } from "../js/assets/saveFile.js";
import { parseMissionPak } from "../js/assets/missionPak.js";
import { parseBuildingModel, parseFigureModel } from "../js/assets/modelFiles.js";
import { parseBraceRows } from "../js/core/startup.js";
import { createCityState, BuildingState } from "../js/sim/cityState.js";
import { attachHostConfig } from "../js/sim/hostConfig.js";
import { repairLoadedState } from "../js/sim/loadRepairs.js";
import { missionRunOf, RunKind } from "../js/sim/missionEnd.js";
import { startCampaignMission, storeMissionPosition } from "../js/sim/missionStart.js";
import { TUTORIAL_MESSAGES, updateTutorialMissionMessages } from "../js/sim/tutorialFlags.js";
import { createMessageQueue } from "../js/sim/cityMessages.js";
import { allocateBuildingRecord } from "../js/sim/buildingAllocator.js";
import { addWorkshopInput } from "../js/sim/workshopInput.js";
import { stepWarehouseStock } from "../js/sim/cityPhasesB.js";
import { stepGodsMood } from "../js/sim/cityPhases.js";
import { rebuildFood } from "../js/sim/food.js";
import { updateFire } from "../js/sim/fire.js";
import { housePlagueClear } from "../js/sim/godCurses.js";
import { spawnStockedPatrol } from "../js/sim/walkerSpawn.js";
import { processRequest, startsNow } from "../js/sim/requests.js";
import { EventType } from "../js/sim/events.js";
import { openEmpire } from "../js/ui/empire/empireWindow.js";
import { WARNING_NOT_AVAILABLE } from "../js/sim/cityWarnings.js";
import { checkCityVictory } from "../js/sim/victory.js";
import { cityHintEntry } from "../js/ui/city/cityHint.js";
import { savedGridsOf, serializeLiveSaveGame } from "../js/sim/saveGameWriter.js";
import {
  BuildingType, MONUMENT_TUTORIAL_MISSION, ResourceId, updateBuildMenu, BUILD_MENU_TYPES, BUILD_MENU_ITEMS,
} from "../js/sim/buildMenu.js";

const skip = gameFile("mission1.pak") === null;
const ROAD = 64;

/**
 * Starts a campaign mission like the city screen does.
 * @param {number} missionIndex mission of the package
 * @param {Object} [params] other start parameters of the city screen
 * @returns {{state: Object, info: Object, parsed: Object}} the started city
 */
function startMission(missionIndex, params = { campaignLink: missionIndex, campaignPeriod: 0, previousLink: -1 }) {
  const parsed = parseSaveGame(parseMissionPak(gameFile("mission1.pak")).getScenario(missionIndex));
  storeMissionPosition(parsed.sections, missionRunOf({ params: { missionIndex, ...params }, sections: parsed.sections, campaign: null }), 2);
  const info = scenarioInfo(parsed);
  const models = {
    building: parseBuildingModel(gameFile("Pharaoh_Model_Normal.txt")),
    figure: parseFigureModel(gameFile("Figure_model_Normal.txt")),
    taxSentiment: parseBraceRows(gameFile("Tax_Sentiment_Model_Normal.txt")),
  };
  const state = createCityState(parsed);
  state.cityMessages = createMessageQueue();
  attachHostConfig(state, { parsed, info, models });
  repairLoadedState(state, parsed.version);
  startCampaignMission(state, { difficulty: 2, personalSavingsLastMission: 0 });
  state.grids = savedGridsOf(parsed);
  return { state, info, parsed };
}

/**
 * Creates a building in use with full staff and a road beside it.
 * @param {Object} state city state
 * @param {number} type building type
 * @param {Object} [fields] fields replaced on the record
 * @returns {Object} the building record
 */
function addBuilding(state, type, fields = {}) {
  const id = allocateBuildingRecord(state, 1, type, 60, 60);
  const building = state.buildings[id];
  const size = building.size || 1;
  Object.assign(building, { id, state: BuildingState.InUse, numWorkers: 100, hasRoadAccess: 1, size, ...fields });
  state.highestBuildingId = Math.max(state.highestBuildingId ?? 0, id);
  for (let y = 58; y < 66; y += 1) for (let x = 58; x < 66; x += 1) state.grids.terrain[(state.gridStart ?? 0) + y * 228 + x] = ROAD;
  return building;
}

/** Whether the build menu offers a type in the mission of the state. */
function offers(state, info, type) {
  const enabled = updateBuildMenu({
    missionId: state.missionId, finalMissionId: MONUMENT_TUTORIAL_MISSION, allowedBuildings: info.allowedBuildingSlots,
    tutorialFlags: state.tutorialFlags, godStatus: info.godStatus, player: state.city, goalTextIds: state.goalDefinitionIds,
  });
  return BUILD_MENU_TYPES.some((row, group) => row.some((entry, slot) => entry === type && enabled[group * BUILD_MENU_ITEMS + slot]));
}

/** Asserts that a trigger sets a flag and posts the message of its rule. */
function assertSets(state, flag, trigger) {
  assert.equal(state.tutorialFlags[flag], 0, `rule ${flag} is open before its trigger`);
  trigger();
  assert.equal(state.tutorialFlags[flag], 1, `rule ${flag} is set by its trigger`);
  assert.ok(state.cityMessages.records.some((record) => record.type === TUTORIAL_MESSAGES[flag]), `rule ${flag} posts its message`);
}

test("a mission of the package starts with its own number, rules and campaign position", { skip }, () => {
  for (let mission = 0; mission <= 4; mission += 1) {
    const { state, info } = startMission(mission);
    assert.equal(state.missionId, mission);
    assert.equal(state.tutorialFlags[4], mission > 1 ? 1 : 0);
    // The first mission sets its own cell, and the first five keep the world map closed.
    assert.equal(state.firstTutorialActive, mission === 0 ? 1 : 0);
    assert.equal(state.tutorialCounter, 1);
    assert.equal(cityHintEntry(state, info, state.missionId), [21, 24, 28, 33, 31][mission]);
    updateTutorialMissionMessages(state);
    assert.ok(state.cityMessages.records.some((record) => record.type === TUTORIAL_MESSAGES[15 + mission]));
  }
  const later = startMission(5).state;
  assert.deepEqual([later.firstTutorialActive, later.tutorialCounter], [0, 0]);
});

test("a saved mission keeps its number, link and tutorial stage", { skip }, () => {
  const { state, parsed } = startMission(2, { campaignLink: 2, campaignPeriod: 0, previousLink: 1 });
  state.tutorialFlags[7] = 1;
  const again = parseSaveGame(serializeLiveSaveGame({ parsed, state, grids: state.grids }));
  const run = missionRunOf({ params: {}, sections: again.sections, campaign: null });
  assert.deepEqual([run.kind, run.missionId, run.link, run.previousLink], [RunKind.family, 2, 2, 1]);
  assert.deepEqual(Array.from(again.sections.tutorialFlags.data.slice(0, 11)), [1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0]);
  assert.deepEqual([sectionDword(again, "firstTutorialActive"), sectionDword(again, "tutorialCounter")], [0, 1]);
  const first = startMission(0);
  const firstAgain = parseSaveGame(serializeLiveSaveGame({ parsed: first.parsed, state: first.state, grids: first.state.grids }));
  assert.deepEqual([sectionDword(firstAgain, "firstTutorialActive"), sectionDword(firstAgain, "tutorialCounter")], [1, 1]);
});

test("mission one: fire, collapse and stored game meat go on to the next goal", { skip }, () => {
  const { state, info } = startMission(0);
  assert.equal(offers(state, info, BuildingType.Firehouse), false);
  const burning = addBuilding(state, BuildingType.HouseCrudeHut + 2, { houseSize: 1, housePopulation: 5 });
  assertSets(state, 0, () => { for (let pass = 0; pass < 200 && !state.tutorialFlags[0]; pass += 1) { burning.fireRisk = 5000; burning.damageRisk = 0; updateFire(state); } });
  assert.equal(offers(state, info, BuildingType.Firehouse), true);
  assert.equal(cityHintEntry(state, info, 0), 17);
  const falling = addBuilding(state, BuildingType.Bazaar, { damageRisk: 5000 });
  assertSets(state, 3, () => updateFire(state));
  assert.equal(falling.state, BuildingState.Rubble);
  assert.equal(offers(state, info, BuildingType.ArchitectPost), true);
  state.tutorialFlags[1] = 1;
  const granary = addBuilding(state, BuildingType.Granary);
  granary.granaryResourceStored[ResourceId.GameMeat] = 400;
  assertSets(state, 2, () => rebuildFood(state));
  assert.equal(offers(state, info, BuildingType.WaterSupply), true);
});

test("mission two: delivered gold brings the gods and Bast's mood brings entertainment", { skip }, () => {
  const { state, info } = startMission(1);
  const palace = addBuilding(state, BuildingType.VillagePalaceUp);
  const before = state.city.treasury;
  assert.equal(addWorkshopInput(state, palace.id, 400, ResourceId.Gold), 400);
  assert.equal(state.city.treasury, before + 400);
  assert.equal(state.city.goldIncomeCurrentYear, 400);
  assert.equal(palace.storedAmount, 0, "the palace keeps no gold load");
  assertSets(state, 4, () => addWorkshopInput(state, palace.id, 100, ResourceId.Gold));
  assert.equal(offers(state, info, BuildingType.FestivalSquare), true);
  assert.equal(state.menuFlags[11], 1);
  assert.equal(cityHintEntry(state, info, 1), 23);
  assertSets(state, 5, () => { for (let tick = 0; tick < 40; tick += 1) stepGodsMood(state); });
  assert.equal(offers(state, info, BuildingType.Booth), true);
  assert.equal(cityHintEntry(state, info, 1), 22);
});

test("gold needs a building that keeps treasury funds", { skip }, () => {
  const { state } = startMission(1);
  const potter = addBuilding(state, BuildingType.Potter);
  assert.equal(addWorkshopInput(state, potter.id, 100, ResourceId.Gold), 0);
});

/** Stores goods in a room of a warehouse yard that has a road. */
function storeGoods(state, resource, amount) {
  for (let left = amount; left > 0; left -= 400) {
    const yard = addBuilding(state, BuildingType.StorageYardUp, { size: 3 });
    addBuilding(state, BuildingType.StorageRoom, { size: 1, subtype: resource, storedAmount: Math.min(400, left), prevPartBuildingId: yard.id });
  }
}

test("mission three: figs, pottery and the plague set their rules", { skip }, () => {
  const { state, info } = startMission(2);
  const granary = addBuilding(state, BuildingType.Granary);
  granary.granaryResourceStored[ResourceId.Figs] = 800;
  assertSets(state, 7, () => rebuildFood(state));
  assert.equal(cityHintEntry(state, info, 2), 27);
  storeGoods(state, ResourceId.Pottery, 200);
  assertSets(state, 9, () => stepWarehouseStock(state));
  assert.equal(cityHintEntry(state, info, 2), 26);
  const house = addBuilding(state, BuildingType.HouseCrudeHut, { housePopulation: 5 });
  assertSets(state, 6, () => housePlagueClear(state, house.id));
  assert.equal(cityHintEntry(state, info, 2), 25);
});

test("mission four: stored beer sets the finance rule", { skip }, () => {
  const { state, info } = startMission(3);
  storeGoods(state, ResourceId.Beer, 300);
  assertSets(state, 10, () => stepWarehouseStock(state));
  assert.equal(offers(state, info, BuildingType.TaxCollector), true);
  assert.equal(cityHintEntry(state, info, 3), null);
});

test("mission five: a good house, the first teacher and stored bricks lead to the monument", { skip }, () => {
  const { state, info } = startMission(4);
  addBuilding(state, BuildingType.HouseCrudeHut + 9, { houseSize: 2, housePopulation: 20 });
  assertSets(state, 11, () => checkCityVictory(state));
  const school = addBuilding(state, BuildingType.ScribalSchool, { storedAmount: 300, housesCovered: 1, walkerSpawnDelay: 10000 });
  assert.equal(state.tutorialCounter, 1);
  assertSets(state, 12, () => spawnStockedPatrol(state, school));
  // The first scribe opens the world map of the mission.
  assert.equal(state.tutorialCounter, 0);
  assert.equal(offers(state, info, BuildingType.BricklayersGuild), false);
  storeGoods(state, ResourceId.Bricks, 800);
  assertSets(state, 13, () => stepWarehouseStock(state));
  assert.equal(offers(state, info, BuildingType.BricklayersGuild), true);
  assert.equal(cityHintEntry(state, info, 4), 32);
});

test("the house goal of the first mission wins it", { skip }, () => {
  const { state } = startMission(0);
  const events = [];
  state.onEvent = (name, data) => events.push([name, data.stage]);
  for (let i = 0; i < 5; i += 1) addBuilding(state, BuildingType.HouseCrudeHut + 2, { houseSize: 1, housePopulation: 5 });
  assert.equal(checkCityVictory(state), 0);
  addBuilding(state, BuildingType.HouseCrudeHut + 2, { houseSize: 1, housePopulation: 5 });
  assert.equal(checkCityVictory(state), 1);
  checkCityVictory(state);
  assert.deepEqual(events, [["victory", "window"], ["victory", "video"]]);
});

test("missions six to eleven: the first city frame sets the mission rule and its message, once", { skip }, () => {
  for (let mission = 5; mission <= 10; mission += 1) {
    const { state } = startMission(mission);
    const rule = 15 + mission;
    assert.equal(state.missionId, mission);
    assert.equal(state.scenarioMode, 0, "a campaign start is no custom scenario");
    assert.deepEqual(state.tutorialFlags.slice(20, 26), [5, 6, 7, 8, 9, 10].map((threshold) => (mission > threshold ? 1 : 0)));
    const fort = mission > 5 ? 1 : 0;
    assert.deepEqual([state.menuFlags[2], state.menuFlags[3]], [fort, fort]);
    assertSets(state, rule, () => updateTutorialMissionMessages(state));
    assert.deepEqual([state.menuFlags[2], state.menuFlags[3]], [1, 1], "rule 20 opens its two advisors");
    const count = () => state.cityMessages.records.filter((record) => record.type === TUTORIAL_MESSAGES[rule]).length;
    updateTutorialMissionMessages(state);
    assert.equal(count(), 1);
  }
});

// The third mission file has no events of its own, so the pottery request of the fifth mission is used.
test("mission three: a pottery request sets the request rule when it starts", { skip }, () => {
  const { state } = startMission(2);
  const request = startMission(4).state.scenarioEvents.find((event) => event?.type === EventType.request && event.itemRuntimeValue === ResourceId.Pottery);
  assert.ok(request, "the fifth mission asks for pottery");
  state.scenarioEvents.push(request);
  let months = 0;
  assertSets(state, 8, () => {
    for (; months < 240 && !request.isActive; months += 1) {
      if (startsNow(state, request)) processRequest(state, request);
      state.month += 1;
      if (state.month === 12) { state.month = 0; state.year += 1; }
    }
  });
  assert.equal(request.isActive, 1);
  assert.equal(state.menuFlags[4], 1);
});

test("mission five: the first look at the world map sets its rule", { skip }, async () => {
  const { state, parsed, info } = startMission(4);
  assert.equal(state.tutorialFlags[14], 0);
  // The world map stays closed until the first scribe: the look only posts the warning.
  await openEmpire({ settings: {} }, { state, info, parsed });
  assert.equal(state.tutorialFlags[14], 0);
  assert.deepEqual(state.cityWarnings.filter((slot) => slot.inUse).map((slot) => slot.warningId), [WARNING_NOT_AVAILABLE]);
  addBuilding(state, BuildingType.HouseCrudeHut + 9, { houseSize: 2, housePopulation: 20 });
  checkCityVictory(state);
  spawnStockedPatrol(state, addBuilding(state, BuildingType.ScribalSchool, { storedAmount: 300, housesCovered: 1, walkerSpawnDelay: 10000 }));
  assert.equal(state.tutorialCounter, 0);
  // The context has no pictures, so the window stops after its entry.
  await assert.rejects(openEmpire({ settings: {} }, { state, info, parsed }));
  assert.equal(state.tutorialFlags[14], 1);
  assert.ok(state.cityMessages.records.some((record) => record.type === TUTORIAL_MESSAGES[14]));
});
