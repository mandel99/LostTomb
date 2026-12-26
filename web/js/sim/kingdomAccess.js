/**
 * Kingdom access: the routing distance field from the kingdom entry, the road access of the houses to it, and the
 * check that the kingdom exit stays reachable (tick phase 21, TickStepKingdomAccess).
 *
 * Original owners: game/building/KingdomAccess.c (BuildingUpdateKingdomAccess, UpdateHouse, PublishNeighbor),
 * game/map/AccessRouting.c (MapRoutingCitizenAccess: the flood from the entry), game/platform/WindowsSimulationKingdomAccess.c
 * (the host hooks).
 *
 * Done: the flood from the entry tile (state.grids.routingDistance, distance 1 at the entry), the house access of
 * UpdateHouse (distanceFromEntry, accessFailureTicks, the undo of a house without road access, the pending warning),
 * the access of the non-house buildings through buildingAccess.js (storage yards, sphinx, temple complexes with the
 * wide search, storage rooms through their linked part, the default ring search), and the two warnings when the exit
 * is cut off.
 *
 * The position finders of the monuments and the pyramid entrances are host callbacks: state.kingdomHooks.findPosition
 * (city state, building id) returns {x, y} map tiles or null, and state.kingdomHooks.findPyramidEntry returns
 * {tile, x, y} with a zero-based grid tile or null. Without a callback the record keeps its values.
 * The route repair (repairKingdomRoute: MapRoutingClearFirstBlocker from the entry and the exit, then the canal, empty
 * ground, meadow and garden refreshes) is the repairRoute hook a host supplies. It runs up to 15 times while the exit stays
 * cut off, and state.kingdomHooks.removeHighestBuilding runs when no repair reconnects it (BuildingRemoveHighestSerial).
 * The flood reads the citizen routing classes of state.grids.citizenRouting (native landCitizen) and spreads over the whole
 * map: the native target lies outside of it. Without that grid the step changes nothing, as the road-only fallback of
 * citizenRoutingClass would cut off houses that native routing reaches.
 */
import { BuildingState } from "./cityState.js";
import { countRouteSearch } from "./routeStatistics.js";
import { BuildingType } from "./buildMenu.js";
import { roadNear, spawnDisplacedWalker } from "./migration.js";
import { destroyLinkedParts, followLink } from "./fire.js";
import { buildingFindAccess, buildingFindWideAccess, mapSphinxAccessTile, positionFinderTile } from "./buildingAccess.js";
import { publish } from "./cityMessages.js";
import { citizenRoutingClass } from "./roadNetworks.js";
import { MAP_SIDE } from "../render/cityGeometry.js";
import { DRAW_TILE_FLAG, TERRAIN_KEPT_ON_CLEAR } from "./construction.js";
import { refreshChannelRegion } from "./imageRefresh.js";
import { refreshIrrigationDitches } from "./irrigationDitchImages.js";
import { buildCitizenRouting, buildNoncitizenRouting, buildWallRouting, updateCitizenRect, updateNoncitizenRect } from "./routingGrids.js";
import { clearBuildingRect, complexClearParts } from "./destruction.js";
import { undoRecordOf } from "./undoArming.js";
import { postCityWarning } from "./cityWarnings.js";
import { undoVenueRemove } from "./venues.js";
import { spawnDust } from "./collapseDust.js";
import { refreshEmptyGround, refreshGardenImages, refreshMeadowImages, surroundOf } from "./surfaceImages.js";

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
/** Message: the kingdom road is blocked and a building is removed (native MessageKingdomRoadBlocked). */
export const MESSAGE_KINGDOM_ROAD_BLOCKED = 279;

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
  countRouteSearch();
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
    house.accessFailureTicks = ((house.accessFailureTicks ?? 0) + 1) & 65535;
    if (((house.accessFailureTicks << 16) >> 16) > HOUSE_FAILURE_LIMIT) {
      if (house.housePopulation !== 0) {
        // Native displaceHouse of the host: CitySpawnDisplacedPopulation for the current player.
        spawnDisplacedWalker(state, state.currentPlayer ?? 0, house.x, house.y, house.housePopulation);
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
    house.accessFailureTicks = (timer + 1) & 65535;
    if (((house.accessFailureTicks << 16) >> 16) > EMPTY_HOUSE_FAILURE_LIMIT) {
      house.accessFailureTicks = 0;
      if (empty) house.state = BuildingState.Undo;
    }
    return;
  }
  house.distanceFromEntry = distance[road];
  house.accessFailureTicks = 0;
}

