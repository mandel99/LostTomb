/**
 * Service visit decay (TickStepServiceDecay, tick phase 45, so once a day). On every twentieth day each packed visit
 * cell loses one from every nonzero channel. Native owner: game/map/ServiceVisit.c (MapServiceVisitDecay) with the grid of
 * ChunkServiceVisits and the counter of game/platform/WindowsSimulation.c.
 * The native pass walks only the map rows (the row spans of MapGridInitialize, game/map/SceneGrid.c). A cell outside
 * them is never decayed: a save can hold counts there, and they stay as they are.
 */
import { diamondRows } from "./surfaceBounds.js";

/** Number of visit channels packed into one cell (ServiceVisitChannels). */
export const SERVICE_VISIT_CHANNELS = 10;
/** Bits per channel (ServiceVisitBits). */
export const SERVICE_VISIT_BITS = 3;
/** Largest visit count of a channel (ServiceVisitMax). */
export const SERVICE_VISIT_MAX = 7;
/** Days between two decay passes (ServiceVisitDecayDays). */
export const SERVICE_VISIT_DECAY_DAYS = 20;

/**
 * Visit channel of each walker type (native walkerServiceChannels of WindowsSimulation.c, indexed by walker type); -1
 * marks a type without a channel, whose packed shift wraps to bit 29 as in the native code.
 */
export const SERVICE_VISIT_CHANNEL_BY_TYPE = Object.freeze([
  -1, -1, -1, -1, -1, 7, -1, 7, 2, -1, 1, -1, -1, -1, -1, 4, 4, 4, 4, -1, -1, -1,
  -1, -1, -1, -1, 8, 6, -1, 5, 5, 9, 9, 9, 9, -1, -1, -1, -1, 8, 3, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 6, -1,
  8, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0,
  3, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 4, -1, -1, -1, -1,
]);

/**
 * Bit shift of a visit channel in a packed cell (native ServiceShift: channel times 3, masked to 31).
 * @param {number} channel visit channel, -1 to 9
 * @returns {number} the shift 0 to 31
 */
function channelShift(channel) {
  return (channel * SERVICE_VISIT_BITS) & 31;
}

/**
 * Visit count of a channel on a tile (native MapServiceVisitGet).
 * @param {ArrayLike<number>} grid packed visit grid
 * @param {number} channel visit channel
 * @param {number} gridOffset grid index of the tile
 * @returns {number} the count 0 to 7
 */
export function serviceVisitGet(grid, channel, gridOffset) {
  return ((grid[gridOffset] ?? 0) >>> channelShift(channel)) & SERVICE_VISIT_MAX;
}

/**
 * Counts one visit of a channel on a tile up to the maximum (native MapServiceVisitIncrement), with the native clear
 * mask that also clears the upper half of the cell.
 * @param {Uint32Array | number[]} grid packed visit grid, updated in place
 * @param {number} channel visit channel
 * @param {number} gridOffset grid index of the tile
 * @returns {void}
 */
export function serviceVisitIncrement(grid, channel, gridOffset) {
  const shift = channelShift(channel);
  const previous = (grid[gridOffset] ?? 0) >>> 0;
  const value = (previous >>> shift) & SERVICE_VISIT_MAX;
  if (value >= SERVICE_VISIT_MAX) return;
  const clearMask = ((SERVICE_VISIT_MAX << shift) ^ 65535) >>> 0;
  grid[gridOffset] = (((previous & clearMask) >>> 0) | ((value + 1) << shift)) >>> 0;
}

/**
 * Decays one packed visit cell by one in every nonzero channel, with the native clear mask of MapServiceVisitDecay.
 * @param {number} packed packed cell value (unsigned 32-bit)
 * @returns {number} decayed cell value (unsigned 32-bit)
 */
export function decayPackedVisits(packed) {
  let cell = packed >>> 0;
  if (cell === 0) return 0;
  for (let channel = 0; channel < SERVICE_VISIT_CHANNELS; channel += 1) {
    const shift = channel * SERVICE_VISIT_BITS;
    const value = (cell >>> shift) & SERVICE_VISIT_MAX;
    if (value !== 0) {
      const clearMask = ((SERVICE_VISIT_MAX << shift) ^ 65535) >>> 0;
      cell = ((cell & clearMask) | ((value - 1) << shift)) >>> 0;
    }
  }
  return cell;
}

/** Row spans of the map by its size, built once per size (the native row tables of MapGridInitialize). */
const rowSpansBySize = new Map();

/**
 * Row spans of the city map (native MapGridInitialize tables), or null for a state without a map size.
 * @param {Object} state city state with mapWidth and mapHeight
 * @returns {Array<{start: number, count: number}> | null} one span per map row: the grid index of its first tile and
 *   its tile count
 */
function mapRowSpans(state) {
  const width = state.mapWidth;
  const height = state.mapHeight;
  if (!Number.isInteger(width) || !Number.isInteger(height) || width <= 0 || height <= 0) return null;
  const key = `${width}:${height}`;
  let rows = rowSpansBySize.get(key);
  if (!rows) rowSpansBySize.set(key, rows = diamondRows(width, height));
  return rows;
}

/**
 * Service visit decay of one day: the counter advances on every call and the grid decays when it reaches the decay
 * period (MapServiceVisitDecay). The pass walks the map rows only; a state without a map size (a grid built by hand)
 * decays the whole grid. The grid is state.grids.serviceVisits when the host provides it.
 * @param {Object} state city state with serviceDecayCounter (optional), grids.serviceVisits (optional Uint32Array) and
 *   the map size (mapWidth, mapHeight)
 * @returns {boolean} true when the grid decayed on this call
 */
export function decayServiceVisits(state) {
  const next = ((state.serviceDecayCounter ?? 0) + 1) >>> 0;
  state.serviceDecayCounter = next | 0;
  if (next < SERVICE_VISIT_DECAY_DAYS) return false;
  state.serviceDecayCounter = 0;
  const grid = state.grids?.serviceVisits;
  if (!grid) return true;
  const rows = mapRowSpans(state) ?? [{ start: 0, count: grid.length }];
  for (const row of rows) {
    const end = row.start + row.count;
    for (let i = row.start; i < end; i += 1) {
      if (grid[i] !== 0) grid[i] = decayPackedVisits(grid[i]);
    }
  }
  return true;
}
