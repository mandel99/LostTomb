// Tests for the minimap overlay metrics (js/render/minimapMetrics.js, native MinimapDrawBuilding providers).
import { test } from "node:test";
import assert from "node:assert/strict";
import { minimapOverlayLevel, overlayPictureOffset } from "../js/render/minimapMetrics.js";
import { OVERLAYS, desirabilityHeight, fertilityHeight } from "../js/render/overlays.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const TILE = { edge: 0, orientation: 0, terrain: 0 };

test("fire risk is hundreds of risk points; the firehouse and a hidden farm face show none", () => {
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, { buildingType: BuildingType.Granary, fireRisk: 450 }, TILE), 4);
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, { buildingType: BuildingType.Firehouse, fireRisk: 450 }, TILE), 0);
  const farm = { buildingType: BuildingType.GrainFarm, fireRisk: 300 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, farm, { ...TILE, edge: 0 }), 0);
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, farm, { ...TILE, edge: 80 }), 3);
});

test("damage tiles holding a road, canal or wall read the heat grid and the architect post shows none", () => {
  const record = { buildingType: BuildingType.Granary, damageRisk: 250 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, record, { ...TILE, terrain: 64, gridOffset: 5, state: { grids: { heat: [0, 0, 0, 0, 0, 340] } } }), 3);
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, record, TILE), 2);
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, { ...record, buildingType: BuildingType.ArchitectPost }, TILE), 0);
});

test("the desirability and fertility overlays read their own grids", () => {
  const record = { buildingType: BuildingType.Granary };
  const tile = { ...TILE, terrain: 8, gridOffset: 1, state: { grids: { fertility: [0, 45], desirability: [0, 0] } } };
  assert.equal(minimapOverlayLevel(OVERLAYS.Fertility, record, tile), fertilityHeight(45));
  assert.equal(minimapOverlayLevel(OVERLAYS.Desirability, record, tile), desirabilityHeight(0, true));
  assert.notEqual(fertilityHeight(45), desirabilityHeight(0, true));
});

test("problems, defenses and goods overlays read the building records", () => {
  const well = { buildingType: BuildingType.Well, houseSize: 0, farmWaterAccess: 0, problemFlag: 0 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Problems, well, TILE), 1);
  assert.equal(well.problemFlag, 1);
  assert.equal(minimapOverlayLevel(OVERLAYS.CityDefenses, { buildingType: BuildingType.Fort }, TILE), 1);
  assert.equal(minimapOverlayLevel(OVERLAYS.CityDefenses, { buildingType: BuildingType.Granary }, TILE), 0);
  const granary = { buildingType: BuildingType.Granary, houseSize: 0, resourceStock: [0, 0, 0, 0, 0, 0, 0] };
  assert.equal(minimapOverlayLevel(OVERLAYS.Grain, granary, { ...TILE, id: 1, state: { buildings: [] } }), 4);
});

test("unported overlays return null and the picture offset clamps at ten levels", () => {
  assert.equal(minimapOverlayLevel(OVERLAYS.UnusedProblems, { buildingType: BuildingType.Granary }, TILE), null);
  const house = { buildingType: 12, houseSize: 1, houseGodCount: 2, houseEntertainment: 30, housePhysicianAccess: 40 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Religion, house, { ...TILE, active: { [BuildingType.TempleRa]: 1 } }), 3);
  assert.equal(minimapOverlayLevel(OVERLAYS.Religion, house, TILE), 0);
  assert.equal(minimapOverlayLevel(OVERLAYS.Entertainment, house, { ...TILE, active: { 31: 1 } }), 7);
  assert.equal(minimapOverlayLevel(OVERLAYS.Physician, house, { ...TILE, active: { 206: 1 } }), 6);
  assert.equal(minimapOverlayLevel(OVERLAYS.Physician, house, TILE), 0);
  assert.equal(minimapOverlayLevel(OVERLAYS.Native, { buildingType: BuildingType.Granary }, TILE), 1);
  assert.equal(overlayPictureOffset(3), 15);
  assert.equal(overlayPictureOffset(14), 50);
});