/** Buildings whose access comes from a host position finder, not the ring search (pyramids have their own entrance). */
const POSITION_FINDER_KINDS = Object.freeze([
  BuildingType.SunTemple, BuildingType.AlexandriaLibrary, BuildingType.AbuSimbel, BuildingType.Caesareum,
  BuildingType.Lighthouse, BuildingType.Mausoleum, BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb,
  BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb,
]);

/** Terrain flags the first-blocker repair clears: garden, canal and wall (native TerrainFlagGarden, Canal, Wall). */
const REPAIRABLE_TERRAIN = 32 | 256 | 16384;
/** Footprint bits kept by the repair, the high nibble (native footprints &= 240). */
const FOOTPRINT_KEPT_ON_REPAIR = 240;
/** Grid index steps to the four neighbours: north, east, south, west (native routing delta table). */
const ROUTE_DELTAS = Object.freeze([-MAP_SIDE, 1, MAP_SIDE, -1]);

/**
 * Clears the first garden, canal or wall tile that cuts the citizen route from a source tile (native
 * MapRoutingClearFirstBlocker). The flood walks the routable tiles; the first neighbour that is not routable but
 * carries a repairable flag is cleared: its edge flag is set, its terrain keeps only the on-clear bits and its
 * footprint keeps the high nibble. The search stops at that tile.
 * @param {Object} grids city grids with terrain, edges and footprints
 * @param {number} source grid index of the start tile
 * @returns {boolean} true when a blocking tile was cleared
 */
export function clearFirstBlocker(grids, source) {
  const terrain = grids.terrain;
  countRouteSearch();
  const seen = new Uint8Array(terrain.length);
  const queue = [source];
  seen[source] = 1;
  for (let head = 0; head < queue.length; head += 1) {
    const tile = queue[head];
    for (const delta of ROUTE_DELTAS) {
      const next = tile + delta;
      if (next < 0 || next >= terrain.length || seen[next] !== 0) continue;
      seen[next] = 1;
      if (citizenRoutingClass(grids, next) >= 0) {
        queue.push(next);
      } else if ((terrain[next] & REPAIRABLE_TERRAIN) !== 0) {
        grids.edges[next] |= DRAW_TILE_FLAG;
        terrain[next] = (terrain[next] & TERRAIN_KEPT_ON_CLEAR) >>> 0;
        grids.footprints[next] &= FOOTPRINT_KEPT_ON_REPAIR;
        return true;
      }
    }
  }
  return false;
}

/**
 * Re-routes and re-images the surface after a repair (the refresh calls of the native repair loop): the citizen,
 * noncitizen and wall routing grids, the canal tiles by their neighbours, then the empty ground, the meadow and the gardens over the whole map.
 * @param {Object} state city state with grids, cityOrientation and lifecycleContext
 * @returns {void}
 */
function refreshRepairedSurface(state) {
  const grids = state.grids;
  buildCitizenRouting(state);
  buildNoncitizenRouting(state);
  buildWallRouting(state);
  const context = state.lifecycleContext ?? null;
  refreshIrrigationDitches(grids, context);
  refreshChannelRegion(state, 0, 0, (state.mapWidth ?? MAP_SIDE) - 1, (state.mapHeight ?? MAP_SIDE) - 1);
  refreshEmptyGround(grids, context, state.cityOrientation ?? 0, state.flood?.lists ?? state.floodLists, state);
  refreshMeadowImages(grids, context);
  refreshGardenImages(grids, context, state.cityOrientation ?? 0, surroundOf(state, context));
}

/**
 * Route repair of the kingdom road (native UpdateKingdomAccess repair step): clears the first blocker from the kingdom
 * entry and from the exit, then refreshes the surface. The caller floods the routing again and tries once more.
 * The host sets it as state.kingdomHooks.repairRoute; without the hook the step stops after the warnings.
 * @param {Object} state city state with city (kingdomEntryX, kingdomEntryY, kingdomExitTile), grids and mapOrigin
 * @returns {void}
 */
