/**
 * Kingdom access: the routing distance field from the kingdom entry, the road access of the houses to it, and the
 * check that the kingdom exit stays reachable (tick phase 21, TickStepKingdomAccess).
 *
 * Original owners: game/building/KingdomAccess.c (BuildingUpdateKingdomAccess, UpdateHouse), game/map/AccessRouting.c
 * (MapRoutingCitizenAccess: the flood from the entry), game/platform/WindowsSimulationKingdomAccess.c (the host hooks).
 *
 * Done: the flood from the entry tile (state.grids.routingDistance, distance 1 at the entry), the house access of
 * UpdateHouse (distanceFromEntry, accessFailureTicks, the undo of a house without road access, the pending warning),
 * and the two warnings when the exit is cut off.
 *
 * Not ported: the access of the non-house buildings (BuildingFindAccess and the position finders; their records keep
 * their values), the native route repair (MapRoutingClearFirstBlocker, canal, wall and garden refreshes). When
 * state.kingdomHooks.repairRoute is supplied it runs up to 15 times while the exit stays cut off, and
 * state.kingdomHooks.removeHighestBuilding runs when no repair reconnects it (BuildingRemoveHighestSerial). Without
 * the repair hook the step does nothing after the warnings. The flood uses citizenRoutingClass (roadNetworks.js), not
 * the native landCitizen grid. The step runs only when state.grids.citizenRouting is supplied: the road-only fallback
 * would cut off houses that native routing reaches, so without the grid the step changes nothing.
 */
import { BuildingState } from "./cityState.js";
import { BuildingType } from "./buildMenu.js";
import { roadNear } from "./migration.js";
import { publish } from "./cityMessages.js";
import { citizenRoutingClass } from "./roadNetworks.js";
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Search distance around a house for a road tile (native MapRoadExistsWithinDistance, 2). */
export const HOUSE_ROAD_DISTANCE = 2;
/** Failed checks after which a house without road access is undone (UpdateHouse, accessFailureTicks > 4). */
export const HOUSE_FAILURE_LIMIT = 4;
/** Failed checks after which an empty crude hut is undone (UpdateHouse, timer > 8). */
export const EMPTY_HOUSE_FAILURE_LIMIT = 8;
/** Repair attempts while the kingdom exit stays cut off (UpdateKingdomAccess, attempt < 15). */
export const ROUTE_REPAIR_ATTEMPTS = 15;
/** Warning: part of the city is isolated from the kingdom road (native WarningCityPartIsolatedFromKingdomRoad). */
export const WARNING_CITY_PART_ISOLATED = 63;
/** Warning: a sector stagnates until access is restored (native WarningSectorStagnatesUntilAccessRestored). */
export const WARNING_SECTOR_STAGNATES = 64;
/** Message: the kingdom road is obstructed and was repaired (native MessageKingdomRoadObstructed). */
export const MESSAGE_KINGDOM_ROAD_OBSTRUCTED = 315;

/**
 * Floods the routing distance from the kingdom entry over the citizen routing classes (native MapRoutingCitizenAccess).
 * The entry gets distance 1, each step adds 1; tiles that are not reached keep 0.
 * @param {Object} grids city grids with terrain
 * @param {Uint32Array} distance distance per grid index; cleared here
 * @param {number} source grid index of the entry tile
 * @returns {void}
 */
export function floodKingdomDistance(grids, distance, source) {
  distance.fill(0);
  if (source < 0 || source >= distance.length) return;
  const queue = new Int32Array(distance.length);
  const delta = [-MAP_SIDE, 1, MAP_SIDE, -1];
  let head = 0;
  let tail = 0;
  distance[source] = 1;
  queue[tail] = source;
  tail += 1;
  while (head < tail) {
    const tile = queue[head];
    head += 1;
    for (let i = 0; i < 4; i += 1) {
      const next = tile + delta[i];
      if (next < 0 || next >= distance.length) continue;
      if (distance[next] !== 0 || citizenRoutingClass(grids, next) < 0) continue;
      distance[next] = distance[tile] + 1;
      queue[tail] = next;
      tail += 1;
    }
  }
}

