// Tests for the minimap overlay metrics (js/render/minimapMetrics.js, native MinimapDrawBuilding providers).
import { test } from "node:test";
import assert from "node:assert/strict";
import { minimapOverlayLevel, overlayPictureOffset } from "../js/render/minimapMetrics.js";
import { OVERLAYS } from "../js/render/overlays.js";
import { BuildingType } from "../js/sim/buildMenu.js";

const TILE = { edge: 0, orientation: 0, terrain: 0 };

test("fire risk is hundreds of risk points; the firehouse and a hidden farm face show none", () => {
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, { buildingType: BuildingType.Granary, fireRisk: 450 }, TILE), 4);
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, { buildingType: BuildingType.Firehouse, fireRisk: 450 }, TILE), 0);
  const farm = { buildingType: BuildingType.GrainFarm, fireRisk: 300 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, farm, { ...TILE, edge: 0 }), 0);
  assert.equal(minimapOverlayLevel(OVERLAYS.Fire, farm, { ...TILE, edge: 80 }), 3);
});

test("damage tiles holding a road, canal or wall are not ported and the architect post shows none", () => {
  const record = { buildingType: BuildingType.Granary, damageRisk: 250 };
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, record, { ...TILE, terrain: 64 }), null);
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, record, TILE), 2);
  assert.equal(minimapOverlayLevel(OVERLAYS.Damage, { ...record, buildingType: BuildingType.ArchitectPost }, TILE), 0);
});

test("unported overlays return null and the picture offset clamps at ten levels", () => {
  assert.equal(minimapOverlayLevel(OVERLAYS.Religion, { buildingType: BuildingType.Granary }, TILE), null);
  assert.equal(minimapOverlayLevel(OVERLAYS.Native, { buildingType: BuildingType.Granary }, TILE), 1);
  assert.equal(overlayPictureOffset(3), 15);
  assert.equal(overlayPictureOffset(14), 50);
});
