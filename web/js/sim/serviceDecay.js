/**
 * Service visit decay (TickStepServiceDecay, tick phase 45). Every twenty ticks each packed visit cell loses one
 * from every nonzero channel. Native owner: game/map/ServiceVisit.c (MapServiceVisitDecay) with the grid of
 * ChunkServiceVisits and the counter of game/platform/WindowsSimulation.c.
 * The native pass walks only the map rows; cells outside them are never written and stay zero, and a zero cell is
 * left unchanged, so the pass runs over the whole grid with the same result.
 */

/** Number of visit channels packed into one cell (ServiceVisitChannels). */
export const SERVICE_VISIT_CHANNELS = 10;
/** Bits per channel (ServiceVisitBits). */
export const SERVICE_VISIT_BITS = 3;
/** Largest visit count of a channel (ServiceVisitMax). */
export const SERVICE_VISIT_MAX = 7;
/** Ticks between two decay passes (ServiceVisitDecayDays). */
export const SERVICE_VISIT_DECAY_DAYS = 20;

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

/**
 * Service visit decay of one tick: the counter advances every tick and the grid decays when it reaches the decay
 * period (MapServiceVisitDecay). The grid is state.grids.serviceVisits when the host provides it.
 * @param {Object} state city state with serviceDecayCounter (optional) and grids.serviceVisits (optional Uint32Array)
 * @returns {boolean} true when the grid decayed on this tick
 */
export function decayServiceVisits(state) {
  const next = ((state.serviceDecayCounter ?? 0) + 1) >>> 0;
  state.serviceDecayCounter = next | 0;
  if (next < SERVICE_VISIT_DECAY_DAYS) return false;
  state.serviceDecayCounter = 0;
  const grid = state.grids?.serviceVisits;
  if (!grid) return true;
  for (let i = 0; i < grid.length; i += 1) {
    if (grid[i] !== 0) grid[i] = decayPackedVisits(grid[i]);
  }
  return true;
}
