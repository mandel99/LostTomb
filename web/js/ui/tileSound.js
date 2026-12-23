/**
 * Occasional sounds of the city map: now and then a random point of the view is picked, and the building or the terrain
 * there makes one of its sounds at the city sound volume.
 *
 * Original owners: WindowsSimulationAmbientFrame in game/platform/WindowsSimulation.c, game/runtime/AmbientTileLive.c
 * (AmbientTilePlayLive) and the terrain sound names of game/platform/WindowsGameInput.c.
 */
import { buildingMapSounds, wavPath } from "../assets/buildingSounds.js";
import { gridIndex } from "../render/cityGeometry.js";
import { AmbientTerrain } from "./ambientSound.js";
import { screenPan } from "./walkerSound.js";

/** A frame plays a sound when a draw from this many numbers gives FRAME_HIT. */
const FRAME_CHANCES = 50;
const FRAME_HIT = 1;
/** The C runtime random numbers run from 0 up to this value (excluded). */
const RANDOM_RANGE = 32768;
/** Every kind of terrain has this many numbered sounds; a file the game does not have is silent. */
const TERRAIN_SOUND_COUNT = 7;

/**
 * Terrain sound name of a tile without a building.
 * @param {number} terrain terrain flags of the tile
 * @returns {?string} the name before the number, or null when the terrain is silent
 */
function terrainSound(terrain) {
  if (terrain & AmbientTerrain.tree) return "forest";
  if (terrain & AmbientTerrain.rock) return "rock";
  if ((terrain & AmbientTerrain.water) !== 0 && (terrain & AmbientTerrain.outsideMap) === 0) return "water";
  if (terrain & AmbientTerrain.meadow) return "farm";
  return terrain & AmbientTerrain.floodplain ? "flood" : null;
}

/**
 * Chooses the sound of one frame.
 * @param {{random: function(): number, enabled?: boolean, width: number, height: number, tileAt: function(number, number): ?{building: ?Object,
 *   terrain: number}}} view C runtime random numbers, whether the city sound is on, the size of the view and the tile at a point of it (its building record,
 *   null for none, and its terrain flags), null outside the map
 * @returns {?{path: string, x: number}} the sound and its place across the view, or null for a silent frame
 */
export function pickTileSound({ random, enabled = true, width, height, tileAt }) {
  const scale = (count) => Math.trunc((random() * count) / RANDOM_RANGE);
  if (scale(FRAME_CHANCES) !== FRAME_HIT || !enabled) return null;
  const x = scale(width);
  const y = scale(height);
  const tile = tileAt(x, y);
  if (!tile) return null;
  if (tile.building) {
    const sounds = buildingMapSounds(tile.building);
    const path = sounds[scale(sounds.length)];
    return path ? { path, x } : null;
  }
  const name = terrainSound(tile.terrain);
  return name === null ? null : { path: wavPath(`${name}${scale(TERRAIN_SOUND_COUNT) + 1}`), x };
}

/**
 * Runs the tile sounds of one frame of the city window.
 * @param {Object} state city state with buildings
 * @param {Object} map the city renderer
 * @param {function(): number} random C runtime random numbers
 * @param {{play: function(string, number, number): void}|undefined} effects sound effects player
 * @param {{soundCityEnabled?: number, soundCityVolume?: number}} settings settings file values
 * @returns {void}
 */
export function playTileSound(state, map, random, effects, settings) {
  const { width, height } = map.canvas;
  const sound = pickTileSound({ random, enabled: settings?.soundCityEnabled !== 0, width, height, tileAt: (x, y) => {
    const tile = map.tileAt(x, y);
    if (!tile || !map.buildingIds) return null;
    const index = gridIndex(tile.x, tile.y);
    const id = map.buildingIds[index];
    return { building: id !== 0 ? state.buildings?.[id] ?? null : null, terrain: map.terrain[index] };
  } });
  if (sound) effects?.play(sound.path, (settings?.soundCityVolume ?? 100) / 100, screenPan(sound.x, width));
}