export function repairKingdomRoute(state) {
  const city = state.city;
  const entry = (state.mapOrigin ?? 0) + city.kingdomEntryY * MAP_SIDE + city.kingdomEntryX;
  clearFirstBlocker(state.grids, entry);
  clearFirstBlocker(state.grids, city.kingdomExitTile);
  refreshRepairedSurface(state);
}

/**
 * Builds the access map view over the city grids (native AccessMap): the origin, the terrain and routing distance,
 * the road region labels and the ranked road networks of the city.
 * @param {Object} state city state with grids and largestRoadNetworks
 * @returns {Object} the view used by buildingAccess.js
 */
function accessMap(state) {
  const grids = state.grids;
  return {
    origin: state.mapOrigin ?? 0,
    terrain: grids.terrain,
    routingDistance: grids.routingDistance,
    regionColor: grids.roadNetwork ?? [],
    ranked: state.largestRoadNetworks ?? [],
  };
}

/**
 * Stores a found access tile on a building (native PublishNeighbor): the road region, the routing distance of the tile
 * and the access position.
 * @param {Object} state city state with grids
 * @param {Object} building building record to update
 * @param {number} tile grid index of the access road
 * @param {number} x access column in map tiles
 * @param {number} y access row in map tiles
 * @returns {void}
 */
function publishNeighbor(state, building, tile, x, y) {
  building.roadNetworkId = state.grids.roadNetwork?.[tile] ?? 0;
  building.distanceFromEntry = (state.grids.routingDistance[tile] ?? 0) % 65536;
  building.roadAccessX = x;
  building.roadAccessY = y;
}

/**
 * Updates the access of one non-house building (the non-house branch of BuildingUpdateKingdomAccess). Storage yards
 * and sphinxes use their own search, temple complexes the wide search, storage rooms copy their linked part and every
 * other kind takes the ring search of its footprint.
 * @param {Object} state city state with buildings, grids and the city record
 * @param {Object} building building record of the kind
 * @param {number} id building id
 * @returns {void}
 */
function updateNonHouse(state, building, id) {
  const kind = building.buildingType;
  if (kind === BuildingType.StorageYard || kind === BuildingType.StorageYardUp) {
    if (!state.city.accessAnchorBuildingId) state.city.accessAnchorBuildingId = id;
    building.distanceFromEntry = 0;
    const found = buildingFindAccess(accessMap(state), building.x, building.y, 3);
    if (found) publishNeighbor(state, building, found.tile, found.x, found.y);
    return;
  }
  building.distanceFromEntry = 0;
  if (kind === BuildingType.Pyramid) {
    const entry = state.kingdomHooks?.findPyramidEntry?.(state, id);
    if (entry) publishNeighbor(state, building, entry.tile, entry.x, entry.y);
    return;
  }
  if (POSITION_FINDER_KINDS.includes(kind)) {
    const found = state.kingdomHooks?.findPosition?.(state, id);
    if (!found) return;
    /* Sun temple and mausoleum store only the position; the other monuments publish the road region and distance. */
    if (kind === BuildingType.SunTemple || kind === BuildingType.Mausoleum) {
      building.roadAccessX = found.x;
      building.roadAccessY = found.y;
    } else {
      publishNeighbor(state, building, positionFinderTile(state.mapOrigin ?? 0, found.x, found.y), found.x, found.y);
    }
    return;
  }
  const map = accessMap(state);
  if (kind === BuildingType.Sphinx) {
    const sphinx = mapSphinxAccessTile(map.origin, building.x, building.y);
    /* Possible original bug: MapSphinxAccessTile returns a zero-based tile, but the publishing path reads tile - 1
     * (PublishNeighbor reads result - 1). Retained. */
    if (sphinx.tile !== 0) publishNeighbor(state, building, sphinx.tile - 1, sphinx.x, sphinx.y);
    return;
  }
  const templeComplex = (kind >= BuildingType.TempleComplexOsiris && kind <= BuildingType.TempleComplexBast) ||
    (kind >= BuildingType.TempleComplexGod5 && kind <= BuildingType.TempleComplexGod9);
  if (templeComplex) {
    const found = buildingFindWideAccess(map, building.x, building.y, 3);
    if (found) publishNeighbor(state, building, found.tile, found.x, found.y);
    return;
  }
  if (kind === BuildingType.StorageRoom) {
    const other = state.buildings[followLink(state.buildings, id)];
    building.roadNetworkId = other.roadNetworkId;
    building.distanceFromEntry = other.distanceFromEntry;
    building.roadAccessX = other.roadAccessX;
    building.roadAccessY = other.roadAccessY;
    return;
  }
  const found = buildingFindAccess(map, building.x, building.y, building.size);
  if (found) publishNeighbor(state, building, found.tile, found.x, found.y);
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
    if (!b || b.state !== BuildingState.InUse) continue;
    if (b.houseSize) updateHouse(state, b, distance, pending);
    else updateNonHouse(state, b, id);
  }

  if ((distance[exitTile] ?? 0) !== 0) {
    if (pending.tile !== 0) {
      postCityWarning(state, WARNING_CITY_PART_ISOLATED);
      postCityWarning(state, WARNING_SECTOR_STAGNATES);
      // Native CityViewFocusTile: the view moves to the cut-off house.
      state.focusView?.(pending.tile);
    }
    return;
  }
  const repair = state.kingdomHooks?.repairRoute;
  if (!repair) return;
  for (let attempt = 0; attempt < ROUTE_REPAIR_ATTEMPTS; attempt += 1) {
    repair(state);
    floodKingdomDistance(grids, distance, source);
    if ((distance[exitTile] ?? 0) !== 0) {
      state.eventPopup = 1;
      post(state, MESSAGE_KINGDOM_ROAD_OBSTRUCTED);
      undoRecordOf(state).mode = 0;
      return;
    }
  }
  state.kingdomHooks.removeHighestBuilding?.(state);
}

