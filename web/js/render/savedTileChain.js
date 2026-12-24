/**
 * The walker lists of the tiles of a loaded game. The original reads the walker grid and the links of the walker records
 * from the file and only cuts closed rings (CityRebuildBuildingTilesAndWalkerChains, js/sim/saveUpgrade.js
 * cutWalkerChainRings), so the walkers of a tile keep the order they arrived in, which is the order they are drawn in.
 */

/**
 * Takes the walker lists of the file over as the tile chain of the city.
 * @param {{walkers: Array<Object>}} state city state with the saved walker links
 * @param {{tileChain?: Object, walkerIds?: Int16Array}} grids city grids
 * @param {Int16Array | null} heads saved walker grid: the first walker of each tile
 * @returns {boolean} true when the saved lists are in use, false when the file has none or a chain exists already
 */
export function adoptSavedTileChain(state, grids, heads) {
  if (!heads || !state.walkers || grids.tileChain) return false;
  grids.tileChain = { walkers: state.walkers, gridHeads: heads };
  grids.walkerIds = heads;
  return true;
}
