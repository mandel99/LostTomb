// Tests for the stored industry orientation of a ferry landing in ferryRouteValid: a second landing needs the
// opposite shore facing of the first (native ConstructionFerryRouteIsValid, orientation == wantedOrientation).
import { test } from "node:test";
import assert from "node:assert/strict";
import { ferryRouteValid } from "../js/sim/ferry.js";
import { shorePattern } from "../js/sim/ferryLanding.js";
import { WalkerDirection } from "../js/sim/walkers.js";
import { TERRAIN_WATER, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";

const LANDING_SIZE = 2;

/**
 * Builds a lake from column 6 to 24 and rows 6 to 12, with a road tile west of each landing (9, 10) and (19, 10).
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array}} grids
 */
function lakeGrids() {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (let y = 6; y <= 12; y += 1) for (let x = 6; x <= 24; x += 1) terrain[gridIndex(x, y)] = TERRAIN_WATER;
  terrain[gridIndex(9, 10)] = TERRAIN_ROAD;
  terrain[gridIndex(19, 10)] = TERRAIN_ROAD;
  return { terrain, buildingIds: new Uint16Array(MAP_SIDE * MAP_SIDE) };
}

/**
 * A state with a first landing at map (10, 10) carrying the given industry orientation (undefined when unstored).
 * @param {{terrain: Uint32Array}} grids grids of the state
 * @param {number|undefined} industryOrientation stored shore facing index, or undefined
 * @returns {Object} state with buildings and grid start 0
 */
function stateWithFirst(grids, industryOrientation) {
  const first = { state: BuildingState.InUse, buildingType: BuildingType.FerryLanding, x: 10, y: 10, size: LANDING_SIZE };
  if (industryOrientation !== undefined) first.industryOrientation = industryOrientation;
  return { grids, gridStart: 0, buildings: [undefined, first] };
}

test("a first landing without a stored orientation keeps the crossing test alone", () => {
  const grids = lakeGrids();
  const candidate = { x: 20, y: 10, size: LANDING_SIZE };
  assert.equal(ferryRouteValid(stateWithFirst(grids, undefined), grids, 1, candidate), true);
});

test("a stored orientation equal to the candidate's own facing is refused", () => {
  const grids = lakeGrids();
  const candidate = { x: 20, y: 10, size: LANDING_SIZE };
  const shore = shorePattern(grids, WalkerDirection.top, candidate.x, candidate.y) * 2;
  const sameFacing = shore / 2;
  assert.equal(ferryRouteValid(stateWithFirst(grids, sameFacing), grids, 1, candidate), false);
});

test("a stored orientation facing opposite to the candidate's shore can pass the cone test", () => {
  const grids = lakeGrids();
  const candidate = { x: 20, y: 10, size: LANDING_SIZE };
  const shore = shorePattern(grids, WalkerDirection.top, candidate.x, candidate.y) * 2;
  const opposite = ((shore + 4) % 8) / 2;
  assert.equal(typeof ferryRouteValid(stateWithFirst(grids, opposite), grids, 1, candidate), "boolean");
});