/**
 * Removes the newest building to free the kingdom road (native BuildingRemoveHighestSerial): the in-use or created
 * building with the highest serial number, followed to its first part, becomes rubble and the undo is dropped; a
 * gatehouse clears its complex parts, any other building its footprint; a venue removes its square, the dust cloud
 * rises, the linked parts are cleared and the citizen (with the ferry links) and noncitizen routing is refreshed
 * around it.
 * @param {Object} state city state with buildings, grids and cityMessages
 * @returns {void}
 */
export function removeHighestBuilding(state) {
  const buildings = state.buildings;
  let chosen = 0;
  let best = 0;
  const highest = Math.min(state.highestBuildingId ?? buildings.length - 1, buildings.length - 1);
  for (let i = 1; i <= highest; i += 1) {
    const b = buildings[i];
    if (!b) continue;
    const live = b.state === BuildingState.InUse || b.state === BuildingState.Created;
    if (live && b.serialNumber > best) {
      best = b.serialNumber;
      chosen = i;
    }
  }
  if (chosen === 0) return;
  chosen = followLink(buildings, chosen);
  const b = buildings[chosen];
  state.eventPopup = 1;
  if (state.cityMessages) publish(state, MESSAGE_KINGDOM_ROAD_BLOCKED, { argument0: 0, argument1: b.gridOffset });
  b.state = BuildingState.Rubble;
  undoRecordOf(state).mode = 0;
  if (b.buildingType === BuildingType.GatehouseUp) complexClearParts(state, chosen);
  else clearBuildingRect(state, chosen, b.x, b.y, b.size, b.size);
  const kind = b.buildingType;
  if (kind === BuildingType.Booth || kind === BuildingType.Bandstand || kind === BuildingType.Pavilion
    || kind === BuildingType.FestivalSquare) undoVenueRemove(state, chosen, kind);
  spawnDust(state, b.x, b.y, b.size, true);
  destroyLinkedParts(state, chosen, 0);
  const x = b.x;
  const y = b.y;
  const size = b.size;
  if (state.grids?.citizenRouting) updateCitizenRect(state, x - size, y - size, x + size, y + size, 1);
  if (state.grids?.noncitizenRouting) updateNoncitizenRect(state, x - size, y - size, x + size, y + size);
}
