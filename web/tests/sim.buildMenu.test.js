// Tests for the build menu rules (sim/buildMenu.js): the native table on synthetic environments and,
// when the game folder is present, on a real save. Real-save tests skip when the game files are absent.
import { test } from "node:test";
import assert from "node:assert/strict";
import { gameFile } from "./gameFiles.js";
import { parseSaveGame, scenarioInfo } from "../js/assets/saveFile.js";
import { createCityState } from "../js/sim/cityState.js";
import { parseBuildingModel } from "../js/assets/modelFiles.js";
import {
  BUILD_MENU_TYPES, SIDEBAR_CATEGORY_ORDER, TUTORIAL_RULES, BuildMenuGroup, BuildMenuRow, BuildingType,
  AllowedBuilding, updateBuildMenu, countBuildMenuItems, sidebarCategoryEnabled, buildMenuRows,
} from "../js/sim/buildMenu.js";

const SAVE_PATH = "Bubastis.sav";
const MODEL_PATH = "Pharaoh_Model_Normal.txt";

/** @returns {number[]} permission array indexed by AllowedBuilding slot with the listed slots set */
function allowList(...slots) {
  const list = [];
  for (const slot of slots) list[slot] = 1;
  return list;
}

test("menu table: 38 groups of 30 slots and the sidebar order", () => {
  assert.equal(BUILD_MENU_TYPES.length, 38);
  for (const group of BUILD_MENU_TYPES) assert.equal(group.length, 30);
  assert.deepEqual(BUILD_MENU_TYPES[BuildMenuGroup.MenuHousing].slice(0, 2), [BuildingType.HouseCrudeHut, 0]);
  assert.deepEqual(BUILD_MENU_TYPES[BuildMenuGroup.MenuFood].slice(0, 3),
    [BuildMenuRow.SubmenuFarms, BuildMenuRow.WaterLiftTool, BuildingType.IrrigationDitch]);
  assert.equal(SIDEBAR_CATEGORY_ORDER.length, 12);
  assert.equal(TUTORIAL_RULES.length, 26);
});

test("editor and cheat modes enable every slot", () => {
  assert.ok(updateBuildMenu({ cheatAllowAll: true }).every((flag) => flag === 1));
  assert.ok(updateBuildMenu({ editorActive: true }).every((flag) => flag === 1));
});

test("scenario permissions gate the storage group", () => {
  const storage = BuildMenuGroup.MenuStorage;
  const granted = { missionId: 3, allowedBuildings: allowList(AllowedBuilding.AllowedGranary) };
  assert.equal(countBuildMenuItems(granted, storage), 1);
  const enabled = updateBuildMenu(granted);
  assert.equal(enabled[storage * 30 + 0], 1, "Granary is allowed");
  assert.equal(enabled[storage * 30 + 3], 0, "Dock is not allowed");
  assert.deepEqual(buildMenuRows(granted, storage).map((row) => row.type), [BuildingType.Granary]);
});

test("tutorial flags gate the firehouse of mission 0", () => {
  const base = { missionId: 0, finalMissionId: 0, allowedBuildings: [] };
  const firehouse = (flags) => updateBuildMenu({ ...base, tutorialFlags: flags })[BuildMenuGroup.MenuMunicipal * 30];
  assert.equal(firehouse([]), 0, "the tutorial flag is off");
  assert.equal(firehouse([1]), 1, "the tutorial flag is on");
});

test("police station is off in mission 0 of a standard scenario", () => {
  const enabled = updateBuildMenu({ missionId: 0, tutorialFlags: [1] });
  const slot = BUILD_MENU_TYPES[BuildMenuGroup.MenuMunicipal].indexOf(BuildingType.PoliceStation);
  assert.equal(enabled[BuildMenuGroup.MenuMunicipal * 30 + slot], 0);
});

test("sidebar reports twelve categories in the native order", () => {
  const flags = sidebarCategoryEnabled({ missionId: 3, finalMissionId: 3 });
  assert.equal(flags.length, 12);
  assert.equal(flags[0], true, "housing is always shown");
  assert.equal(flags[SIDEBAR_CATEGORY_ORDER.indexOf(BuildMenuGroup.MenuStorage)], false);
});

test("monument popup rows use the monument text and skip owned goals", () => {
  const env = { missionId: 3, goalTextIds: [5, 5, 0], goalDefinitionIds: [11, 12, 13] };
  assert.equal(countBuildMenuItems(env, BuildMenuGroup.MenuMonuments), 2);
  const rows = buildMenuRows(env, BuildMenuGroup.MenuMonuments);
  assert.deepEqual(rows.map((row) => row.text), [[198, 11], [198, 12]]);
  assert.ok(rows.every((row) => row.cost === 0 && row.submenu === null));
});

test("popup rows carry the model cost and the submenu of the row", () => {
  const env = {
    missionId: 3,
    allowedBuildings: allowList(AllowedBuilding.AllowedWalls, AllowedBuilding.AllowedGranary),
    models: [],
  };
  env.models[BuildingType.Granary] = { cost: 25 };
  const granary = buildMenuRows(env, BuildMenuGroup.MenuStorage)[0];
  assert.deepEqual(granary, { row: 0, type: BuildingType.Granary, text: [28, BuildingType.Granary], cost: 25, submenu: null });

  const military = buildMenuRows(env, BuildMenuGroup.MenuMilitary);
  const stone = military.find((row) => row.type === BuildMenuRow.SubmenuStoneDefenses);
  assert.equal(stone.submenu, BuildMenuGroup.MenuStoneDefenses);
});

test("real save: every group's rows agree with its count", { skip: !gameFile(SAVE_PATH) && "no game files" }, () => {
  const parsed = parseSaveGame(gameFile(SAVE_PATH));
  const state = createCityState(parsed);
  const info = scenarioInfo(parsed);
  const allowedBuildings = info.allowedBuildingSlots;
  const models = [];
  const modelFile = gameFile(MODEL_PATH);
  if (modelFile) {
    for (const row of parseBuildingModel(modelFile).buildings) {
      if (row.typeId !== null) models[row.typeId] = { cost: row.fields[0] };
    }
  }
  const env = {
    missionId: new Int8Array(parsed.sections.missionId.data.buffer, parsed.sections.missionId.data.byteOffset, 1)[0],
    isCustomScenario: parsed.sections.isCustomScenario.data[0] !== 0,
    allowedBuildings,
    godStatus: info.godStatus,
    buildings: state.buildings,
    models,
  };
  const enabled = updateBuildMenu(env);
  assert.equal(enabled.length, 38 * 30);
  assert.equal(enabled[BuildMenuGroup.MenuHousing * 30], 1, "the first house is always buildable");
  assert.equal(sidebarCategoryEnabled(env)[0], true);
  for (let group = 0; group < 38; group += 1) {
    const count = countBuildMenuItems(env, group);
    const rows = buildMenuRows(env, group);
    assert.ok(rows.length <= count, `group ${group}: ${rows.length} rows for ${count} items`);
    for (const row of rows) {
      assert.ok(Number.isInteger(row.cost) && row.cost >= 0, `group ${group}: cost of ${row.type}`);
    }
  }
});
