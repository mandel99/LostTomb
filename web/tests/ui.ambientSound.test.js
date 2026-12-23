// Tests for the ambient sound of the city (js/ui/ambientSound.js): the votes of the tiles, the tracks and the fades.
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  AmbientKind, AmbientSound, AmbientTerrain as T, ambientScores, ambientVolume, buildingAmbientKind, kindTrack, leadingKind, middleTiles,
  terrainAmbientKind,
} from "../js/ui/ambientSound.js";
import { gridIndex, projectedCell } from "../js/render/cityGeometry.js";
import { cameraForCorner } from "../js/render/cameraBounds.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { LOCUST_SOUND } from "../js/sim/locusts.js";

/** Ambient channel that records what it plays. */
const channel = () => ({
  volume: 1, playing: false, played: [],
  play(path) { this.played.push(path); this.playing = true; },
  stop() { this.playing = false; },
});
const settings = { soundCityEnabled: 1, soundCityVolume: 40 };
const water = [{ building: 0, terrain: T.water }];
const view = (extra = {}) => ({ scrolling: false, listening: true, tiles: () => water, ...extra });

test("the ambient volume follows the city sound volume from 0 to 100", () => {
  assert.equal(ambientVolume({ soundCityVolume: 50 }), 0.5);
  assert.equal(ambientVolume({ soundCityVolume: 250 }), 1);
  assert.equal(ambientVolume({ soundCityVolume: -5 }), 0);
  assert.equal(ambientVolume({}), 1);
});

test("buildings and terrain vote for their surroundings", () => {
  assert.equal(buildingAmbientKind(BuildingType.HouseCrudeHut), AmbientKind.housing);
  assert.equal(buildingAmbientKind(BuildingType.Firehouse), AmbientKind.housing);
  assert.equal(buildingAmbientKind(BuildingType.Granary), AmbientKind.industry);
  assert.equal(buildingAmbientKind(BuildingType.Sphinx), AmbientKind.monument);
  assert.equal(buildingAmbientKind(BuildingType.GrainFarm), AmbientKind.none);
  assert.equal(terrainAmbientKind(T.water | T.rock), AmbientKind.water);
  assert.equal(terrainAmbientKind(T.water | T.outsideMap), AmbientKind.desert);
  assert.equal(terrainAmbientKind(T.marshland), AmbientKind.floodplain);
  assert.equal(terrainAmbientKind(T.shrub), AmbientKind.vegetation);
  assert.equal(terrainAmbientKind(T.groundwater), AmbientKind.meadow);
});

test("the first kind with the most votes leads", () => {
  const scores = ambientScores([{ building: 0, terrain: T.rock }, { building: BuildingType.Granary, terrain: 0 }]);
  assert.equal(leadingKind(scores), AmbientKind.industry);
  assert.equal(leadingKind(ambientScores([])), AmbientKind.none);
});

test("the housing track follows the population", () => {
  assert.equal(kindTrack(AmbientKind.housing, 499), "audio/ambient/housing1.mp3");
  assert.equal(kindTrack(AmbientKind.housing, 500), "audio/ambient/housing2.mp3");
  assert.equal(kindTrack(AmbientKind.housing, 8000), "audio/ambient/housing5.mp3");
  assert.equal(kindTrack(AmbientKind.none, 0), null);
});

test("the tiles in the middle of the view are counted", () => {
  const size = 228 * 228;
  const canvas = { width: 838, height: 768 };
  const corner = { row: 200, column: 100 };
  const map = {
    canvas, viewTurn: 0, viewport: { widthTiles: 14, heightTiles: 50 }, camera: cameraForCorner(corner.row, corner.column, 0, canvas.width, canvas.height),
    terrain: new Uint32Array(size), buildingIds: new Uint16Array(size), edges: new Uint8Array(size).fill(64),
  };
  assert.equal(middleTiles(map, []).length, 25);
  // Middle cell: row 200 - 8 + (50 + 14) / 2, column 100 - 4 + (14 + 6) / 2.
  for (let y = 0; y < 228; y += 1) {
    for (let x = 0; x < 228; x += 1) {
      const cell = projectedCell(x, y, 0);
      if (cell.row === 224 && cell.column === 106) map.terrain[gridIndex(x, y)] = T.rock;
      if (cell.row === 226 && cell.column === 108) map.edges[gridIndex(x, y)] = 0;
      if (cell.row === 227 && cell.column === 106) map.terrain[gridIndex(x, y)] = T.tree;
    }
  }
  const tiles = middleTiles(map, []);
  assert.equal(tiles.length, 24);
  assert.deepEqual(tiles.filter(({ terrain }) => terrain !== 0), [{ building: 0, terrain: T.rock }]);
});

test("a track starts silent, rises to the city volume, and fades out while the view scrolls", () => {
  const loop = channel();
  const sound = new AmbientSound(null, loop);
  sound.sync({}, settings, view());
  assert.deepEqual([loop.played, loop.volume], [["audio/ambient/water.mp3"], 0]);
  for (let frame = 0; frame < 20; frame += 1) sound.sync({}, settings, view());
  assert.equal(loop.volume, 0.4);
  assert.equal(loop.played.length, 1);
  sound.sync({}, settings, view({ scrolling: true }));
  assert.equal(loop.volume, 0.35);
  for (let frame = 0; frame < 8; frame += 1) sound.sync({}, settings, view({ scrolling: true }));
  assert.equal(loop.playing, false);
});

test("another window or the city sound switch silences the ambience", () => {
  const loop = channel();
  const sound = new AmbientSound(null, loop);
  sound.sync({}, settings, view());
  sound.sync({}, settings, view({ listening: false }));
  assert.equal(loop.playing, false);
  sound.sync({}, settings, view());
  assert.equal(loop.playing, true);
  sound.sync({}, { ...settings, soundCityEnabled: 0 }, view());
  assert.equal(loop.playing, false);
});

test("an event track replaces the ambience until its countdown ends", () => {
  const loop = channel();
  const sound = new AmbientSound(null, loop);
  const state = { locustSound: { ...LOCUST_SOUND }, locustCountdown: 3 };
  sound.sync({}, settings, view());
  sound.sync(state, settings, view());
  sound.sync(state, settings, view({ listening: false }));
  assert.equal(loop.played.at(-1), LOCUST_SOUND.track);
  assert.deepEqual([loop.playing, loop.volume], [true, 0.4]);
  state.locustSound = null;
  state.locustCountdown = 0;
  sound.sync(state, settings, view());
  assert.equal(loop.played.at(-1), "audio/ambient/water.mp3");
});
