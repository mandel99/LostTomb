/**
 * Drag construction for the web port: a press-and-drag in the city view lays a building type along a route
 * (roads, walls, irrigation ditches), over an area (houses, farms: one building per footprint step) or clears
 * a rectangle. The preview lists the tiles with their validity and the total cost, and commit places only the
 * valid tiles. A route follows the native distance-field planner (game/map/ConstructionRoutes.c, LandRouteFill.c,
 * RouteWalk.c): a breadth-first distance field from the pressed tile over the citizen routing classes, then a walk
 * from the tile under the pointer down the field. When no route exists the preview marks the straight L line red.
 */
import { BuildingType } from "./buildMenu.js";
import { buildingSize } from "./buildingSizes.js";
import { canClearTile, demolitionPreviewCount, canPlace, canPlaceRoadTile, constructionTiles, MAP_MARGIN, ROAD_BLOCKING_TERRAIN } from "./construction.js";
import { canPlaceCanalOnRoad, canPlaceRoadOnCanalObject, nonFloodplainObjects, roadUnderCanal } from "./canalRouting.js";
import { generalDirection } from "./walkers.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { bridgePreview } from "./waterBridges.js";
import { isWallType, wallPreview } from "./wallPlacement.js";
import { housingPlotAllowed } from "./housingConstruction.js";

/** Types laid tile by tile along a route from the first to the last pressed tile. */
export const LINEAR_TYPES = Object.freeze(new Set([BuildingType.Road, BuildingType.Wall, BuildingType.IrrigationDitch]));

/** Types placed as a grid of buildings over the dragged area, one per footprint step. */
export const AREA_TYPES = Object.freeze(new Set([
  BuildingType.HouseCrudeHut, BuildingType.HouseSturdyHut, BuildingType.HouseMeagerShanty, BuildingType.HouseCommonShanty,
  BuildingType.HouseRoughCottage, BuildingType.HouseOrdinaryCottage, BuildingType.HouseModestHomestead,
  BuildingType.HouseSpaciousHomestead, BuildingType.HouseModestApartment, BuildingType.HouseSpaciousApartment,
  BuildingType.HouseCommonResidence, BuildingType.HouseSpaciousResidence, BuildingType.HouseElegantResidence,
  BuildingType.HouseFancyResidence, BuildingType.HouseCommonManor, BuildingType.HouseSpaciousManor,
  BuildingType.HouseElegantManor, BuildingType.HouseStatelyManor, BuildingType.HouseModestEstate, BuildingType.HousePalatialEstate,
]));

/** Citizen routing class of a blocked tile (native 255 as a signed byte). */
const COST_BLOCKED = -1;
/** Citizen routing class of a ramp or rubble tile, which no route crosses (native 2). */
const COST_RAMP = 2;
/** Citizen routing class of open ground, the only class a wall route crosses (native 4). */
const COST_OPEN = 4;
/** Citizen routing class of a canal object (native 251 as a signed byte). */
const COST_CANAL_OBJECT = -5;
/** Citizen routing class that adds DETOUR_EXTRA to the distance of its tile (native 254 as a signed byte). */
const COST_DETOUR = -2;
/** Citizen routing class of a water-lift tile on a north or south step (native 250 as a signed byte). */
const COST_WATER_LIFT_VERTICAL = -6;
/** Citizen routing class of a water-lift tile on an east or west step (native 252 as a signed byte). */
const COST_WATER_LIFT_HORIZONTAL = -4;
/** Extra distance of a detour tile (native distance + 4). */
const DETOUR_EXTRA = 4;
/** Terrain bits that no land route crosses (native TerrainMaskLandRouteBlocked: tree, shrub, marshland, dune, monument site). */
const LAND_ROUTE_BLOCKED = 302252049;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Limit of tiles the walk may take (native MapPlaceRoutedBuilding stops after 400). */
const MAX_ROUTE_STEPS = 400;
/** Direction of the arrival at the target tile (native WalkerDirectionArrived). */
const DIRECTION_ARRIVED = 8;
/** Distance-field neighbours as [dx, dy] in native order: north, east, south, west. */
const NEIGHBOURS = [[0, -1], [1, 0], [0, 1], [-1, 0]];
/** Walk steps as [dx, dy] over the eight directions (native routeCoordinateDeltas). */
const WALK_STEPS = [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]];
/** Walk step order by direction (native routePreferredDirections, rows 0 to 7; the steps 0, 2, 4, 6 are cardinal). */
const PREFERRED_STEPS = [[0, 2, 6, 4], [0, 2, 6, 4], [2, 4, 0, 6], [2, 4, 0, 6], [4, 6, 2, 0], [4, 6, 2, 0], [6, 0, 4, 2], [6, 0, 4, 2]];

