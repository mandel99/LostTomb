import { test } from "node:test";
import assert from "node:assert/strict";
import { closestBurningRuin, dispatchToFire, FiremanAction } from "../js/sim/walkerTypes/firemen.js";
import { BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";

/** @returns {Object} a city with one fireman and two burning ruins */
function fireCity() {
  const ruin = (id, x, y) => ({ id, state: BuildingState.InUse, buildingType: BuildingType.BurningRuin, x, y,
    distanceFromEntry: 5, ruinHasPlague: 0, walkerId4: 0, roadAccessX: x + 1, roadAccessY: y });
  return { buildings: [null, ruin(1, 10, 10), ruin(2, 20, 20)], walkers: [null],
    burning: { list: [1, 2], count: 2, total: 2, scratch: 0 } };
}

test("the closest unassigned burning ruin is found", () => {
  const state = fireCity();
  assert.equal(closestBurningRuin(state, 18, 18), 2);
  state.buildings[2].walkerId4 = 9;
  assert.equal(closestBurningRuin(state, 18, 18), 1);
});

test("a roaming fireman is sent to the fire after 20 ticks", () => {
  const state = fireCity();
  const walker = { id: 3, x: 12, y: 10, actionState: FiremanAction.roaming, attackTimer: 18 };
  assert.equal(dispatchToFire(state, walker), false);
  assert.equal(dispatchToFire(state, walker), true);
  assert.equal(walker.actionState, FiremanAction.goingToFire);
  assert.equal(walker.destinationX, 11);
  assert.equal(state.buildings[1].walkerId4, 3);
});
