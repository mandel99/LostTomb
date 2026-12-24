/** Tests of the editor's scenario state, number keypad, settings, goals and buildings. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { createEditorScenario } from "../js/sim/editor/scenario/scenarioState.js";
import { NumericWidth, confirmedValue, createKeypad, typeDigit } from "../js/sim/editor/scenario/numericInput.js";
import { listItemRect, listLayout, pharaohListPart } from "../js/sim/editor/scenario/selectList.js";
import * as settings from "../js/sim/editor/scenario/settings.js";
import * as goals from "../js/sim/editor/scenario/goals.js";
import { togglePermission, withdrawForPopup, withdrawForWarning } from "../js/sim/editor/scenario/permissions.js";
import { resourceAvailable } from "../js/sim/editor/scenario/resources.js";
import { AllowedBuilding, ResourceId } from "../js/sim/buildMenu.js";
import { addCity, emptyScenario } from "./editorWindows.fixture.js";

test("scenario fields write through to the sections and read back", () => {
  const { sections, scenario } = emptyScenario();
  Object.assign(scenario.metadata, { title: "Men-nefer", startYear: -2600, initialFunds: 7500 });
  scenario.metadata.godStatus[3] = 2;
  Object.assign(scenario.events, { count: 1, selectedEvent: 0 });
  Object.assign(scenario.events.events[0], { id: 0, type: 1, onTooLate: 7, reason: [1, 2, 3, 4] });
  addCity(scenario, 0, { cityType: 5, nameId: 9, sold: [0, 4], bought: [6] });
  Object.assign(scenario.empire.routes[2], { inUse: 1, step: 5, kind: 2, points: [{ x: 0, y: 0 }, { x: 20, y: -5 }] });
  scenario.flood.initialSeason = 180;
  scenario.save();
  const again = createEditorScenario(sections);
  assert.equal(again.metadata.title, "Men-nefer");
  assert.equal(again.metadata.startYear, -2600);
  assert.deepEqual([...again.metadata.godStatus], [0, 0, 0, 2, 0]);
  assert.equal(again.events.selectedEvent, 0);
  assert.deepEqual(again.events.events[0].reason, [1, 2, 3, 4]);
  assert.equal(again.events.events[0].onTooLate, 7);
  assert.deepEqual(again.empire.objects[0].sold.slice(0, 3), [0, 4, 0]);
  assert.deepEqual(again.empire.routes[2].points[1], { x: 20, y: -5 });
  assert.ok(again.empire.routes[2].path.length > 1);
  assert.equal(again.flood.initialSeason, 180);
});

test("the keypad limits the digits and keeps the sign of the old number", () => {
  const byte = createKeypad(NumericWidth.Int8);
  for (const digit of [3, 0, 0, 9]) typeDigit(byte, digit);
  assert.equal(byte.value, 300);
  assert.equal(confirmedValue(byte, 0), 44);
  const year = createKeypad(NumericWidth.Int16);
  for (const digit of [2, 6, 0, 0]) typeDigit(year, digit);
  assert.equal(confirmedValue(year, -100), -2600);
  assert.equal(confirmedValue(year, 100), 2600);
});

test("the list lays its items out in columns", () => {
  assert.deepEqual(listLayout(11, 0), { rows: 26, columns: 1, widthBlocks: 13, heightBlocks: 15 });
  assert.deepEqual(listLayout(63, 22), { rows: 22, columns: 3, widthBlocks: 39, heightBlocks: 29 });
  assert.deepEqual(listItemRect(23, 22), { x: 205, y: 34, width: 196, height: 18 });
  assert.deepEqual(pharaohListPart(true), { count: 62, textBase: 63 });
});

test("climate, briefing picture, flood and gods step through their values", () => {
  const { scenario: { metadata, flood } } = emptyScenario();
  for (const expected of [1, 2, 0]) {
    settings.nextClimate(metadata);
    assert.equal(metadata.climate, expected);
  }
  settings.stepBriefImage(metadata, -1);
  assert.equal(metadata.briefImage, 26);
  assert.deepEqual(settings.briefPicture(20), { tag: 748, offset: 1 });
  Object.assign(flood, { initialSeason: 150, initialDuration: 120, initialQuality: 100 });
  for (const row of [0, 1, 2]) settings.nextFloodValue(flood, row);
  assert.deepEqual([flood.initialSeason, flood.initialDuration, flood.initialQuality], [165, 60, 0]);
  flood.initialSeason = 255;
  settings.nextFloodValue(flood, 0);
  assert.equal(flood.initialSeason, 150);
  settings.toggleTempleComplex(metadata, 1);
  assert.equal(metadata.templeComplexes[1], 0);
  settings.nextGodStatus(metadata, 1);
  settings.toggleTempleComplex(metadata, 1);
  assert.equal(metadata.templeComplexes[1], 1);
  settings.nextGodStatus(metadata, 1);
  settings.nextGodStatus(metadata, 1);
  assert.deepEqual([metadata.godStatus[1], metadata.templeComplexes[1]], [0, 0]);
});

test("time limit and survival exclude each other", () => {
  const { scenario: { metadata } } = emptyScenario();
  goals.toggleTimeGoal(metadata, "survivalMode");
  goals.toggleTimeGoal(metadata, "deadlineMode");
  assert.deepEqual([metadata.survivalMode, metadata.deadlineMode], [0, 1]);
  goals.toggleTimeGoal(metadata, "deadlineMode");
  assert.equal(metadata.deadlineMode, 0);
});

test("resources come from our city, from any selling city or from their raw material", () => {
  const { scenario } = emptyScenario();
  addCity(scenario, 0, { cityType: 0, sold: [ResourceId.Grain, ResourceId.Clay] });
  assert.equal(resourceAvailable(scenario, ResourceId.Bricks), true);
  assert.equal(resourceAvailable(scenario, ResourceId.Beer), false);
  addCity(scenario, 1, { cityType: 5, sold: [ResourceId.Copper] });
  assert.equal(resourceAvailable(scenario, ResourceId.Weapons), false);
  scenario.metadata.allowedBuildings[AllowedBuilding.AllowedWeaponsmith] = 1;
  assert.equal(resourceAvailable(scenario, ResourceId.Weapons), true);
});

test("buildings without their goods are refused and withdrawn", () => {
  const { scenario } = emptyScenario();
  const allowed = scenario.metadata.allowedBuildings;
  assert.equal(togglePermission(scenario, AllowedBuilding.AllowedMortuary), 48);
  assert.equal(togglePermission(scenario, AllowedBuilding.AllowedArchersFort), 70);
  assert.equal(togglePermission(scenario, AllowedBuilding.AllowedBazaar), 0);
  assert.equal(allowed[AllowedBuilding.AllowedBazaar], 1);
  allowed[AllowedBuilding.AllowedMortuary] = 1;
  allowed[AllowedBuilding.AllowedInfantryFort] = 1;
  assert.equal(withdrawForPopup(scenario), 54);
  assert.equal(withdrawForPopup(scenario), 72);
  assert.equal(withdrawForPopup(scenario), 0);
  allowed[AllowedBuilding.AllowedInfantryFort] = 1;
  assert.equal(withdrawForWarning(scenario), 188);
});

test("monuments follow the goods and the era, and set the monument rating", () => {
  const { scenario } = emptyScenario();
  const { metadata } = scenario;
  metadata.goalDefinitionIds[1] = 1;
  assert.deepEqual(goals.settleMonuments(scenario), { score: 0, burial: false });
  assert.deepEqual([...metadata.goalDefinitionIds], [0, 0, 0]);
  addCity(scenario, 0, { cityType: 0, sold: [ResourceId.PlainStone, ResourceId.Limestone, ResourceId.Wood, ResourceId.Granite] });
  metadata.monumentEra = 1;
  assert.ok(goals.monumentChoices(scenario, 0).includes(1));
  metadata.goalDefinitionIds[2] = 1;
  metadata.monumentRequiredAmounts[ResourceId.Granite] = 5000;
  metadata.monumentRequiredAmounts[ResourceId.Beer] = 100;
  const { score, burial } = goals.settleMonuments(scenario);
  assert.equal(burial, true);
  assert.ok(score > 0);
  assert.equal(metadata.goalDefinitionIds[0], 1);
  assert.deepEqual([metadata.ratingGoalEnabled[2], metadata.ratingGoals[2]], [1, score]);
  assert.equal(metadata.monumentRequiredAmounts[ResourceId.Granite], 3200);
  assert.equal(metadata.monumentRequiredAmounts[ResourceId.Beer], 0);
  assert.equal(goals.provisionRefusal(scenario, ResourceId.Beer), 28);
  assert.equal(goals.provisionRefusal(scenario, ResourceId.Limestone), 0);
});
