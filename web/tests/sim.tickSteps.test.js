// Tests for the tick steps ported from the TODO list: undo timer, flood countdown, dock water access and the yearly
// festival and request rollovers (undoTimer.js, dockAccess.js, simulationTick.js, finance.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { updateUndoTimer } from "../js/sim/undoTimer.js";
import { hasReachedWaterNeighbor, refreshDockWaterAccess } from "../js/sim/dockAccess.js";
import { advancePlayerOneCountdown } from "../js/sim/simulationTick.js";
import { rolloverYearlyFinance } from "../js/sim/finance.js";

/**
 * Builds an undo record with the given stored buildings. The ids index state.buildings.
 * @param {Object} overrides fields to set on the undo record
 * @returns {Object} undo record
 */
function undoRecord(overrides) {
  return {
    active: 1, enabled: 1, ticks: 5, kind: BuildingType.Dock, count: 1, earthquake: 0, redraw: 0,
    ids: [3], snapshot: [{ gridOffset: 100, buildingType: BuildingType.Road }], ...overrides,
  };
}

test("undo timer does nothing without a timer and cancels when the ticks run out", () => {
  const state = { buildings: [] };
  updateUndoTimer(state);
  assert.equal(state.undoTimer, undefined);
  const undo = undoRecord({ ticks: 0 });
  state.undoTimer = undo;
  updateUndoTimer(state);
  assert.equal(undo.active, 0);
  assert.equal(undo.redraw, 1);
  assert.deepEqual(undo.ids, [0]);
});

test("undo timer counts down a timer-only kind without the building checks", () => {
  const undo = undoRecord({ kind: BuildingType.Road, ticks: 4 });
  const state = { buildings: [], undoTimer: undo };
  updateUndoTimer(state);
  assert.equal(undo.ticks, 3);
  assert.equal(undo.active, 1);
});

test("undo timer cancels when a stored building was undone or moved", () => {
  const undo = undoRecord({});
  const building = { state: BuildingState.InUse, gridOffset: 100, buildingType: BuildingType.Road };
  const state = { buildings: [null, null, null, building], undoTimer: undo };
  updateUndoTimer(state);
  assert.equal(undo.active, 1);
  building.state = BuildingState.Undo;
  updateUndoTimer(state);
  assert.equal(undo.active, 0);
});

test("flood countdown of player one steps down only above zero", () => {
  const state = { cities: [{ floodCityCountdown: 0 }, { floodCityCountdown: 2 }] };
  advancePlayerOneCountdown(state);
  assert.equal(state.cities[1].floodCityCountdown, 1);
  advancePlayerOneCountdown(state);
  advancePlayerOneCountdown(state);
  assert.equal(state.cities[1].floodCityCountdown, 0);
  assert.equal(state.cities[0].floodCityCountdown, 0);
});

test("dock ring reaches water only through a tile of the ring of the footprint", () => {
  const ringTile = 13;
  assert.equal(hasReachedWaterNeighbor((x, y) => x === ringTile && y === 10, 10, 10), true);
  assert.equal(hasReachedWaterNeighbor((x, y) => x === 20 && y === 20, 10, 10), false);
});

test("dock water access is skipped without a river entry", () => {
  const dock = { state: BuildingState.InUse, houseSize: 0, buildingType: BuildingType.Dock, x: 10, y: 10, waterAccessState: 7 };
  const state = { city: {}, grids: {}, buildings: [null, dock], highestBuildingId: 1 };
  refreshDockWaterAccess(state);
  assert.equal(dock.waterAccessState, 7);
});

test("yearly rollover moves the festival cost and the requests to the previous year", () => {
  const city = {
    taxesCollected: [0, 0], taxesUncollected: [0, 0], festivalCostCurrentYear: 5, festivalCostPreviousYear: 0,
    festivalEventsCurrentYear: 7, specialExpensesCurrentYear: 9, specialExpensesPreviousYear: 1,
  };
  rolloverYearlyFinance({ city, buildings: [] });
  assert.equal(city.festivalCostPreviousYear, 5);
  assert.equal(city.festivalCostCurrentYear, 0);
  assert.equal(city.festivalEventsCurrentYear, 0);
  assert.equal(city.specialExpensesPreviousYear, 9);
  assert.equal(city.specialExpensesCurrentYear, 0);
});