/**
 * Tells whether a tile takes the type as a single-tile placement along a route.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain }
 * @param {Object | null} state city state for the requirement checks
 * @param {number} type BuildingType value
 * @param {Object | null} models building models by BuildingType
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the type may be placed on the tile
 */
function routeTileAllowed(grids, state, type, models, x, y) {
  if (type === BuildingType.Road) return canPlaceRoadTile(grids, x, y);
  return canPlace(grids, type, x, y, state, models).ok;
}

/**
 * Tells whether a map tile lies inside the 228 by 228 map square.
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile is on the map
 */
function insideMap(x, y) {
  return x >= 0 && y >= 0 && x < MAP_SIDE && y < MAP_SIDE;
}

/**
 * Reads the building type of the building record on a grid index (0 when the tile holds none).
 * @param {Object} grids grid object with buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} index grid index
 * @returns {number} the BuildingType value, 0 when unknown
 */
function buildingTypeAt(grids, state, index) {
  const id = grids.buildingIds[index];
  return state?.buildings?.[id]?.buildingType ?? 0;
}

/**
 * Tells whether an endpoint tile of a road or canal route is allowed (native EndpointAllowed): a building is allowed
 * only when allowRoadblock is set and it is a Roadblock, and the tile must hold no obstacle or wall.
 * @param {Object} grids grid object with terrain and buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {boolean} allowBuilding true when a Roadblock may stand on the endpoint
 * @returns {boolean} true when the endpoint may start or end the route
 */
function endpointAllowed(grids, state, x, y, allowBuilding) {
  const index = gridIndex(x, y);
  const flags = grids.terrain[index];
  if ((flags & TERRAIN_BUILDING) !== 0) {
    if (!allowBuilding || buildingTypeAt(grids, state, index) !== BuildingType.Roadblock) return false;
  }
  return (flags & (ROAD_BLOCKING_TERRAIN & ~TERRAIN_BUILDING)) === 0;
}

/**
 * Tells whether a tile may take part in a route: inside the map and not in the map-edge margin (native route fill
 * stops at the margin, as canPlaceRoadTile does).
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile is inside the routable area
 */
function routeInside(x, y) {
  return x >= MAP_MARGIN && y >= MAP_MARGIN && x < MAP_SIDE - MAP_MARGIN && y < MAP_SIDE - MAP_MARGIN;
}

/**
 * Builds the native distance field of a road (mode 0) or an irrigation ditch (mode 1) from its start tile: a
 * breadth-first search over the four neighbours that starts at distance 1 (native MapConstructionCheckedDistances,
 * game/map/LandRouteFill.c). A canal tile with a bridge possible (roadUnderCanal) is entered by both modes; another
 * canal object or canal tile blocks a road or is entered by a ditch only where the object admits a road. A tile
 * that a canal may not cross over a road is marked -1 (no route, and not entered again). A neighbour is entered
 * unless its routing class is blocked, a ramp, or a land route block, or it holds a building that is not a water
 * lift or Roadblock in the direction the native table admits. A detour class adds 4 to the distance.
 * @param {Object} grids grid object with citizenRouting, terrain, buildingIds, images, imageBases and orientation
 * @param {Object | null} state city state with the building records
 * @param {number} start grid index of the pressed start tile
 * @param {number} mode 0 for a road, 1 for an irrigation ditch
 * @returns {Int32Array | null} distance per grid index (0 unreached, -1 marked and blocked), or null when the start tile is rejected
 */
