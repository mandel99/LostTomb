/**
 * Road networks of the city: the connected road regions, labelled per tile in state.grids.roadNetwork, and the ten
 * largest regions (state.largestRoadNetworks), used by the kingdom access and the road-bound walkers. The ranked regions
 * are rows of the player's city record, so a save holds them.
 *
 * Original owners: game/map/RoadNetwork.c (CityRebuildRoadNetworks, MapColorRoadRegion), game/platform/WindowsSimulation.c
 * (the TickStepRoadNetworks init step, InitRoadNetwork).
 *
 * Flood fill: the scan visits the map row by row; every road tile that is not water and not yet labelled starts a region.
 * The region spreads over the four cardinal neighbours whose citizen routing class is 0 to 2 (class 2 needs the access
 * ramp flag). The native labels are bytes, so region 256 wraps to label 0 and is labelled again later; this is kept.
 * The flood also numbers its order in state.grids.roadSegment, a new number after every 31 forward steps; only the debug
 * grid shows it. The ring buffer wraps after 1000 entries as the native queue does.
 *
 * Citizen routing: when state.grids.citizenRouting is supplied (Int8Array, native routing classes) it decides the spread.
 * Without it (states built by hand, without routing grids) the spread goes over road tiles only.
 */
import { MAP_SIDE } from "../render/cityGeometry.js";

/** Terrain flag of a water tile (native TerrainFlagWater). */
export const TERRAIN_WATER = 4;
/** Terrain flag of a road tile (native TerrainFlagRoad). */
export const TERRAIN_ROAD = 64;
/** Terrain flag of an access ramp (native TerrainFlagAccessRamp). */
export const TERRAIN_ACCESS_RAMP = 1024;
/** Number of tiles of the map grid, one row stride MAP_SIDE (native RoadGridTiles). */
export const ROAD_GRID_TILES = MAP_SIDE * MAP_SIDE;
/** Capacity of the flood queue (native RoadQueueSize). */
const ROAD_QUEUE_SIZE = 1000;
/** Forward steps of the flood after which the segment number rises (native shadeSteps limit). */
const SEGMENT_STEPS = 30;
/** Number of ranked regions kept (native RoadNetworkRanks). */
export const ROAD_NETWORK_RANKS = 10;
/** Neighbour offsets of the flood: top, right, bottom, left (native table005CD678). */
const NEIGHBOUR_DELTA = Object.freeze([-MAP_SIDE, 1, MAP_SIDE, -1]);

/**
 * Citizen routing class of a grid tile: the supplied routing grid, else 0 on road tiles that are not water, else -1.
 * @param {Object} grids city grids (terrain, optional citizenRouting)
 * @param {number} index grid index
 * @returns {number} the routing class, -1 when the tile is blocked or outside the grid
 */
export function citizenRoutingClass(grids, index) {
  if (index < 0 || index >= grids.terrain.length) return -1;
  if (grids.citizenRouting) return grids.citizenRouting[index] ?? -1;
  const flags = grids.terrain[index];
  return (flags & (TERRAIN_WATER | TERRAIN_ROAD)) === TERRAIN_ROAD ? 0 : -1;
}

/**
 * Floods one road region from a start tile (native MapColorRoadRegion). Writes the label into the region grid.
 * @param {{terrain: ArrayLike<number>, citizenRouting?: ArrayLike<number>}} grids city grids
 * @param {Uint8Array} labels region label per tile (0 means unlabelled)
 * @param {number} start grid index of the first road tile
 * @param {number} label region label, stored as a byte
 * @param {{grid: Uint8Array, number: number, steps: number}} segment segment number per tile and the running counters
 * @returns {number} the number of tiles in the region
 */
