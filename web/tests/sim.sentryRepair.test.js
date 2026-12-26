/**
 * Tests of the sentry repair that follows a rotation or a collapse (native CityRotationRepairSentries): the walker that
 * the repair sends back to its source tile is the current walker of the program, not the sentry that was moved.
 */
import test from "node:test";
import assert from "node:assert/strict";
import { WALKER_CAPACITY, WalkerField } from "../js/sim/cityState.js";
import { SentryAction, repairSentries } from "../js/sim/military/towerSentry.js";
import { routeBytes, routeOwners } from "../js/sim/routeSlotTable.js";

/** Cells per grid row. */
const GRID_WIDTH = 228;
/** Walker type of the wall sentry. */
const SENTRY = 42;
/** Tile of the sentry of the tests and of its tower. */
const POST = Object.freeze({ x: 5, y: 5 });
const TOWER = Object.freeze({ x: 2, y: 3 });

/**
 * A city with one sentry that stands on a marked wall tile.
 * @param {Object} [extra] further state fields
 * @returns {Object} city state
 */
function cityWithSentry(extra = {}) {
  const wallRouting = new Int8Array(GRID_WIDTH * GRID_WIDTH);
  const gridOffset = POST.y * GRID_WIDTH + POST.x;
  wallRouting[gridOffset] = 1;
  const walkers = Array.from({ length: 6 }, (_, id) => ({
    id, state: 0, type: 0, x: 0, y: 0, gridOffset: 0, sourceX: 0, sourceY: 0, destinationX: 0, destinationY: 0, actionState: 0,
    slotLinkId: 0, buildingId: 0,
  }));
  Object.assign(walkers[1], {
    state: 1, type: SENTRY, x: POST.x, y: POST.y, gridOffset, sourceX: TOWER.x, sourceY: TOWER.y, destinationX: 9, destinationY: 8,
    actionState: SentryAction.walking, buildingId: 1, progressOnTile: 3,
  });
  return { grids: { wallRouting }, gridStart: 0, mapWidth: 20, mapHeight: 20, buildings: [null, { ...TOWER }], walkers, ...extra };
}

test("a moved sentry keeps its action: the record past the walker table is sent back in its place", () => {
  const state = cityWithSentry({ currentWalkerId: WALKER_CAPACITY });
  repairSentries(state);
  const sentry = state.walkers[1];
  assert.deepEqual([sentry.x, sentry.y, sentry.previousX, sentry.previousY, sentry.progressOnTile], [4, 4, 4, 4, 0]);
  assert.deepEqual([sentry.crossCountryX, sentry.crossCountryY, sentry.gridOffset], [60, 60, 4 * GRID_WIDTH + 4]);
  assert.deepEqual([sentry.actionState, sentry.destinationX, sentry.destinationY], [SentryAction.walking, 9, 8]);
  const row = routeBytes(state);
  assert.equal(row[WalkerField.actionState.offset], SentryAction.returning);
  assert.equal(row.reduce((count, byte) => count + (byte !== 0 ? 1 : 0), 0), 1, "its source tile, all zero, is its target");
  assert.equal(state.walkers[0].actionState, 0);
});

test("the record past the walker table is sent to the source tile that its own bytes name", () => {
  const state = cityWithSentry({ currentWalkerId: WALKER_CAPACITY });
  const view = new DataView(routeBytes(state).buffer);
  view.setInt16(WalkerField.sourceX.offset, 12, true);
  view.setInt16(WalkerField.sourceY.offset, 7, true);
  repairSentries(state);
  assert.deepEqual([view.getInt16(WalkerField.destinationX.offset, true), view.getInt16(WalkerField.destinationY.offset, true)], [12, 7]);
});

test("a collapse that a walker causes sends that walker back and frees its route slot", () => {
  const state = cityWithSentry({ currentWalkerId: 3 });
  Object.assign(state.walkers[3], { state: 1, type: 11, sourceX: 7, sourceY: 8, destinationX: 1, destinationY: 1, actionState: 2, slotLinkId: 4 });
  routeOwners(state)[4] = 3;
  repairSentries(state);
  const runner = state.walkers[3];
  assert.deepEqual([runner.actionState, runner.destinationX, runner.destinationY, runner.slotLinkId], [SentryAction.returning, 7, 8, 0]);
  assert.equal(routeOwners(state)[4], 0);
  assert.deepEqual([state.walkers[1].x, state.walkers[1].y, state.walkers[1].actionState], [4, 4, SentryAction.walking]);
  assert.equal(routeBytes(state).some((byte) => byte !== 0), false);
});

test("before the first walker loop of the program the unused record 0 is the current walker", () => {
  const state = cityWithSentry();
  repairSentries(state);
  assert.equal(state.walkers[0].actionState, SentryAction.returning);
  assert.equal(state.walkers[1].actionState, SentryAction.walking);
});

test("a sentry with no free tile around is put back on its tower", () => {
  const state = cityWithSentry({ currentWalkerId: WALKER_CAPACITY });
  for (let y = POST.y - 2; y <= POST.y + 2; y += 1) {
    for (let x = POST.x - 2; x <= POST.x + 2; x += 1) state.grids.wallRouting[y * GRID_WIDTH + x] = 1;
  }
  repairSentries(state);
  const sentry = state.walkers[1];
  assert.deepEqual([sentry.x, sentry.y, sentry.sourceX, sentry.sourceY, sentry.actionState], [TOWER.x, TOWER.y, TOWER.x, TOWER.y, SentryAction.patrolling]);
  assert.equal(sentry.gridOffset, TOWER.y * GRID_WIDTH + TOWER.x);
  assert.equal(routeBytes(state).some((byte) => byte !== 0), false);
});