function roadDistanceField(grids, state, start, mode) {
  const routing = grids.citizenRouting;
  const terrain = grids.terrain;
  if (!routeInside(start % MAP_SIDE, Math.floor(start / MAP_SIDE))) return null;
  const flags = terrain[start];
  const cost = routing[start];
  if (cost === COST_BLOCKED || (flags & LAND_ROUTE_BLOCKED) !== 0) {
    if (mode === 0) return null;
    if ((flags & TERRAIN_CANAL) === 0) {
      if ((flags & TERRAIN_BUILDING) === 0) return null;
      const type = buildingTypeAt(grids, state, start);
      if (type !== BuildingType.WaterLift && type !== BuildingType.Roadblock) return null;
    }
  }
  if (cost === COST_RAMP) return null;
  const objects = nonFloodplainObjects(state);
  if (cost === COST_CANAL_OBJECT && (mode !== 0 || !canPlaceRoadOnCanalObject(grids, start, objects))) return null;
  if (mode !== 0 && (flags & TERRAIN_ROAD) !== 0 && !canPlaceCanalOnRoad(grids, state, start)) return null;
  const distance = new Int32Array(terrain.length);
  const queue = new Int32Array(terrain.length);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  while (head < tail) {
    const origin = queue[head++];
    const next = distance[origin] + 1;
    const ox = origin % MAP_SIDE;
    const oy = Math.floor(origin / MAP_SIDE);
    for (let d = 0; d < 4; d++) {
      const nx = ox + NEIGHBOURS[d][0];
      const ny = oy + NEIGHBOURS[d][1];
      if (!routeInside(nx, ny)) continue;
      const index = gridIndex(nx, ny);
      if (distance[index] !== 0) continue;
      const nextCost = routing[index];
      const nextFlags = terrain[index];
      let blocked = false;
      if ((nextFlags & TERRAIN_CANAL) !== 0 && roadUnderCanal(grids, index)) {
        blocked = false;
      } else if ((nextFlags & TERRAIN_CANAL) !== 0 && nextCost !== COST_CANAL_OBJECT) {
        blocked = true;
      } else if (nextCost === COST_CANAL_OBJECT) {
        if (mode !== 0) blocked = true;
        else if (!canPlaceRoadOnCanalObject(grids, index, objects, distance)) {
          distance[index] = -1;
          blocked = true;
        }
      } else if (nextCost === COST_RAMP || nextCost === COST_BLOCKED) {
        blocked = true;
      } else if ((nextFlags & LAND_ROUTE_BLOCKED) !== 0) {
        blocked = true;
      } else if ((nextFlags & TERRAIN_BUILDING) !== 0) {
        const type = buildingTypeAt(grids, state, index);
        const admitted = (d !== 0 || mode === 1) && type === BuildingType.Roadblock;
        const liftCost = d === 0 || d === 2 ? COST_WATER_LIFT_VERTICAL : COST_WATER_LIFT_HORIZONTAL;
        if (!admitted && (nextCost !== liftCost || mode !== 1)) blocked = true;
      }
      if ((nextFlags & TERRAIN_ROAD) !== 0 && mode !== 0 && !canPlaceCanalOnRoad(grids, state, index)) {
        distance[index] = -1;
        continue;
      }
      if (blocked) continue;
      distance[index] = nextCost === COST_DETOUR ? next + DETOUR_EXTRA : next;
      queue[tail++] = index;
    }
  }
  return distance;
}

/**
 * Builds the native wall distance field from the pressed tile (native MapConstructionWallDistances): a breadth-first
 * search that enters only open ground (routing class 4).
 * @param {Object} grids grid object with citizenRouting
 * @param {number} start grid index of the pressed start tile
 * @returns {Int32Array} distance per grid index (0 unreached)
 */
function wallDistanceField(grids, start) {
  const routing = grids.citizenRouting;
  const distance = new Int32Array(routing.length);
  const queue = new Int32Array(routing.length);
  distance[start] = 1;
  queue[0] = start;
  let head = 0;
  let tail = 1;
  while (head < tail) {
    const origin = queue[head++];
    const next = distance[origin] + 1;
    const ox = origin % MAP_SIDE;
    const oy = Math.floor(origin / MAP_SIDE);
    for (const [dx, dy] of NEIGHBOURS) {
      const nx = ox + dx;
      const ny = oy + dy;
      if (!insideMap(nx, ny)) continue;
      const index = gridIndex(nx, ny);
      if (distance[index] !== 0 || routing[index] !== COST_OPEN) continue;
      distance[index] = next;
      queue[tail++] = index;
    }
  }
  return distance;
}

/**
 * Walks from the end tile down the distance field to the target tile (native MapPlaceRoutedBuilding): each step takes
 * the first preferred neighbour whose distance is positive and smaller than the current one, until the direction to
 * the target is arrived. The walk fails on a tile with no distance (unless it is a Roadblock) or after 400 tiles.
 * @param {Object} grids grid object with buildingIds
 * @param {Object | null} state city state with the building records
 * @param {Int32Array} distance distance field built from the target tile
 * @param {number} targetX column of the target tile (the pressed start)
 * @param {number} targetY row of the target tile
 * @param {number} x column of the walk start (the tile under the pointer)
 * @param {number} y row of the walk start
 * @returns {Array<{x: number, y: number}> | null} the walked tiles from the end to the target, or null when the walk fails
 */
