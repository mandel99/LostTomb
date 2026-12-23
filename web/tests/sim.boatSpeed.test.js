// Tests for the boat speed cadence (js/sim/boatSpeed.js): the fast run, the rest and the slow pace of a timed boat.
import { test } from "node:test";
import assert from "node:assert/strict";
import { boatSpeedTick } from "../js/sim/boatSpeed.js";

/** Type columns of the fixture boat: speed, fast run tile limit and active move call limit. */
const MODEL = Object.freeze({ speed: 4, fastRunTileLimit: 2, activeMoveCallLimit: 3 });
/** Pace ticks of the rest and of the slow pace (native 200). */
const PACE_TICKS = 200;

/**
 * Creates a boat walker record at a tile heading in one direction.
 * @param {Object} [fields] overrides of the record
 * @returns {Object} boat walker record
 */
function makeBoat(fields = {}) {
  return { x: 1, y: 1, direction: 0, previousDirection: 0, paceTicks: 0, movementPhase: 0, marchTilesMoved: 0, ...fields };
}

test("a timed boat fast-runs, then rests after its active move call limit, then sails slowly", () => {
  const boat = makeBoat();
  const speeds = [];
  for (let tick = 0; tick < 3; tick += 1) speeds.push(boatSpeedTick(boat, MODEL, true));
  assert.deepEqual(speeds, [8, 8, 0], "two fast moves, then the boat stops for its rest");
  for (let tick = 0; tick < PACE_TICKS; tick += 1) assert.equal(boatSpeedTick(boat, MODEL, true), 0);
  assert.equal(boatSpeedTick(boat, MODEL, true), 1, "the slow pace is 40 percent of the speed");
});

test("an untimed boat always moves at double speed, capped at the fast limit", () => {
  assert.equal(boatSpeedTick(makeBoat(), MODEL, false), 8);
  assert.equal(boatSpeedTick(makeBoat(), { ...MODEL, speed: 10 }, false), 18);
});

test("a boat that has moved its fast run tiles in a straight line sails at its type speed", () => {
  const boat = makeBoat();
  const model = { ...MODEL, activeMoveCallLimit: 100 };
  const speeds = [boatSpeedTick(boat, model, true)];
  boat.x += 1;
  speeds.push(boatSpeedTick(boat, model, true));
  assert.deepEqual(speeds, [8, 4]);
});
