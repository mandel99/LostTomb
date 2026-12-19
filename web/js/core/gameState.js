/**
 * The single mutable game state. Simulation modules receive it as a parameter
 * instead of reading globals, which keeps them testable in Node.
 */

/** Creates an empty game state for a map of the given size. */
export function createGameState({ width = 0, height = 0 } = {}) {
  return {
    tick: 0,
    date: { year: 0, month: 0, day: 0 },
    treasury: 0,
    population: 0,
    map: { width, height, terrain: new Uint16Array(width * height) },
    buildings: [],
    walkers: [],
  };
}

/** Returns the tile index of (x, y), or -1 when the point lies outside the map. */
export function tileIndex(map, x, y) {
  if (x < 0 || y < 0 || x >= map.width || y >= map.height) return -1;
  return y * map.width + x;
}
