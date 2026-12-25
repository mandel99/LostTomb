/**
 * Drag construction for the web port: a press-and-drag in the city view lays a building type along a route
 * (roads, walls, irrigation ditches), over an area (houses, farms: one building per footprint step) or clears
 * a rectangle. The preview lists the tiles with their validity and the total cost, and commit places only the
 * valid tiles. A route follows the native distance-field planner (game/map/ConstructionRoutes.c, LandRouteFill.c,
 * RouteWalk.c): a breadth-first distance field from the pressed tile over the citizen routing classes, then a walk
 * from the tile under the pointer down the field, which places the road or canal bit tile by tile. When no route exists
 * the preview marks the pointer tile red, as the native ghost does for a zero cost.
 */
import { BuildingType, BuildMenuRow } from "./buildMenu.js";
import { buildingSize } from "./buildingSizes.js";
import { canClearTile, canPlace, constructionTiles, MAP_MARGIN } from "./construction.js";
import { CanalRefresh, canPlaceCanalOnRoad, canPlaceRoadOnCanalObject, nonFloodplainObjects, refreshCanalImage, roadUnderCanal } from "./canalRouting.js";
import { generalDirection } from "./walkers.js";
import { MAP_SIDE, gridIndex } from "../render/cityGeometry.js";
import { inSurfaceDiamond, keepsEdgeMargin, surfaceBoundsOf } from "./surfaceBounds.js";
import { inactiveFloodTiles } from "./farmTypes.js";
import { setRoadImage } from "./roadImages.js";
import { refreshSurroundingEmpty } from "./surfaceImages.js";
import { bridgePreview } from "./waterBridges.js";
import { isWallType, wallPreview } from "./wallPlacement.js";
import { housingPlotAllowed } from "./housingConstruction.js";
import { gardenTileAllowed, isPaintType, pavedTileAllowed, pavedTileIsNew } from "./surfacePaint.js";
import { countRouteSearch } from "./routeStatistics.js";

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

/**
 * Tells whether a drag of the tool covers a route, a rectangle or a bridge. Every other tool places one building at the
 * tile under the pointer when the button is released.
 * @param {number} type BuildingType value
 * @returns {boolean} true when dragPreview plans the drag
 */
export function isDragType(type) {
  return LINEAR_TYPES.has(type) || AREA_TYPES.has(type) || isWallType(type) || isPaintType(type) ||
    type === BuildingType.ClearLand || type === BuildingType.SmallBridge || type === BuildingType.LargeBridge;
}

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
/** Terrain bit of a water tile (native TerrainFlagWater). */
const TERRAIN_WATER = 4;
/** Terrain bit of a building tile (native TerrainFlagBuilding). */
const TERRAIN_BUILDING = 8;
/** Terrain bit of a road tile (native TerrainFlagRoad). */
const TERRAIN_ROAD = 64;
/** Terrain bit of a canal tile (native TerrainFlagCanal). */
const TERRAIN_CANAL = 256;
/** Terrain bits that no route endpoint may hold (native TerrainMaskObstacle with TerrainFlagWall). */
const ENDPOINT_BLOCKED = 640963127;
/** What the route walk does on each tile (native MapPlaceRoutedBuilding mode). */
export const RouteWalkMode = Object.freeze({ road: 0, trace: 1, count: 2, canal: 3 });
/** Limit of the walk (native MapPlaceRoutedBuilding gives up when its count reaches 400, so 399 tiles are the most). */
const MAX_ROUTE_STEPS = 400;
/** Footprint bit of a plaza tile, and the footprint bits a laid route tile keeps (native property masks 128 and 239). */
const FOOTPRINT_PLAZA = 128;
const FOOTPRINT_WITHOUT_MARK = 239;
/** Grids a route changes while it is laid. */
const ROUTE_GRIDS = Object.freeze(["terrain", "images", "footprints", "edges", "canalWater"]);
/** Direction of the arrival at the target tile (native WalkerDirectionArrived). */
const DIRECTION_ARRIVED = 8;
/** Distance-field neighbours as [dx, dy] in native order: north, east, south, west. */
const NEIGHBOURS = [[0, -1], [1, 0], [0, 1], [-1, 0]];
/** Walk steps as [dx, dy] over the eight directions (native routeCoordinateDeltas). */
const WALK_STEPS = [[0, -1], [1, -1], [1, 0], [1, 1], [0, 1], [-1, 1], [-1, 0], [-1, -1]];
/** Walk step order by direction (native routePreferredDirections, rows 0 to 7; the steps 0, 2, 4, 6 are cardinal). */
const PREFERRED_STEPS = [[0, 2, 6, 4], [0, 2, 6, 4], [2, 4, 0, 6], [2, 4, 0, 6], [4, 6, 2, 0], [4, 6, 2, 0], [6, 0, 4, 2], [6, 0, 4, 2]];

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
  return (flags & ENDPOINT_BLOCKED) === 0;
}

