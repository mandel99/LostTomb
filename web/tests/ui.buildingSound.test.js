import { test } from "node:test";
import assert from "node:assert/strict";
import { BuildingType } from "../js/sim/buildMenu.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";
import { buildingInfoSound } from "../js/assets/buildingSounds.js";
import { playBuildingSound } from "../js/ui/buildingSound.js";

/**
 * Builds a game context that records the sound effects it plays.
 * @param {Object} settings settings file values
 * @returns {{played: Array<Array>, effects: Object, settings: Object}} the recording context
 */
function recorder(settings) {
  const played = [];
  return { played, settings, effects: { play: (path, volume, pan) => played.push([path, volume, pan]) } };
}

test("a building sounds by its type, the later file of a type replacing the earlier one", () => {
  assert.equal(buildingInfoSound({ buildingType: BuildingType.Granary }), "audio/wavs/granary1_r.wav");
  assert.equal(buildingInfoSound({ buildingType: BuildingType.Zoo }), "audio/wavs/zoo_r.wav");
  assert.equal(buildingInfoSound({ buildingType: BuildingType.HouseCrudeHut }), null);
  assert.equal(buildingInfoSound({ buildingType: BuildingType.StorageYardUp }), null);
});

test("a fort sounds by the kind of its company", () => {
  const fort = (subtype) => buildingInfoSound({ buildingType: BuildingType.Fort, subtype });
  assert.equal(fort(SOLDIER_TYPES.charioteer), "audio/wavs/f_chariot_r.wav");
  assert.equal(fort(SOLDIER_TYPES.archer), "audio/wavs/f_archer_r.wav");
  assert.equal(fort(SOLDIER_TYPES.infantry), "audio/wavs/f_infantry_r.wav");
  assert.equal(fort(0), null);
});

test("the selection sound follows the sound effects settings", () => {
  const on = recorder({ soundEffectsEnabled: 1, soundEffectsVolume: 40 });
  playBuildingSound(on, { buildingType: BuildingType.Well });
  assert.deepEqual(on.played, [["audio/wavs/well_r.wav", 0.4, 0]]);
  const off = recorder({ soundEffectsEnabled: 0, soundEffectsVolume: 40 });
  playBuildingSound(off, { buildingType: BuildingType.Well });
  assert.deepEqual(off.played, []);
});