function walkDistanceField(grids, state, distance, targetX, targetY, x, y) {
  const tiles = [];
  let cx = x;
  let cy = y;
  for (let steps = 0; steps < MAX_ROUTE_STEPS; steps++) {
    const current = gridIndex(cx, cy);
    const value = distance[current];
    if (value <= 0 && buildingTypeAt(grids, state, current) !== BuildingType.Roadblock) return null;
    tiles.push({ x: cx, y: cy });
    const direction = generalDirection(cx, cy, targetX, targetY);
    if (direction === DIRECTION_ARRIVED) return tiles;
    let chosen = null;
    for (const step of PREFERRED_STEPS[direction]) {
      const nx = cx + WALK_STEPS[step][0];
      const ny = cy + WALK_STEPS[step][1];
      if (!insideMap(nx, ny)) continue;
      const next = distance[gridIndex(nx, ny)];
      if (next > 0 && next < value) {
        chosen = [nx, ny];
        break;
      }
    }
    if (chosen === null) return null;
    [cx, cy] = chosen;
  }
  return null;
}

/**
 * Plans the native route of a linear drag: the distance field from the pressed tile, then the walk from the tile under
 * the pointer. Roads and ditches check their endpoints first (native ConstructionPlaceRoadRoute and
 * ConstructionPlaceCanalRoute); walls use the wall field. Returns the tiles in walk order, from the pointer back to the
 * pressed tile, or null when no route exists. The tiles are not checked for placement here.
 * @param {Object} grids grid object with citizenRouting, terrain, buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} type BuildingType value of the linear type
 * @param {number} x0 pressed start column
 * @param {number} y0 pressed start row
 * @param {number} x1 column under the pointer
 * @param {number} y1 row under the pointer
 * @returns {Array<{x: number, y: number}> | null} the route tiles, or null when no route exists
 */
export function plannedRoute(grids, state, type, x0, y0, x1, y1) {
  if (!grids?.citizenRouting || !grids.terrain || !grids.buildingIds) return null;
  if (!insideMap(x0, y0) || !insideMap(x1, y1)) return null;
  const start = gridIndex(x0, y0);
  let distance;
  if (type === BuildingType.Wall) {
    distance = wallDistanceField(grids, start);
  } else {
    const mode = type === BuildingType.Road ? 0 : 1;
    if (!endpointAllowed(grids, state, x0, y0, true)) return null;
    if (!endpointAllowed(grids, state, x1, y1, mode === 1)) return null;
    distance = roadDistanceField(grids, state, start, mode);
    if (distance === null) return null;
  }
  return walkDistanceField(grids, state, distance, x0, y0, x1, y1);
}

/**
 * Lists the tiles of the straight L line used when no route exists: along the row to the end column, then down
 * the column to the end row.
 * @param {number} x0 start column
 * @param {number} y0 start row
 * @param {number} x1 end column
 * @param {number} y1 end row
 * @returns {Array<{x: number, y: number}>} the tiles of the L line
 */
export function straightLine(x0, y0, x1, y1) {
  const line = [];
  const step = x1 >= x0 ? 1 : -1;
  for (let x = x0; x !== x1 + step; x += step) line.push({ x, y: y0 });
  const vstep = y1 >= y0 ? 1 : -1;
  for (let y = y0 + vstep; y !== y1 + vstep; y += vstep) line.push({ x: x1, y });
  return line;
}

/**
 * Lists the anchor tiles of an area drag: one per footprint step of the type, starting at the first pressed tile
 * and running to the last pressed tile in each axis.
 * @param {number} type BuildingType value
 * @param {number} x0 start column
 * @param {number} y0 start row
 * @param {number} x1 end column
 * @param {number} y1 end row
 * @returns {Array<{x: number, y: number}>} the placement tiles of the area
 */
export function areaAnchors(type, x0, y0, x1, y1) {
  const size = Math.max(1, buildingSize(type));
  const stepX = x1 >= x0 ? size : -size;
  const stepY = y1 >= y0 ? size : -size;
  const countX = Math.floor(Math.abs(x1 - x0) / size) + 1;
  const countY = Math.floor(Math.abs(y1 - y0) / size) + 1;
  const anchors = [];
  for (let j = 0; j < countY; j++) {
    for (let i = 0; i < countX; i++) anchors.push({ x: x0 + i * stepX, y: y0 + j * stepY });
  }
  return anchors;
}

/**
 * Lists the tiles of the rectangle between two corners, clipped to the map.
 * @param {number} x0 first corner column
 * @param {number} y0 first corner row
 * @param {number} x1 second corner column
 * @param {number} y1 second corner row
 * @returns {Array<{x: number, y: number}>} every tile of the rectangle
 */