/**
 * Tells whether a tile may take part in a route: inside the map and not in the map-edge margin (native route fill
 * stops at the margin).
 * @param {Object} grids city grids; their surface bounds give the map diamond
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {boolean} true when the tile is inside the routable area
 */
function routeInside(grids, x, y) {
  return keepsEdgeMargin(grids, x, y, MAP_MARGIN);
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
 * @param {boolean} [checked] false for the native MapConstructionDistances (the fill of the press and the water lift
 *   connection), which has no map-edge margin, starts no road on a canal tile that takes no road under it, admits no
 *   Roadblock and takes the vertical water-lift class on the north step only
 * @param {boolean} [counted] false for a fill the native does not make (the route plan of the ghost), which is no
 *   counted route search
 * @returns {Int32Array | null} distance per grid index (0 unreached, -1 marked and blocked), or null when the start tile is rejected
 */
export function roadDistanceField(grids, state, start, mode, checked = true, counted = true) {
  const routing = grids.citizenRouting;
  const terrain = grids.terrain;
  const inside = checked ? (x, y) => routeInside(grids, x, y) : insideMap;
  if (!inside(start % MAP_SIDE, Math.floor(start / MAP_SIDE))) return null;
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
  if (!checked && mode === 0 && (flags & TERRAIN_CANAL) !== 0 && !roadUnderCanal(grids, start)) return null;
  const objects = nonFloodplainObjects(state);
  if (cost === COST_CANAL_OBJECT && (mode !== 0 || !canPlaceRoadOnCanalObject(grids, start, objects))) return null;
  if (mode !== 0 && (flags & TERRAIN_ROAD) !== 0 && !canPlaceCanalOnRoad(grids, state, start)) return null;
  /* A fill whose start tile is accepted is one counted route search, as every distance fill of the routing. */
  if (counted) countRouteSearch();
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
      if (!inside(nx, ny)) continue;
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
        const admitted = checked && (d !== 0 || mode === 1) && type === BuildingType.Roadblock;
        const liftCost = d === 0 || (checked && d === 2) ? COST_WATER_LIFT_VERTICAL : COST_WATER_LIFT_HORIZONTAL;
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
 * Lays the road or canal bit on a tile of a route (native MapSetRoadTile and MapSetCanalTile). A tile outside the map
 * diamond is left alone and does not count. The tile loses the footprint bit 16; then every tile of its 3 by 3 block,
 * clipped to the map, that holds the bit and neither water nor a building takes its picture again: a road by its
 * neighbours, a canal as a dry channel unless the tile is a plaza. The ground around the block is drawn again last. The
 * tile is drawn during the walk, so the next tile of the route reads the pictures of the tiles laid before it.
 * @param {Object} grids grid object with terrain, footprints, images, edges and buildingIds
 * @param {Object | null} state city state with the building records and the flood lists
 * @param {number} x tile column
 * @param {number} y tile row
 * @param {number} flag terrain bit to set (road or canal)
 * @param {object | null} context game context for the pictures
 * @returns {boolean} true when the tile did not hold the bit yet (the native placed count)
 */
function setRouteTile(grids, state, x, y, flag, context) {
  if (!inSurfaceDiamond(grids, x, y)) return false;
  const index = gridIndex(x, y);
  const added = (grids.terrain[index] & flag) === 0;
  grids.terrain[index] = (grids.terrain[index] | flag) >>> 0;
  if (grids.footprints) grids.footprints[index] &= FOOTPRINT_WITHOUT_MARK;
  const bounds = surfaceBoundsOf(grids);
  const left = Math.max(bounds.left, x - 1);
  const top = Math.max(bounds.top, y - 1);
  const right = Math.min(bounds.right, x + 1);
  const bottom = Math.min(bounds.bottom, y + 1);
  const orientation = grids.orientation ?? 0;
  const floodObjects = state ? inactiveFloodTiles(state) : undefined;
  for (let row = top; row <= bottom; row++) {
    for (let column = left; column <= right; column++) {
      const at = gridIndex(column, row);
      const flags = grids.terrain[at];
      if ((flags & flag) === 0 || (flags & (TERRAIN_WATER | TERRAIN_BUILDING)) !== 0) continue;
      if (flag === TERRAIN_ROAD) setRoadImage(context, grids, state, column, row, orientation, floodObjects);
      else if (((grids.footprints?.[at] ?? 0) & FOOTPRINT_PLAZA) === 0) refreshCanalImage(grids, state, context, at, CanalRefresh.dry);
    }
  }
  // The native passes the clipped width of the block as the size of both axes.
  refreshSurroundingEmpty(grids, left, top, right - left + 1, context, orientation, state?.flood?.lists ?? state?.floodLists, state);
  return added;
}

/**
 * Walks from the end tile down the distance field to the target tile (native MapPlaceRoutedBuilding): each step takes
 * the first preferred neighbour whose distance is positive and smaller than the current one and that is no canal
 * without room for a bridge, until the direction to the target is arrived. The road and canal modes lay each tile
 * during the walk, so a tile already laid counts in the tests of the next one, and a failed walk keeps the tiles laid
 * so far. The walk fails on a tile with no distance (unless it is a Roadblock) or when it reaches 400 tiles.
 * @param {Object} grids grid object with buildingIds and terrain, changed in the road and canal modes
 * @param {Object | null} state city state with the building records
 * @param {Int32Array} distance distance field built from the target tile
 * @param {number} targetX column of the target tile (the pressed start)
 * @param {number} targetY row of the target tile
 * @param {number} x column of the walk start (the tile under the pointer)
 * @param {number} y row of the walk start
 * @param {number} mode RouteWalkMode value
 * @param {object | null} [context] game context for the pictures of the laid tiles
 * @returns {{ok: boolean, tiles: Array<{x: number, y: number}>, count: number}} whether the target was reached, the
 *   walked tiles from the end, and the native placed count (tiles newly laid, or every tile in the count mode)
 */
export function walkDistanceField(grids, state, distance, targetX, targetY, x, y, mode, context = null) {
  const terrain = grids.terrain;
  const tiles = [];
  let count = 0;
  let cx = x;
  let cy = y;
  if (!insideMap(cx, cy)) return { ok: false, tiles, count };
  for (let steps = 1; ; steps++) {
    const current = gridIndex(cx, cy);
    const value = distance[current];
    if (value <= 0 && buildingTypeAt(grids, state, current) !== BuildingType.Roadblock) return { ok: false, tiles, count };
    if (mode === RouteWalkMode.road) {
      if ((terrain[current] & TERRAIN_CANAL) !== 0 && !roadUnderCanal(grids, current)) return { ok: false, tiles, count };
      if (setRouteTile(grids, state, cx, cy, TERRAIN_ROAD, context)) count++;
    } else if (mode === RouteWalkMode.canal) {
      if ((terrain[current] & TERRAIN_ROAD) !== 0 && !canPlaceCanalOnRoad(grids, state, current)) return { ok: false, tiles, count };
      if (setRouteTile(grids, state, cx, cy, TERRAIN_CANAL, context)) count++;
    } else if (mode === RouteWalkMode.count) count++;
    tiles.push({ x: cx, y: cy });
    const direction = generalDirection(cx, cy, targetX, targetY);
    if (direction === DIRECTION_ARRIVED) return { ok: true, tiles, count };
    let chosen = null;
    for (const step of PREFERRED_STEPS[direction]) {
      const nx = cx + WALK_STEPS[step][0];
      const ny = cy + WALK_STEPS[step][1];
      if (!insideMap(nx, ny)) continue;
      const at = gridIndex(nx, ny);
      const next = distance[at];
      if (next > 0 && next < value && ((terrain[at] & TERRAIN_CANAL) === 0 || roadUnderCanal(grids, at))) {
        chosen = [nx, ny];
        break;
      }
    }
    if (chosen === null || steps + 1 >= MAX_ROUTE_STEPS) return { ok: false, tiles, count };
    [cx, cy] = chosen;
  }
}

/**
 * Lays the native route of a linear drag on the grids: the distance field from the pressed tile, then the walk from the
 * tile under the pointer. Roads and ditches check their endpoints first (native ConstructionPlaceRoadRoute and
 * ConstructionPlaceCanalRoute); walls use the wall field and lay nothing here. A road route sets the road bit, a ditch
 * the canal bit, each tile with its pictures. In the map editor the distance field is the unchecked one (native
 * MapConstructionDistances instead of MapConstructionCheckedDistances).
 * @param {Object} grids grid object with citizenRouting, terrain, buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} type BuildingType value of the linear type
 * @param {number} x0 pressed start column
 * @param {number} y0 pressed start row
 * @param {number} x1 column under the pointer
 * @param {number} y1 row under the pointer
 * @param {object | null} [context] game context for the pictures of the laid tiles
 * @param {boolean} [counted] false when the fill is no counted route search (the route plan of the ghost)
 * @returns {{ok: boolean, tiles: Array<{x: number, y: number}>, count: number}} result of the walk (walkDistanceField)
 */
export function layRoute(grids, state, type, x0, y0, x1, y1, context = null, counted = true) {
  const none = { ok: false, tiles: [], count: 0 };
  if (!grids?.citizenRouting || !grids.terrain || !grids.buildingIds) return none;
  if (!insideMap(x0, y0) || !insideMap(x1, y1)) return none;
  const start = gridIndex(x0, y0);
  if (type === BuildingType.Wall) {
    return walkDistanceField(grids, state, wallDistanceField(grids, start), x0, y0, x1, y1, RouteWalkMode.trace);
  }
  const road = type === BuildingType.Road;
  if (!endpointAllowed(grids, state, x0, y0, true)) return none;
  if (!endpointAllowed(grids, state, x1, y1, !road)) return none;
  const checked = state?.editorActive !== 1 && state?.editorActive !== true;
  const distance = roadDistanceField(grids, state, start, road ? 0 : 1, checked, counted);
  if (distance === null) return none;
  return walkDistanceField(grids, state, distance, x0, y0, x1, y1, road ? RouteWalkMode.road : RouteWalkMode.canal, context);
}

/**
 * Runs the distance fill of a press (native ConstructionBegin): the road tool fills the road distances from the pressed
 * tile, the irrigation ditch and the water lift tool the ditch distances, each with the unchecked rules. The preview and
 * the commit fill again from the same tile, so the press leaves only its counted route search.
 * @param {Object} grids grid object with citizenRouting, terrain, buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} type construction tool of the press
 * @param {number} x pressed tile column
 * @param {number} y pressed tile row
 * @returns {void}
 */
export function beginRouteFill(grids, state, type, x, y) {
  const road = type === BuildingType.Road;
  if (!road && type !== BuildingType.IrrigationDitch && type !== BuildMenuRow.WaterLiftTool) return;
  if (!grids?.citizenRouting || !grids.terrain || !grids.buildingIds || !insideMap(x, y)) return;
  roadDistanceField(grids, state, gridIndex(x, y), road ? 0 : 1, false);
}

/**
 * Tries the route of a linear drag and puts the grids back as they were. The trial is the plan of the ghost, a fill the
 * native does not make, so it is no counted route search.
 * @param {Object} grids grid object with citizenRouting, terrain, buildingIds
 * @param {Object | null} state city state with the building records
 * @param {number} type BuildingType value of the linear type
 * @param {number} x0 pressed start column
 * @param {number} y0 pressed start row
 * @param {number} x1 column under the pointer
 * @param {number} y1 row under the pointer
 * @returns {{ok: boolean, tiles: Array<{x: number, y: number}>, count: number}} result of layRoute
 */
function trialRoute(grids, state, type, x0, y0, x1, y1) {
  const saved = ROUTE_GRIDS.filter((name) => grids?.[name]).map((name) => [name, grids[name].slice()]);
  const result = layRoute(grids, state, type, x0, y0, x1, y1, null, false);
  for (const [name, values] of saved) grids[name].set(values);
  return result;
}

/**
 * Plans the native route of a linear drag without changing the grids. Returns the tiles in walk order, from the pointer
 * back to the pressed tile, or null when no route exists.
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
  const route = trialRoute(grids, state, type, x0, y0, x1, y1);
  return route.ok ? route.tiles : null;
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
 * each cell carries its validity and the cost is the valid count times the model cost. Clear land has no cost here: it
 * is the placed count of the painted preview. The preview does not change the grids.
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
    // Native preview cost: the placed count of ConstructionDemolish in preview times the clear land cost, which the
    // painted preview returns (constructionPreview.js paintPreview keeps it as the session count).
    return { anchors: cells, cells, cost: 0, routed: true };
  }
  if (LINEAR_TYPES.has(type)) {
    // Native cost: the tiles that newly take the road or canal, so a tile that already holds it is free.
    const route = trialRoute(grids, state, type, x0, y0, x1, y1);
    const routed = route.tiles.length > 0;
    const anchors = route.tiles.map(({ x, y }) => ({ x, y, valid: true }));
    const cells = routed ? anchors : [{ x: x1, y: y1, valid: false }];
    return { anchors, cells, cost: route.count * (models?.[type]?.cost ?? 0), routed };
  }
  if (isPaintType(type)) {
    // Native ConstructionPaintPavedRoads and ConstructionPaintGardens over the rectangle.
    const plaza = type === BuildingType.Plaza;
    const cells = rectangleTiles(x0, y0, x1, y1).map(({ x, y }) => ({
      x, y, valid: plaza ? pavedTileAllowed(grids, gridIndex(x, y)) : gardenTileAllowed(grids, state, x, y),
    }));
    const placed = cells.filter(({ x, y, valid }) => valid && (!plaza || pavedTileIsNew(grids, gridIndex(x, y)))).length;
    return { anchors: cells, cells, cost: placed * (models?.[type]?.cost ?? 0), routed: true };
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
