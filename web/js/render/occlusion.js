/**
 * Tall things that stand behind the ground tiles below them (native NeighborOccludes of CityGround.c and CityTop.c):
 * the top layer of a clear tile under one of them is drawn with the ground, so it cannot cover the thing's lower part.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { ensureTileChain } from "../sim/tileChain.js";

/** Walker types that occlude (WalkerTypeIds.h): charioteer, enemy, barbarian and Egyptian chariots, kingdom soldier. */
const TALL_WALKERS = new Set([13, 45, 50, 56, 57]);
/** Highest first ramp of a pyramid part that still occludes. */
const LOW_RAMP = 3;
/** Longest tile chain that is followed; a broken chain of a damaged save must not hang the view. */
const CHAIN_GUARD = 2000;

/**
 * Tells whether a tile holds a pyramid part that is being worked on or a chariot or kingdom soldier.
 * @param {{buildings?: Array<Object>, walkers?: Array<Object>}} state city state
 * @param {ArrayLike<number>} buildingIds building id per tile
 * @param {number} tile grid index of the tile
 * @returns {boolean} true when the clear tiles below give their top layer to the ground pass
 */
export function tileOccludes(state, buildingIds, tile) {
  const part = state.buildings?.[buildingIds[tile]];
  if (part?.buildingType === BuildingType.Pyramid && part.pyramidWorkColumn !== 0 && (part.pyramidWorkerImage ?? 0) !== 0
    && part.pyramidRamp1Height <= LOW_RAMP) return true;
  let id = ensureTileChain(state)?.gridHeads[tile] ?? 0;
  for (let guard = 0; id > 0 && guard < CHAIN_GUARD; guard++) {
    const walker = state.walkers[id];
    if (!walker) return false;
    if (!walker.isGhost && TALL_WALKERS.has(walker.type)) return true;
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
  return false;
}
