/** Tests of the tools that lay tiles instead of a building: plaza, gardens, irrigation ditch and the water lift plan. */
import { test } from "node:test";
import assert from "node:assert/strict";
import { commitCanal } from "../js/sim/canalPlacement.js";
import { dragPreview, isDragType } from "../js/sim/constructionDrag.js";
import { commitSurfacePaint } from "../js/sim/surfacePaint.js";
import { planWaterLiftConnection, setConstructionMarks } from "../js/sim/waterLiftConnection.js";
import { BuildingType, BuildMenuRow } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const CELLS = MAP_SIDE * MAP_SIDE;
const ROAD = 64;
const GARDEN = 32;
const CANAL = 256;
const BUILDABLE = 8192;
const PLAZA_FLAG = 128;
const MODELS = {
  [BuildingType.Plaza]: { cost: 15 }, [BuildingType.Gardens]: { cost: 12 }, [BuildingType.Road]: { cost: 4 },
  [BuildingType.IrrigationDitch]: { cost: 5 }, [BuildingType.WaterLift]: { cost: 30 },
};

/** @returns {{grids: Object, state: Object}} open ground of the city size and a funded city */
function openCity() {
  const grids = {
    images: new Uint32Array(CELLS), buildingIds: new Int16Array(CELLS), footprints: new Uint8Array(CELLS),
    edges: new Uint8Array(CELLS), terrain: new Uint32Array(CELLS), random: new Uint8Array(CELLS),
    canalWater: new Uint8Array(CELLS), citizenRouting: new Int8Array(CELLS).fill(4),
    imageBases: { canal: 1000, floodplainEdge: 2000, floodplainRoad: 3000, plazaRoad: 4000, pavedRoad: 5000, dirtRoad: 6000 },
  };
  const buildings = Array.from({ length: 10 }, (_, id) => ({ id, state: 0, buildingType: 0 }));
  const state = { grids, buildings, walkers: [], city: { treasury: 1000, constructionCurrentYear: 0 }, currentCity: 0, gridStart: 0, onEvent: null };
  return { grids, state };
}

test("a plaza paints buildable roads only and charges the new tiles to the construction expense", () => {
  const { grids, state } = openCity();
  for (const x of [20, 21, 22]) grids.terrain[gridIndex(x, 20)] = ROAD | BUILDABLE;
  grids.terrain[gridIndex(23, 20)] = ROAD;
  grids.footprints[gridIndex(20, 20)] = PLAZA_FLAG;
  assert.equal(dragPreview(grids, state, BuildingType.Plaza, 19, 20, 24, 20, MODELS).cost, 30);
  const result = commitSurfacePaint(grids, state, null, BuildingType.Plaza, { x: 24, y: 20 }, { x: 19, y: 20 }, MODELS);
  assert.deepEqual(result, { count: 2, cost: 30 });
  assert.deepEqual([state.city.treasury, state.city.constructionCurrentYear], [970, 30]);
  assert.equal(grids.footprints[gridIndex(22, 20)] & PLAZA_FLAG, PLAZA_FLAG);
  assert.equal(grids.footprints[gridIndex(23, 20)] & PLAZA_FLAG, 0);
  assert.ok(state.buildings.every((b) => b.buildingType === 0));
});

test("gardens paint clear ground and refuse a rectangle with a scenario entry point", () => {
  const { grids, state } = openCity();
  grids.terrain[gridIndex(31, 30)] = ROAD;
  const result = commitSurfacePaint(grids, state, null, BuildingType.Gardens, { x: 30, y: 30 }, { x: 32, y: 30 }, MODELS);
  assert.equal(result.count, 2);
  assert.equal(grids.terrain[gridIndex(30, 30)] & GARDEN, GARDEN);
  assert.equal(grids.terrain[gridIndex(31, 30)] & GARDEN, 0);
  state.scenarioEntries = { primaryX: [41], primaryY: [40] };
  assert.equal(commitSurfacePaint(grids, state, null, BuildingType.Gardens, { x: 40, y: 40 }, { x: 42, y: 40 }, MODELS), null);
});

test("an irrigation ditch lays canal tiles with dry images and no building record", () => {
  const { grids, state } = openCity();
  const preview = dragPreview(grids, state, BuildingType.IrrigationDitch, 50, 50, 53, 50, MODELS);
  assert.equal(preview.cost, 20);
  assert.ok(grids.terrain.every((flags) => flags === 0));
  const result = commitCanal(grids, state, null, { x: 50, y: 50 }, { x: 53, y: 50 }, MODELS);
  assert.deepEqual(result, { count: 4, cost: 20 });
  for (const x of [50, 51, 52, 53]) {
    assert.equal(grids.terrain[gridIndex(x, 50)] & CANAL, CANAL);
    assert.ok(grids.images[gridIndex(x, 50)] >= 1048);
  }
  assert.ok(state.buildings.every((b) => b.buildingType === 0));
  assert.equal(state.city.constructionCurrentYear, 20);
});

test("a road over existing road tiles costs only the new tiles", () => {
  const { grids, state } = openCity();
  grids.terrain[gridIndex(61, 60)] = ROAD;
  assert.equal(dragPreview(grids, state, BuildingType.Road, 60, 60, 62, 60, MODELS).cost, 8);
});

test("the water lift plan adds the canal between the ends and marks both blocks", () => {
  const { grids, state } = openCity();
  assert.equal(isDragType(BuildMenuRow.WaterLiftTool), false);
  assert.deepEqual(planWaterLiftConnection(grids, state, 70, 70, 70, 70, MODELS), { cost: 30, marks: [] });
  assert.equal(planWaterLiftConnection(grids, state, 70, 70, 72, 70, MODELS).cost, 0);
  // Ends at 72 and 78 on the row: seven canal tiles and two lifts.
  const plan = planWaterLiftConnection(grids, state, 70, 70, 80, 70, MODELS);
  assert.equal(plan.cost, 7 * 5 + 60);
  assert.equal(plan.marks.length, 18);
  setConstructionMarks(grids, plan.marks);
  assert.equal(grids.footprints[gridIndex(70, 70)], 16);
  setConstructionMarks(grids);
  assert.ok(grids.footprints.every((bits) => bits === 0));
  grids.terrain[gridIndex(81, 70)] = 1;
  assert.equal(planWaterLiftConnection(grids, state, 70, 70, 80, 70, MODELS).cost, 0);
});
