/**
 * The table of the walker route slots: the walker that holds each slot and the facings of its route, both kept in the
 * saved game (ChunkRouteWalkerIds, ChunkRouteSteps). The walker record holds the slot, the route length and the steps
 * made (slotLinkId, routeLength, routeProgress), so a loaded walker follows its stored route.
 *
 * Original owners: game/walker/RecordQueries.c (WalkerRouteGetFirstAvailable, WalkerDetachSlotLink),
 * game/walker/RouteToDestinationLive.c (the slot part of WalkerRouteToDestinationLive).
 */
import { WalkerState } from "./cityState.js";

/** Number of route slots; slot 0 means no slot (native routeOwners table size). */
export const ROUTE_SLOT_COUNT = 1000;
/** Steps one slot stores (native route row length). */
export const ROUTE_STEP_LIMIT = 500;

/** Owner table in which each walker holds its slot, so that a slot can be given up without the city state. */
const ownerTables = new WeakMap();

/**
 * Route owner table of the city: the walker that holds each slot.
 * @param {{routeOwners?: Int16Array}} state city state (the table is created on first use)
 * @returns {Int16Array} owner walker id per slot
 */
export function routeOwners(state) {
  if (!state.routeOwners) state.routeOwners = new Int16Array(ROUTE_SLOT_COUNT);
  return state.routeOwners;
}

/**
 * Stored step facings of all route slots (native routeBytes).
 * @param {{routeBytes?: Uint8Array}} state city state (the table is created on first use)
 * @returns {Uint8Array} ROUTE_SLOT_COUNT rows of ROUTE_STEP_LIMIT facings
 */
export function routeBytes(state) {
  if (!state.routeBytes) state.routeBytes = new Uint8Array(ROUTE_SLOT_COUNT * ROUTE_STEP_LIMIT);
  return state.routeBytes;
}

/**
 * Notes the owner table in which a walker holds its slot.
 * @param {Object} walker walker record
 * @param {Int16Array} owners owner walker id per slot
 * @returns {void}
 */
export function noteSlotOwner(walker, owners) {
  ownerTables.set(walker, owners);
}

/**
 * Gives up the route slot of a walker (native WalkerDetachSlotLink): the slot is freed when the walker still owns it.
 * @param {{id: number, slotLinkId?: number}} walker walker record
 * @param {Int16Array} [owners] owner table; default: the one the walker took its slot from
 * @returns {void}
 */
export function releaseRouteSlot(walker, owners = ownerTables.get(walker)) {
  const slot = walker.slotLinkId ?? 0;
  if (slot <= 0) return;
  if (owners && owners[slot] === walker.id) owners[slot] = 0;
  walker.slotLinkId = 0;
}

/**
 * Finds the first free route slot (native WalkerRouteGetFirstAvailable). A slot whose owner no longer holds it, or is not
 * alive, is free again.
 * @param {{walkers: Array<Object>, routeOwners?: Int16Array}} state city state
 * @param {Object} walker walker record asking for the slot
 * @returns {number} the slot, or 0 when all slots are taken
 */
export function firstAvailableSlot(state, walker) {
  const owners = routeOwners(state);
  const own = walker.slotLinkId ?? 0;
  if (own !== 0) {
    if (owners[own] === walker.id) {
      walker.slotLinkId = 0;
      owners[own] = 0;
      return own;
    }
    walker.slotLinkId = 0;
  }
  for (let slot = 1; slot < ROUTE_SLOT_COUNT; slot += 1) {
    const owner = owners[slot];
    if (owner === 0) return slot;
    if (owner < 0 || owner >= state.walkers.length) {
      owners[slot] = 0;
      return slot;
    }
    const holder = state.walkers[owner];
    if (holder?.slotLinkId !== slot) {
      owners[slot] = 0;
      return slot;
    }
    if (holder.state !== WalkerState.Alive) {
      holder.slotLinkId = 0;
      owners[slot] = 0;
      return slot;
    }
  }
  return 0;
}

/**
 * Stores a found route in a slot and gives the slot to the walker (the end of native WalkerRouteToDestinationLive).
 * @param {Object} state city state
 * @param {Object} walker walker record
 * @param {number} slot the free slot
 * @param {ArrayLike<number>} facings facing of every step, at least one
 * @returns {void}
 */
export function storeSlotRoute(state, walker, slot, facings) {
  const owners = routeOwners(state);
  routeBytes(state).set(facings, slot * ROUTE_STEP_LIMIT);
  walker.slotLinkId = slot;
  walker.routeLength = facings.length;
  owners[slot] = walker.id;
  noteSlotOwner(walker, owners);
}