function floodRegion(grids, labels, start, label, segment) {
  const queue = new Int32Array(ROAD_QUEUE_SIZE);
  let head = 0;
  let tail = 0;
  let size = 1;
  let tile = start;
  let steps = 1;
  for (;;) {
    let first = -1;
    labels[tile] = label;
    segment.grid[tile] = segment.number;
    for (let direction = 0; direction < 4; direction += 1) {
      const neighbour = tile + NEIGHBOUR_DELTA[direction];
      const cls = citizenRoutingClass(grids, neighbour);
      if (cls < 0 || cls > 2) continue;
      if (cls === 2 && (grids.terrain[neighbour] & TERRAIN_ACCESS_RAMP) === 0) continue;
      if (labels[neighbour] !== 0) continue;
      labels[neighbour] = label;
      segment.grid[neighbour] = segment.number;
      size += 1;
      if (first < 0) {
        segment.steps += 1;
        first = neighbour;
      } else {
        queue[tail] = neighbour;
        tail = (tail + 1) % ROAD_QUEUE_SIZE;
      }
    }
    if (first < 0) {
      if (head === tail) break;
      first = queue[head];
      head = (head + 1) % ROAD_QUEUE_SIZE;
    }
    if (segment.steps > SEGMENT_STEPS) {
      segment.number += 1;
      segment.steps = 0;
    }
    tile = first;
    steps += 1;
    if (steps > ROAD_GRID_TILES) break;
  }
  return size;
}

/**
 * Inserts a region into the ranked list when it is larger than a ranked entry (native CityRebuildRoadNetworks).
 * @param {{id: number, size: number}[]} ranks the ten ranked regions, largest first
 * @param {number} id region id (not wrapped)
 * @param {number} size tile count of the region
 * @returns {void}
 */
function rankRegion(ranks, id, size) {
  let i = 0;
  while (i < ROAD_NETWORK_RANKS && size <= ranks[i].size) i += 1;
  if (i >= ROAD_NETWORK_RANKS) return;
  for (let j = ROAD_NETWORK_RANKS - 1; j > i; j -= 1) ranks[j] = ranks[j - 1];
  ranks[i] = { id, size };
}

/**
 * Rebuilds the road regions of the city: labels every road region in state.grids.roadNetwork and ranks them
 * (native CityRebuildRoadNetworks, phase 7 of the tick).
 * @param {Object} state city state with grids.terrain, mapOrigin, and optionally mapWidth, mapHeight and the city record
 * @returns {{id: number, size: number}[]} the ranked regions, largest first; also stored as state.largestRoadNetworks
 *   and in the city record
 */
export function updateRoadNetworks(state) {
  const grids = state.grids;
  const ranks = Array.from({ length: ROAD_NETWORK_RANKS }, () => ({ id: 0, size: 0 }));
  state.largestRoadNetworks = ranks;
  // The native ranks are the rows of the current player's record: the same rows are kept there and saved with it.
  if (state.city) state.city.largestRoadNetworks = ranks;
  state.roadNetworkCount = 0;
  if (!grids?.terrain) return ranks;
  if (!grids.roadNetwork || grids.roadNetwork.length !== grids.terrain.length) {
    grids.roadNetwork = new Uint8Array(grids.terrain.length);
  }
  const labels = grids.roadNetwork;
  labels.fill(0);
  if (grids.roadSegment?.length !== labels.length) grids.roadSegment = new Uint8Array(labels.length);
  grids.roadSegment.fill(0);
  const segment = { grid: grids.roadSegment, number: 1, steps: 0 };
  const origin = state.mapOrigin ?? 0;
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  let region = 1;
  for (let row = 0; row < height; row += 1) {
    for (let column = 0; column < width; column += 1) {
      const tile = origin + row * MAP_SIDE + column;
      if ((grids.terrain[tile] & (TERRAIN_WATER | TERRAIN_ROAD)) !== TERRAIN_ROAD || labels[tile] !== 0) continue;
      const size = floodRegion(grids, labels, tile, region % 256, segment);
      rankRegion(ranks, region, size);
      region += 1;
    }
  }
  state.roadNetworkCount = region - 1;
  return ranks;
}

/**
 * Road region label of a grid tile (0 when the tile is not in a region).
 * @param {{roadNetwork?: ArrayLike<number>}} grids city grids
 * @param {number} index grid index
 * @returns {number} the label byte
 */
export function roadNetworkAt(grids, index) {
  return grids.roadNetwork?.[index] ?? 0;
}
