// Tests for the sounds of the map tiles (js/ui/tileSound.js) and the building sounds (js/assets/buildingSounds.js).
import { test } from "node:test";
import assert from "node:assert/strict";
import { pickTileSound } from "../js/ui/tileSound.js";
import { buildingInfoSound, buildingMapSounds } from "../js/assets/buildingSounds.js";
import { AmbientTerrain as T } from "../js/ui/ambientSound.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { SOLDIER_TYPES } from "../js/sim/military/soldiers.js";

/** Random numbers in a row; HIT makes the frame play a sound. */
const HIT = 1000;
const sequence = (...values) => () => values.shift();
const pick = (tile, ...values) => pickTileSound({ random: sequence(HIT, 16384, 0, ...values), width: 800, height: 600, tileAt: () => tile });

test("only one draw in fifty plays a sound", () => {
  assert.equal(pickTileSound({ random: sequence(0), width: 800, height: 600, tileAt: () => assert.fail() }), null);
  assert.equal(pickTileSound({ random: sequence(HIT), enabled: false, width: 800, height: 600, tileAt: () => assert.fail() }), null);
});

test("terrain plays one of its seven sounds, trees first", () => {
  assert.deepEqual(pick({ building: null, terrain: T.tree | T.meadow }, 0), { path: "audio/wavs/forest1.wav", x: 400 });
  assert.equal(pick({ building: null, terrain: T.water }, 32767).path, "audio/wavs/water7.wav");
  assert.equal(pick({ building: null, terrain: T.floodplain }, 0).path, "audio/wavs/flood1.wav");
  assert.equal(pick({ building: null, terrain: 0 }), null);
  assert.equal(pick(null), null);
});

test("a building plays one of its own sounds", () => {
  assert.equal(pick({ building: { buildingType: BuildingType.Gardens }, terrain: T.tree }, 16384).path, "audio/wavs/park2.wav");
  assert.equal(pick({ building: { buildingType: BuildingType.HouseCrudeHut }, terrain: 0 }, 0).path, "audio/wavs/housing.wav");
  assert.equal(pick({ building: { buildingType: BuildingType.Road }, terrain: 0 }, 0), null);
});

test("a fort sounds like its soldiers", () => {
  const fort = (subtype) => ({ buildingType: BuildingType.Fort, subtype });
  assert.equal(buildingInfoSound(fort(SOLDIER_TYPES.archer)), "audio/wavs/f_archer_r.wav");
  assert.equal(buildingInfoSound(fort(0)), null);
  assert.deepEqual(buildingMapSounds(fort(0)), ["audio/wavs/f_infantry.wav"]);
  assert.deepEqual(buildingMapSounds(fort(SOLDIER_TYPES.charioteer)), ["audio/wavs/f_chariot.wav"]);
});

test("the last info sound of a type wins and its map sounds add up", () => {
  assert.equal(buildingInfoSound({ buildingType: BuildingType.Zoo }), "audio/wavs/zoo_r.wav");
  assert.deepEqual(buildingMapSounds({ buildingType: BuildingType.Zoo }), ["audio/wavs/bullfight.wav", "audio/wavs/zoo_r.wav"]);
  assert.equal(buildingInfoSound({ buildingType: BuildingType.HouseCrudeHut }), null);
});