export function rectangleTiles(x0, y0, x1, y1) {
  const left = Math.max(0, Math.min(x0, x1));
  const right = Math.min(MAP_SIDE - 1, Math.max(x0, x1));
  const top = Math.max(0, Math.min(y0, y1));
  const bottom = Math.min(MAP_SIDE - 1, Math.max(y0, y1));
  const tiles = [];
  for (let y = top; y <= bottom; y++) {
    for (let x = left; x <= right; x++) tiles.push({ x, y });
  }
  return tiles;
}

/**
 * Computes what a drag from (x0, y0) to (x1, y1) would construct with the given type. Linear types list their
 * route tiles as anchors, area types list the footprint of every anchor, and clear land lists the rectangle;
 * each cell carries its validity and the cost is the valid count times the model cost. The preview does not
 * change the grids.
 * @param {Object} grids grid object { images, buildingIds, footprints, edges, terrain, citizenRouting }
 * @param {Object | null} state city state for the requirement checks
 * @param {number} type BuildingType value
 * @param {number} x0 pressed start column
 * @param {number} y0 pressed start row
 * @param {number} x1 current column under the pointer
 * @param {number} y1 current row under the pointer
 * @param {{[type: number]: {cost?: number}}} models building models by BuildingType
 * @returns {{anchors: Array<{x: number, y: number, valid: boolean}>, cells: Array<{x: number, y: number, valid: boolean}>, cost: number, routed: boolean}}
 *   anchors are the placements that commit, cells are the tiles to draw, cost the charge for the valid anchors,
 *   and routed false when a linear route could not be found (the drawn line is then all invalid)
 */
export function dragPreview(grids, state, type, x0, y0, x1, y1, models) {
  if (type === BuildingType.SmallBridge || type === BuildingType.LargeBridge) return bridgePreview(grids, type, x1, y1, models);
  if (isWallType(type)) return wallPreview(grids, state, type, x0, y0, x1, y1, models);
  if (type === BuildingType.ClearLand) {
    const cells = rectangleTiles(x0, y0, x1, y1).map(({ x, y }) => ({ x, y, valid: canClearTile(grids, x, y) }));
    const unit = models?.[BuildingType.ClearLand]?.cost ?? 0;
    // Native preview cost: the placed count of ConstructionDemolish in preview times the clear land cost.
    return { anchors: cells, cells, cost: demolitionPreviewCount(grids, state, x0, y0, x1, y1) * unit, routed: true };
  }
  if (LINEAR_TYPES.has(type)) {
    const route = plannedRoute(grids, state, type, x0, y0, x1, y1);
    const routed = route !== null;
    const tiles = routed ? route : straightLine(x0, y0, x1, y1);
    const anchors = tiles.map(({ x, y }) => ({ x, y, valid: routed && routeTileAllowed(grids, state, type, models, x, y) }));
    const unit = models?.[type]?.cost ?? 0;
    const valid = anchors.filter((anchor) => anchor.valid).length;
    return { anchors, cells: anchors, cost: valid * unit, routed };
  }
  if (type === BuildingType.HouseCrudeHut) {
    // Native ConstructionBuildHousingRectangle in preview: every allowed tile of the rectangle takes a plot.
    const cells = rectangleTiles(x0, y0, x1, y1).map(({ x, y }) => ({ x, y, valid: housingPlotAllowed(grids, state, x, y) }));
    const unit = models?.[type]?.cost ?? 0;
    return { anchors: cells, cells, cost: cells.filter((cell) => cell.valid).length * unit, routed: true };
  }
  if (AREA_TYPES.has(type)) {
    const anchors = areaAnchors(type, x0, y0, x1, y1).map(({ x, y }) => ({ x, y, valid: canPlace(grids, type, x, y, state, models).ok }));
    const cells = anchors.flatMap((anchor) => constructionTiles(type, anchor.x, anchor.y).map(({ x, y }) => ({ x, y, valid: anchor.valid })));
    const unit = models?.[type]?.cost ?? 0;
    const valid = anchors.filter((anchor) => anchor.valid).length;
    return { anchors, cells, cost: valid * unit, routed: true };
  }
  return { anchors: [], cells: [], cost: 0, routed: false };
}

/**
 * Returns the anchors of a preview that commit: the valid ones, and none when the route was not found.
 * @param {{anchors: Array<{x: number, y: number, valid: boolean}>, routed: boolean}} preview result of dragPreview
 * @returns {Array<{x: number, y: number}>} the tiles to place, in drag order
 */
export function committedAnchors(preview) {
  if (!preview.routed) return [];
  return preview.anchors.filter((anchor) => anchor.valid).map(({ x, y }) => ({ x, y }));
}