/**
 * Checks one house against the routing distance (UpdateHouse): a house without a road within reach counts failures
 * and is undone after the limit; a house whose road is not connected to the entry counts failures and may be undone when
 * it is an empty crude hut; a connected house takes the distance.
 * @param {Object} state city state
 * @param {Object} house house building record
 * @param {Uint32Array} distance routing distance per grid index
 * @param {{tile: number}} pending first house that failed with a pending warning (0 when none)
 * @returns {void}
 */
function updateHouse(state, house, distance, pending) {
  const road = roadNear(state, house.x, house.y, house.size, HOUSE_ROAD_DISTANCE);
  if (road < 0) {
    house.distanceFromEntry = 0;
    house.accessFailureTicks = ((house.accessFailureTicks ?? 0) + 1) % 65536;
    if (house.accessFailureTicks > HOUSE_FAILURE_LIMIT) {
      if (house.housePopulation !== 0) {
        state.kingdomHooks?.displaceHouse?.(state, house.x, house.y, house.housePopulation);
        house.housePopulation = 0;
        house.accessFailureTicks = 0;
      }
      house.state = BuildingState.Undo;
    }
    return;
  }
  if (distance[road] === 0) {
    house.distanceFromEntry = 0;
    const empty = house.buildingType === BuildingType.HouseCrudeHut && house.housePopulation === 0;
    const timer = house.accessFailureTicks ?? 0;
    if (timer === 0 && (empty || pending.tile === 0)) pending.tile = house.gridOffset;
    house.accessFailureTicks = timer + 1;
    if (house.accessFailureTicks > EMPTY_HOUSE_FAILURE_LIMIT) {
      house.accessFailureTicks = 0;
      if (empty) house.state = BuildingState.Undo;
    }
    return;
  }
  house.distanceFromEntry = distance[road];
  house.accessFailureTicks = 0;
}

/**
 * Posts a message to the city message table when the message queue exists.
 * @param {Object} state city state
 * @param {number} messageId message or warning id
 * @returns {void}
 */
function post(state, messageId) {
  if (state.cityMessages) publish(state, messageId);
}

/**
 * Kingdom access step (BuildingUpdateKingdomAccess). Does nothing when the city has no kingdom entry and exit.
 * The routing distance is stored in state.grids.routingDistance.
 * @param {Object} state city state with city (kingdomEntryX, kingdomEntryY, kingdomExitTile), grids, buildings
 * @returns {void}
 */
export function updateKingdomAccess(state) {
  const city = state.city;
  const grids = state.grids;
  if (!city || !grids?.terrain || !state.buildings || city.kingdomEntryX === undefined) return;
  /* Without the native citizen routing grid the road-only flood cuts off houses that native routing reaches; the step
   * stays inert until the routing grid is supplied (state.grids.citizenRouting). */
  if (!grids.citizenRouting) return;
  if (!grids.routingDistance || grids.routingDistance.length !== grids.terrain.length) {
    grids.routingDistance = new Uint32Array(grids.terrain.length);
  }
  const distance = grids.routingDistance;
  const origin = state.mapOrigin ?? 0;
  const source = origin + city.kingdomEntryY * MAP_SIDE + city.kingdomEntryX;
  const exitTile = city.kingdomExitTile;
  floodKingdomDistance(grids, distance, source);

  const pending = { tile: 0 };
  const highest = state.highestBuildingId ?? state.buildings.length - 1;
  for (let id = 1; id <= highest; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !b.houseSize) continue;
    updateHouse(state, b, distance, pending);
  }

  if ((distance[exitTile] ?? 0) !== 0) {
    if (pending.tile !== 0) {
      post(state, WARNING_CITY_PART_ISOLATED);
      post(state, WARNING_SECTOR_STAGNATES);
    }
    return;
  }
  if (!state.kingdomHooks?.repairRoute) return;
  for (let attempt = 0; attempt < ROUTE_REPAIR_ATTEMPTS; attempt += 1) {
    state.kingdomHooks.repairRoute(state);
    floodKingdomDistance(grids, distance, source);
    if ((distance[exitTile] ?? 0) !== 0) {
      post(state, MESSAGE_KINGDOM_ROAD_OBSTRUCTED);
      return;
    }
  }
  state.kingdomHooks.removeHighestBuilding?.(state);
}
