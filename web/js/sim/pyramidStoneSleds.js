/**
 * Stone sleds for pyramids: the stone that a pyramid's masons lay is carried out of the storage yards by sleds and kept
 * on the site until it is laid. The per-site stock (site.stoneOnSite) feeds the hasStone gate of pyramidCrew.js.
 * Original owners: game/walker/SledLive.c and game/walker/SledPullerLive.c (the sled chain), and
 * game/commerce/StorageWithdraw.c (the withdrawal from the yards).
 *
 * Simplified: a sled trip is a timer, not a walker. A pyramid site that still has blocks to lay starts one trip when its
 * stock is below one load; when the timer runs out, one load is withdrawn from the yards (withdrawFromYards) and added
 * to the stock. The load size, the trip length and the stone per block are assumed, not read from the native code.
 */
import { BuildingState } from "./cityState.js";
import { ResourceId } from "./buildMenu.js";
import { MonumentKind } from "./monuments.js";
import { withdrawFromYards } from "./storage.js";

/** Stone one sled trip brings from the yards (assumed, not verified). */
export const SLED_LOAD_AMOUNT = 400;
/** Ticks one sled trip takes from the yards to the site (assumed, not verified). */
export const SLED_TRIP_TICKS = 60;
/** Stone one laid block uses from the site stock (assumed, not verified). */
export const STONE_PER_BLOCK = 1;

/**
 * Finds the pyramid monument site of a root building.
 * @param {{monumentSites?: Array<Object>}} state city state with monumentSites
 * @param {number} rootId root building id of the pyramid
 * @returns {Object|null} the pyramid site, or null when the building is not a registered pyramid site
 */
export function pyramidSiteOf(state, rootId) {
  return (state.monumentSites ?? []).find((site) => site.kind === MonumentKind.pyramid && site.buildingId === rootId) ?? null;
}

/**
 * Takes stone off a site's stock for laid blocks, never below zero.
 * @param {{stoneOnSite?: number}|null} site pyramid site, or null when there is none
 * @param {number} amount stone used
 * @returns {number} the stone actually taken
 */
export function consumeSiteStone(site, amount = STONE_PER_BLOCK) {
  if (!site) return 0;
  const taken = Math.min(amount, site.stoneOnSite ?? 0);
  site.stoneOnSite = (site.stoneOnSite ?? 0) - taken;
  return taken;
}

/**
 * Sled tick: advances the trips of every pyramid site whose root still has blocks to lay, even after the site's stone
 * is complete (the blocks are laid after the stone is delivered). A site with less than one load on
 * hand starts a trip; when the trip ends one load is withdrawn from the yards (only what the yards hold) and added to
 * the site stock. A site without yard stone just starts another trip.
 * @param {Object} state city state with buildings, monumentSites and storage yards
 * @returns {number} the number of trips that delivered stone this tick
 */
export function stepPyramidStoneSleds(state) {
  let delivered = 0;
  for (const site of state.monumentSites ?? []) {
    if (site.kind !== MonumentKind.pyramid) continue;
    const root = state.buildings?.[site.buildingId];
    if (!root || root.state !== BuildingState.InUse || (root.monumentRemainingBlocks ?? 0) < 1) continue;
    site.stoneOnSite ??= 0;
    if ((site.sledTripTicks ?? 0) > 0) {
      site.sledTripTicks -= 1;
      if (site.sledTripTicks > 0) continue;
      const loaded = withdrawFromYards(state, ResourceId.PlainStone, SLED_LOAD_AMOUNT);
      site.stoneOnSite += loaded;
      if (loaded > 0) delivered += 1;
    } else if (site.stoneOnSite < SLED_LOAD_AMOUNT) {
      site.sledTripTicks = SLED_TRIP_TICKS;
    }
  }
  return delivered;
}
