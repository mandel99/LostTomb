// Tests of the farm crop drawing (native MapDrawFarm with the extra flag): crop parts, positions and the laborer.
import { test } from "node:test";
import assert from "node:assert/strict";
import { drawFarmCrops } from "../js/render/farmCrops.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { FloodState } from "../js/sim/flood.js";

/**
 * Builds a renderer stand-in that records its draws; every group starts at 1000 times its number.
 * @returns {Object} the renderer stand-in with its draws list
 */
function recorder() {
  const draws = [];
  return {
    draws,
    spriteFrames: new Uint8Array(228 * 228),
    random: new Uint8Array(228 * 228),
    groupRuntimeId: (group) => group * 1000,
    imageHeight: () => 40,
    drawPlainImage: (image, x, y) => draws.push({ kind: "plain", image, x, y }),
    drawRuntimeImage: (image, x, y) => draws.push({ kind: "runtime", image, x, y }),
  };
}

/**
 * City values of one farm with id 1 at map tile 10, 10.
 * @param {Object} farm building fields
 * @param {boolean} floodplain whether the farm is on the floodplain
 * @returns {Object} the city values
 */
function cityWith(farm, floodplain) {
  return {
    buildings: [null, { x: 10, y: 10, size: 3, numWorkers: 0, ...farm }], origin: 0, orientation: 0,
    floodState: FloodState.None, day: 0, tick: 0, locustCountdown: 0,
    isFloodplainFarm: () => floodplain, regionHasWater: () => false,
  };
}

test("a meadow farm draws five crop parts in the native order, four progress steps apart", () => {
  const renderer = recorder();
  drawFarmCrops(renderer, cityWith({ buildingType: BuildingType.GrainFarm, farmProgress: 600 }, false), 1, 100, 200);
  const base = 325 * 1000;
  assert.deepEqual(renderer.draws.map((d) => d.image - base), [5, 0, 2, 0, 0]);
  assert.deepEqual(renderer.draws.map((d) => [d.x, d.y]), [[40, 220], [160, 220], [70, 235], [130, 235], [100, 250]]);
});

test("a staffed floodplain farm with a young crop draws its tending laborer on the middle part", () => {
  const renderer = recorder();
  const city = cityWith({ buildingType: BuildingType.FlaxFarm, farmProgress: 100, numWorkers: 5 }, true);
  renderer.spriteFrames[(10 + 2) * 228 + 10] = 1;
  drawFarmCrops(renderer, city, 1, 100, 200);
  const crops = renderer.draws.filter((d) => d.kind === "plain");
  const laborer = renderer.draws.filter((d) => d.kind === "runtime");
  assert.equal(crops.length, 9);
  assert.equal(laborer.length, 1);
  assert.equal(laborer[0].image, 158 * 1000 + 1);
  assert.deepEqual([laborer[0].x, laborer[0].y], [130, 260]);
});

test("a floodplain farm whose region holds water draws nothing", () => {
  const renderer = recorder();
  const city = cityWith({ buildingType: BuildingType.FlaxFarm, farmProgress: 100 }, true);
  city.regionHasWater = () => true;
  drawFarmCrops(renderer, city, 1, 100, 200);
  assert.equal(renderer.draws.length, 0);
});
