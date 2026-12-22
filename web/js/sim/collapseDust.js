/**
 * Dust clouds of a collapsed or demolished building (native BuildingSpawnDust of game/building/Fire.c, with the tables
 * of game/building/LifecycleData.c). Each cloud is an explosion walker that drifts from the centre of the building
 * toward an offset tile; a collapse raises sixteen clouds and asks for the collapse sound, a demolition four.
 */
import { createWalkerRecord } from "./walkerSpawn.js";
import { setCrossCountry } from "./military/projectiles.js";
import { MinorWalkerType } from "./walkerTypes/minorWalkers.js";

/** Tile offset of the cloud start and its pixel offset, by building size (native lifecycleDustCenter, lifecycleDustPixel). */
const DUST_CENTER = Object.freeze([0, 0, 0, 1, 1, 2]);
const DUST_PIXEL = Object.freeze([0, 7, 14, 7, 14, 7]);
/** Destination tile offset of each cloud (native lifecycleDustOffsets, the low words of the dx and dy cells). */
const DUST_OFFSETS = Object.freeze([
  [0, -6], [-2, -5], [-4, -4], [-5, -2], [-6, 0], [-5, -2], [-4, -4], [-2, -5],
  [0, -6], [-2, -5], [-4, -4], [-5, -2], [-6, 0], [-5, -2], [-4, -4], [-2, -5],
].map((row) => Object.freeze(row)));
/** Speed of each cloud (native lifecycleDustFlags, the low byte of each row). */
const DUST_SPEEDS = Object.freeze([1, 2, 1, 3, 2, 4, 3, 2, 1, 4, 2, 3, 4, 1, 3, 1]);
/** Clouds of a collapse and of a demolition. */
const COLLAPSE_CLOUDS = 16;
const DEMOLITION_CLOUDS = 4;
/** Speed below which a cloud is a slow one (native dustIsSlow, which shares its cell with shipOrder). */
const SLOW_SPEED = 3;
/** Pixels of one tile in the cross-country position. */
const PIXELS_PER_TILE = 15;
/** Direction the clouds are created with (native WalkerDirectionTop). */
const DIRECTION_TOP = 0;
/** Sound effect of a collapse (native SoundEffectRequest 17). */
export const COLLAPSE_SOUND = 17;

/**
 * Raises the dust clouds of a building (native BuildingSpawnDust).
 * @param {Object} state city state with walkers, currentPlayer and the optional soundEffect host hook
 * @param {number} x map column of the building
 * @param {number} y map row of the building
 * @param {number} size building side
 * @param {boolean} collapse true for a collapse (sixteen clouds and the sound), false for a demolition (four)
 * @returns {void}
 */
export function spawnDust(state, x, y, size, collapse) {
  const center = DUST_CENTER[size] ?? 0;
  const pixel = DUST_PIXEL[size] ?? 0;
  const count = collapse ? COLLAPSE_CLOUDS : DEMOLITION_CLOUDS;
  for (let i = 0; i < count; i += 1) {
    const id = createWalkerRecord(state, { owner: state.currentPlayer ?? 0, type: MinorWalkerType.explosion,
      x: center + x, y: y + center, direction: DIRECTION_TOP, maxRoamLength: 0 });
    if (!id) continue;
    const w = state.walkers[id];
    w.crossCountryX = (w.crossCountryX + pixel) << 16 >> 16;
    w.crossCountryY = (w.crossCountryY + pixel) << 16 >> 16;
    w.destinationX = (w.destinationX + DUST_OFFSETS[i][0]) << 16 >> 16;
    w.destinationY = (w.destinationY + DUST_OFFSETS[i][1]) << 16 >> 16;
    setCrossCountry(w, w.crossCountryX, w.crossCountryY, pixel + w.destinationX * PIXELS_PER_TILE,
      pixel + w.destinationY * PIXELS_PER_TILE, false);
    w.crossCountrySetup.speedMultiplier = DUST_SPEEDS[i];
    w.shipOrder = DUST_SPEEDS[i] < SLOW_SPEED ? 1 : 0;
  }
  if (collapse) state.soundEffect?.(state, COLLAPSE_SOUND);
}
