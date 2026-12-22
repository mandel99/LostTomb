// Tests of the collapse dust clouds (collapseDust.js) and the monument test of the fire spread (fire.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { COLLAPSE_SOUND, spawnDust } from "../js/sim/collapseDust.js";
import { buildingIsNotMonument } from "../js/sim/fire.js";
import { MinorWalkerType } from "../js/sim/walkerTypes/minorWalkers.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { WalkerState } from "../js/sim/cityState.js";

/**
 * A city state with an empty walker table.
 * @returns {Object} the state
 */
function emptyState() {
  const walkers = [null];
  for (let i = 1; i < 30; i += 1) walkers.push({ id: i, state: WalkerState.Unused });
  return { walkers, mapOrigin: 0, currentPlayer: 0 };
}

test("a collapse raises sixteen clouds from the building centre and asks for the collapse sound", () => {
  const state = emptyState();
  const sounds = [];
  state.soundEffect = (st, sound) => sounds.push(sound);
  spawnDust(state, 20, 30, 3, true);
  const clouds = state.walkers.filter((w) => w && w.state === WalkerState.Alive);
  assert.equal(clouds.length, 16);
  assert.ok(clouds.every((w) => w.type === MinorWalkerType.explosion));
  const first = clouds[0];
  assert.equal(first.x, 21);
  assert.equal(first.crossCountryX, 21 * 15 + 7);
  assert.equal(first.destinationX, 21);
  assert.equal(first.destinationY, 31 - 6);
  assert.equal(first.crossCountrySetup.speedMultiplier, 1);
  assert.equal(first.shipOrder, 1);
  assert.deepEqual(sounds, [COLLAPSE_SOUND]);
});

test("a demolition raises four clouds and no sound", () => {
  const state = emptyState();
  let sounded = false;
  state.soundEffect = () => { sounded = true; };
  spawnDust(state, 5, 5, 1, false);
  assert.equal(state.walkers.filter((w) => w && w.state === WalkerState.Alive).length, 4);
  assert.equal(sounded, false);
});

test("a fire spreads to the large obelisk but not to the monuments of the native list", () => {
  assert.equal(buildingIsNotMonument({ buildingType: BuildingType.Pyramid }), false);
  assert.equal(buildingIsNotMonument({ buildingType: BuildingType.SmallObelisk }), false);
  assert.equal(buildingIsNotMonument({ buildingType: BuildingType.LargeObelisk }), true);
  assert.equal(buildingIsNotMonument({ buildingType: BuildingType.Granary }), true);
});
