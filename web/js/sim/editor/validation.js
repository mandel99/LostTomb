/**
 * Checks of a map before it is saved (native editor/Validation.c): the first problem found stops the save.
 */
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { animalTerrainAllowed, landPointAllowed } from "../animalTerrain.js";
import { geometryOf } from "../waterRevalidation.js";
import { mapPoint, mapPoints } from "./editorState.js";
import { LAST_LAND_INVASION } from "./paintApply.js";
import { Terrain } from "./terrainFlags.js";

/** Most kinds of food an empire may sell. */
const FOOD_KIND_LIMIT = 4;
/** Resources that are food: the ids after "none" and before the first other good. */
const LAST_FOOD = 8;
/** Empire object of a city and the city types that count: ours, then the types up to foreign with a route. */
const CITY_OBJECT = 1;
const OUR_CITY = 0;
const LAST_CITY_TYPE = 6;
const OUR_FOOD_SLOTS = 8;

/** Message box texts (title and body entry of text group 5) of each check. */
export const MapProblem = Object.freeze({
  animals: { title: 108, body: 109 }, fishing: { title: 127, body: 128 }, landRoute: { title: 129, body: 130 },
  river: { title: 131, body: 132 }, landInvasion: { title: 133, body: 134 }, seaInvasion: { title: 135, body: 136 },
  food: { title: 121, body: 122 },
});

/**
 * Whether both coordinates are set: not negative.
 * @param {{x: number, y: number}} point map point
 * @returns {boolean} true when the point is on the map
 */
function isPlaced(point) {
  return point.x >= 0 && point.y >= 0;
}

/**
 * Whether a point is set as the entry, exit and river checks read it.
 * @param {{x: number, y: number}} point map point
 * @returns {boolean} true when a coordinate is above zero
 */
function isMarked(point) {
  return point.x > 0 || point.y > 0;
}

/**
 * Counts the kinds of food sold in the empire (native EmpireCountFoodKinds).
 * @param {Object[]} objects empire objects with kind, inUse, cityType, routeId and the sold resource slots
 * @returns {number} the count
 */
export function countFoodKinds(objects) {
  const kinds = new Set();
  for (const object of objects) {
    if (!object.inUse || object.kind !== CITY_OBJECT) continue;
    const ours = object.cityType === OUR_CITY;
    if (!ours && (object.cityType > LAST_CITY_TYPE || object.routeId === 0)) continue;
    for (const resource of ours ? object.sold.slice(0, OUR_FOOD_SLOTS) : object.sold) {
      if (resource > 0 && resource <= LAST_FOOD) kinds.add(resource);
    }
  }
  return kinds.size;
}

/**
 * Finds the first problem that keeps the map from being saved.
 * @param {Object} state city state of the editor with grids and scenarioMetadata
 * @param {Object[]} empireObjects empire objects of the scenario
 * @returns {{title: number, body: number}|null} the message texts, or null when the map may be saved
 */
export function findMapProblem(state, empireObjects) {
  const { terrain } = state.grids;
  const { origin } = geometryOf(state);
  const section = state.scenarioMetadata;
  /**
   * Terrain under a point.
   * @param {{x: number, y: number}} point map point
   * @returns {number} the terrain bits
   */
  const under = ({ x, y }) => terrain[origin + y * MAP_SIDE + x] ?? 0;
  /**
   * Whether water lies under a point.
   * @param {{x: number, y: number}} point map point
   * @returns {boolean} true on water
   */
  const onWater = (point) => (under(point) & Terrain.Water) !== 0;
  const animals = [[mapPoints(section, "predators"), 0], [mapPoints(section, "prey"), 1]];
  if (animals.some(([points, mode]) => points.some((point) => isPlaced(point) && !animalTerrainAllowed(state, under(point), mode)))) return MapProblem.animals;
  if (mapPoints(section, "fishing").some((point) => isPlaced(point) && !onWater(point))) return MapProblem.fishing;
  if (["landEntry", "landExit"].map((name) => mapPoint(section, name)).some((point) => isMarked(point) && !landPointAllowed(under(point)))) return MapProblem.landRoute;
  if (["riverEntry", "riverExit"].map((name) => mapPoint(section, name)).some((point) => isMarked(point) && !onWater(point))) return MapProblem.river;
  const invasion = mapPoints(section, "invasion");
  if (invasion.slice(0, LAST_LAND_INVASION).some((point) => isPlaced(point) && !landPointAllowed(under(point)))) return MapProblem.landInvasion;
  if (invasion.slice(LAST_LAND_INVASION).some((point) => isPlaced(point) && !onWater(point))) return MapProblem.seaInvasion;
  return countFoodKinds(empireObjects) <= FOOD_KIND_LIMIT ? null : MapProblem.food;
}
