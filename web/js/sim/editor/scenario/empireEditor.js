/**
 * State and rules of the empire editor: its tools, objects, city resources and the checks that run while a city is
 * selected (native EmpireObjectPlace.c, CityDetailButtons.c, PermissionButtons.c, EmpireQueries.c, SelectList.c and
 * EmpireResourceValidation.c).
 */
import { EmpireCityType, EmpireObjectKind, OBJECT_CAPACITY, RESOURCE_COUNT, isTradingCity } from "../../empire.js";
import { ResourceId } from "../../buildMenu.js";
import { BOUGHT_SLOTS, SOLD_SLOTS, emptyEmpireObject } from "./scenarioState.js";
import { FIRST_ROUTE, ROUTE_LIMIT, clearRoute, freeRoute, routeAt } from "./empireRoutes.js";
import { int16 } from "./numericInput.js";
import { isCity, resourceAvailable } from "./resources.js";
import { TradeAmount, setTradeAmount, tradeAmountOf } from "./trade.js";
import { monumentGoodsAvailable } from "./goals.js";
import { withdrawForWarning } from "./permissions.js";

/** Tools of the empire editor (EmpireEditorToolContext), in the numbers of its buttons. */
export const EmpireTool = Object.freeze({ Load: 0, Add: 1, Edit: 2, Delete: 3, None: 4, Exit: 8, NewRoute: 14, Routes: 15 });
/** Steps of the ornament picture buttons. */
export const ImageStep = Object.freeze({ Next: 0, Previous: 1, First: 2, Middle: 3, Last: 4 });
/** Popups and warnings of the editor. */
export const EmpirePopup = Object.freeze({ TooManyCities: 34, TooManyFoods: 125 });
export const EmpireWarning = Object.freeze({ FoodKinds: 69, MeatNeedsStraw: 70, StrawGone: 71, MonumentGone: 87 });

/** Object states: being placed and placed. */
const PLACING = 1;
const PLACED = 2;
/** Most cities of an empire. */
const CITY_LIMIT = 60;
/** Food kinds a mission may have, and the resource slots of our city that count for them. */
const FOOD_KINDS = 4;
const OUR_FOOD_SLOTS = 8;
/** Frames an edited city keeps its type before the single-capital rules change it. */
const EDIT_COUNTDOWN = 10;
/** Route whose trade limits lie under the record before the route table, and the mask that clears a second byte. */
const OVERLAID_ROUTE = 18;
const WITHOUT_SECOND_BYTE = ~(255 << 8);
/** Size of a label. */
export const LABEL_SIZE = Object.freeze({ width: 90, height: 20 });
/** Trade limit of each trade amount. */
const TRADE_LIMITS = Object.freeze([0, 15, 25, 40]);
/** Resources our city cannot be given: finished goods come from its own workshops. */
const OURS_EXCLUDED = new Set([
  ResourceId.Straw, ResourceId.Weapons, ResourceId.Bricks, ResourceId.Pottery, ResourceId.Beer, ResourceId.Linen, ResourceId.LuxuryGoods,
  ResourceId.Gold, ResourceId.Papyrus, ResourceId.UnusedResource, ResourceId.Chariots, ResourceId.Oil,
]);
/** Last resource of our city's list. */
const OURS_LAST = ResourceId.Henna;

/**
 * State of the editor when the mission opens; it lives as long as the scenario.
 * @returns {Object} tool, kind and picture of a new object, selected object and route, and the moving route point
 */
export function createEmpireEditorState() {
  return { tool: EmpireTool.None, addKind: EmpireObjectKind.Ornament, image: 0, selected: 0, next: 0, route: FIRST_ROUTE, drag: -1 };
}

/**
 * Slot of the next new object (the first that is not placed).
 * @param {Object[]} objects empire objects
 * @returns {number} the slot
 */
export function nextObjectSlot(objects) {
  const slot = objects.findIndex((object) => object.inUse < PLACED);
  return slot < 0 ? OBJECT_CAPACITY - 1 : slot;
}

/**
 * Sets the trade limits of every route from the amounts of its city (EmpireObjectsInitCities).
 * @param {Object} scenario editor scenario; city routes above the last one become the last one
 * @returns {void}
 */
export function initTradeLimits(scenario) {
  for (const city of scenario.empire.objects.filter(isCity).slice(0, CITY_LIMIT)) {
    city.routeId = Math.min(city.routeId, ROUTE_LIMIT - 1);
    for (let resource = 1; resource < RESOURCE_COUNT; resource += 1) {
      const at = city.routeId * RESOURCE_COUNT + resource;
      if (at < scenario.tradeLimits.length) scenario.tradeLimits[at] = TRADE_LIMITS[tradeAmountOf(city, resource)] ?? 0;
    }
  }
}

/**
 * With every route taken the native clears route -1, whose length and point count lie over the trade limits of route 18:
 * the limit of pomegranates becomes 0 and the limit of game meat loses its second byte (EmpireEditorTool).
 * @param {number[]} tradeLimits yearly limits by route and resource, updated in place
 * @returns {void}
 */
function clearOverlaidLimits(tradeLimits) {
  const row = OVERLAID_ROUTE * RESOURCE_COUNT;
  if (row + ResourceId.GameMeat >= tradeLimits.length) return;
  tradeLimits[row + ResourceId.GameMeat] &= WITHOUT_SECOND_BYTE;
  tradeLimits[row + ResourceId.Pomegranates] = 0;
}

/**
 * Number of food kinds the empire supplies (EmpireCountFoodKinds): our first eight resources and all of the cities with
 * a trade route.
 * @param {Object[]} objects empire objects
 * @returns {number} the count
 */
export function countFoodKinds(objects) {
  const foods = new Set();
  for (const city of objects) {
    if (!isCity(city)) continue;
    const ours = city.cityType === EmpireCityType.Ours;
    if (!ours && (city.cityType > EmpireCityType.Foreign || city.routeId === 0)) continue;
    for (const resource of ours ? city.sold.slice(0, OUR_FOOD_SLOTS) : city.sold) {
      if (resource > ResourceId.ResourceNone && resource < ResourceId.ResourceFoodEnd) foods.add(resource);
    }
  }
  return foods.size;
}

/**
 * Whether the mission has few enough foods to leave the editor (EmpireEditorFoodKindsValid).
 * @param {Object[]} objects empire objects
 * @returns {boolean} true for at most four
 */
export function foodKindsValid(objects) {
  return countFoodKinds(objects) <= FOOD_KINDS;
}

/**
 * Deletes an object (EmpireHitObjectRemove): the ones after it move up.
 * @param {Object[]} objects empire objects, updated in place
 * @param {number} index object slot
 * @returns {void}
 */
export function removeObject(objects, index) {
  if (objects[index].inUse === 0) return;
  objects[index] = emptyEmpireObject(index);
  for (let i = index + 1; i < OBJECT_CAPACITY && objects[i].inUse !== 0; i += 1) {
    objects[i - 1] = Object.assign(objects[i], { index: i - 1 });
    objects[i] = emptyEmpireObject(i);
  }
}

/**
 * Picture an object shows in the editor.
 * @param {Object} object empire object
 * @param {{base: number, limit: number}} ornaments first and last ornament picture
 * @param {(object: Object) => number} cityImage picture of a city
 * @returns {number} image id
 */
export function objectImage(object, ornaments, cityImage) {
  if (object.kind === EmpireObjectKind.City) return cityImage(object);
  if (object.kind !== EmpireObjectKind.Ornament) return object.imageId;
  return Math.min(ornaments.base + object.imageOffset, ornaments.limit);
}

/**
 * Presses a tool button (EmpireEditorTool). Exit and load are the window's.
 * @param {Object} scenario editor scenario
 * @param {Object} editor editor state, updated in place
 * @param {number} tool pressed tool
 * @param {{ornaments: {base: number, limit: number}, cityImage: (object: Object) => number}} images picture lookups
 * @returns {void}
 */
export function pressTool(scenario, editor, tool, images) {
  const { objects, routes } = scenario.empire;
  editor.next = nextObjectSlot(objects);
  if (tool === EmpireTool.Edit && editor.next <= 0) return;
  if (tool === EmpireTool.Delete) {
    removeObject(objects, editor.selected);
    editor.next = nextObjectSlot(objects);
    initTradeLimits(scenario);
    // The native steps to the next object after the ones behind the deleted one have moved up.
    editor.selected = Math.max(0, Math.min(editor.selected + 1, editor.next - 1));
    if (objects[editor.selected].inUse !== 0) editor.image = objects[editor.selected].imageId;
    return;
  }
  editor.tool = tool;
  if (tool === EmpireTool.NewRoute) {
    editor.route = freeRoute(routes);
    if (editor.route >= 0) clearRoute(routes[editor.route]);
    else clearOverlaidLimits(scenario.tradeLimits);
  } else if (tool === EmpireTool.Routes) editor.route = FIRST_ROUTE;
  else if (tool === EmpireTool.Edit) {
    const object = objects[editor.selected];
    if (object.inUse === 0) return;
    editor.image = objectImage(object, images.ornaments, images.cityImage);
    if (object.kind === EmpireObjectKind.City) object.imageId = editor.image;
  }
}

/**
 * Steps the ornament picture (EmpireEditorStepImage); the ends wrap, and an edited object takes the picture.
 * @param {Object[]} objects empire objects
 * @param {Object} editor editor state, updated in place
 * @param {number} step step button (ImageStep)
 * @param {{base: number, limit: number}} ornaments first and last ornament picture
 * @returns {void}
 */
export function stepImage(objects, editor, step, { base, limit }) {
  const target = {
    [ImageStep.Previous]: editor.image - 1, [ImageStep.Next]: editor.image + 1, [ImageStep.First]: base,
    [ImageStep.Middle]: base + Math.trunc((limit - base) / 2), [ImageStep.Last]: limit,
  }[step];
  editor.image = target > limit ? base : target < base ? limit : target;
  const object = objects[editor.selected];
  if (editor.tool !== EmpireTool.Edit || object.inUse === 0) return;
  object.imageId = editor.image;
  object.imageOffset = editor.image - base;
}

/**
 * Places or moves an object under the mouse (EmpireObjectPlace).
 * @param {Object} scenario editor scenario
 * @param {Object} editor editor state, updated in place
 * @param {{index: number, at: {x: number, y: number}, released: boolean, isNew: boolean}} press object slot, the mouse
 *   on the map, whether the button was let go, and whether the object is a new one
 * @param {{ornaments: {base: number, limit: number}, sizeOf: (image: number) => {width: number, height: number}}} images
 *   picture lookups
 * @returns {number} popup id, 0 when the object was placed
 */
export function placeObject(scenario, editor, { index, at, released, isNew }, { ornaments, sizeOf }) {
  const { objects } = scenario.empire;
  const object = objects[index];
  let newCity = false;
  if (object.inUse === 0) {
    if (editor.addKind === EmpireObjectKind.City && objects.filter(isCity).length >= CITY_LIMIT) {
      editor.tool = EmpireTool.None;
      return EmpirePopup.TooManyCities;
    }
    object.kind = editor.addKind;
    object.imageId = editor.image;
    newCity = editor.addKind === EmpireObjectKind.City;
    if (editor.addKind === EmpireObjectKind.Ornament) object.imageOffset = Math.min(editor.image - ornaments.base, ornaments.limit);
  }
  editor.selected = index;
  object.inUse = released ? PLACED : PLACING;
  const { width, height } = object.kind === EmpireObjectKind.Label ? LABEL_SIZE : sizeOf(object.imageId);
  const x = int16(at.x - Math.trunc(width / 2));
  const y = int16(at.y - Math.trunc(height / 2));
  const expanded = scenario.metadata.empireExpanded !== 0;
  if (expanded) Object.assign(object, { secondaryX: x, secondaryY: y });
  if (!expanded || isNew) Object.assign(object, { x, y });
  object.imageWidth = width;
  object.imageHeight = height;
  if (newCity) {
    object.cityType = EmpireCityType.EgyptianTrade;
    initTradeLimits(scenario);
  }
  return 0;
}

/**
 * Moves the selected object with the arrow keys (EditorEmpireNudgeObject).
 * @param {Object} scenario editor scenario
 * @param {Object} editor editor state
 * @param {number} dx step to the right
 * @param {number} dy step down
 * @returns {boolean} true when it moved
 */
export function nudgeObject(scenario, editor, dx, dy) {
  const object = scenario.empire.objects[editor.selected];
  if (editor.tool !== EmpireTool.Edit || object.inUse === 0) return false;
  const [x, y] = scenario.metadata.empireExpanded !== 0 ? ["secondaryX", "secondaryY"] : ["x", "y"];
  object[x] = int16(object[x] + dx);
  object[y] = int16(object[y] + dy);
  return true;
}

/**
 * Starts the edit of a city field: the city keeps its type for a while.
 * @param {Object} object empire object, updated in place
 * @returns {boolean} false for an unused slot
 */
export function beginCityEdit(object) {
  if (object.inUse === 0) return false;
  object.cityTypeCountdown = EDIT_COUNTDOWN;
  return true;
}

/**
 * Selects a route by its number (EditorRouteSelectionCompleted); an unused one starts with the new route tool.
 * @param {Object[]} routes routes
 * @param {Object} editor editor state, updated in place
 * @param {number} number typed route number
 * @returns {void}
 */
export function selectRoute(routes, editor, number) {
  if (number < FIRST_ROUTE || number >= ROUTE_LIMIT) {
    editor.route = FIRST_ROUTE;
    return;
  }
  editor.route = number;
  const route = routes[number];
  if (route.points.length <= 1) route.inUse = 0;
  if (route.inUse !== 0) return;
  clearRoute(route);
  editor.tool = EmpireTool.NewRoute;
}

/**
 * Deletes the selected route (EditorRouteRemove) and selects the one before it.
 * @param {Object[]} routes routes
 * @param {Object} editor editor state, updated in place
 * @returns {void}
 */
export function deleteRoute(routes, editor) {
  clearRoute(routeAt(routes, editor.route));
  if (editor.route > FIRST_ROUTE) editor.route -= 1;
}

/**
 * Resources that a slot of the selected city can take: none first, then the ones no other slot holds.
 * @param {Object} city empire object
 * @param {"sold"|"bought"} list resource list
 * @param {number} slot slot in the list
 * @returns {number[]} resource ids
 */
export function resourceChoices(city, list, slot) {
  const ours = city.cityType === EmpireCityType.Ours;
  const last = ours ? OURS_LAST : ResourceId.Marble;
  const items = [0];
  for (let resource = 1; resource <= last; resource += 1) {
    if (ours ? OURS_EXCLUDED.has(resource) : resource === ResourceId.UnusedResource) continue;
    if (city[list][slot] === resource || !city[list].includes(resource)) items.push(resource);
  }
  return items;
}

/**
 * Follows a changed slot in the yearly amounts (EditorPermissionUpdate): a resource that is no longer traded gets none,
 * a new one a medium amount unless it has an amount already. The sold list looks into the bought one and the bought list
 * into the sold one. A slot that held nothing skips the comparison of the old and the new resource, as the native does.
 * @param {Object} city empire object, updated in place
 * @param {"sold"|"bought"} list edited list
 * @param {number} previous resource the slot held before
 * @param {number} current resource it holds now
 * @returns {void}
 */
function updateTradeAmount(city, list, previous, current) {
  const other = list === "sold" ? city.bought : city.sold;
  if (previous !== 0) {
    if (previous === current) return;
    if (!other.includes(previous)) setTradeAmount(city, previous, TradeAmount.None);
  }
  if (tradeAmountOf(city, current) !== TradeAmount.None) return;
  if (!other.includes(current)) setTradeAmount(city, current, TradeAmount.Medium);
}

/**
 * Puts a resource into a slot of a city (EditorSelectListChoose in the food list, then the list's completion). The sold
 * list refuses a food too many, and our meat without straw.
 * @param {Object} scenario editor scenario
 * @param {Object} city empire object, updated in place
 * @param {"sold"|"bought"} list edited list
 * @param {number} slot slot in the list
 * @param {number} resource chosen resource
 * @returns {number} warning id, 0 when the resource was taken
 */
export function chooseResource(scenario, city, list, slot, resource) {
  const slots = city[list];
  const previous = slots[slot];
  const ours = city.cityType === EmpireCityType.Ours;
  if (resource > 0 && resource < ResourceId.ResourceFoodEnd) {
    slots[slot] = 0;
    const kinds = countFoodKinds(scenario.empire.objects);
    if ((!ours && kinds > FOOD_KINDS) || (kinds === FOOD_KINDS && !resourceAvailable(scenario, resource))) {
      // The native looks the old value up in our 14 or in the first 8 sold slots of the others: any other slot stays empty.
      slots[slot] = list === "sold" && (ours || slot < BOUGHT_SLOTS) ? previous : 0;
      return EmpireWarning.FoodKinds;
    }
    if (ours && resource === ResourceId.Meat && !resourceAvailable(scenario, ResourceId.Straw)) return EmpireWarning.MeatNeedsStraw;
  }
  slots[slot] = resource;
  // The list of our own city has no completion.
  if (!ours) updateTradeAmount(city, list, previous, resource);
  return 0;
}

/**
 * Sorts a resource list, drops repeated resources and moves the empty slots to its end.
 * @param {number[]} slots resource slots, updated in place
 * @param {number} length number of slots
 * @returns {void}
 */
function sortUnique(slots, length) {
  const kept = [...new Set(slots)].filter(Boolean).sort((a, b) => a - b);
  for (let i = 0; i < length; i += 1) slots[i] = kept[i] ?? 0;
}

/**
 * Checks the selected city (EmpireValidateResources): our meat needs straw, the resource lists are kept in order, and
 * monuments and buildings that lost their goods leave the mission.
 * @param {Object} scenario editor scenario
 * @param {Object} city selected city, updated in place
 * @returns {number} the last warning raised, 0 for none
 */
export function validateCity(scenario, city) {
  let warning = 0;
  const meat = city.sold.indexOf(ResourceId.Meat);
  if (city.cityType === EmpireCityType.Ours && meat >= 0 && !resourceAvailable(scenario, ResourceId.Straw)) {
    city.sold[meat] = 0;
    warning = EmpireWarning.StrawGone;
  }
  sortUnique(city.sold, SOLD_SLOTS);
  sortUnique(city.bought, BOUGHT_SLOTS);
  const goals = scenario.metadata.goalDefinitionIds;
  for (let slot = 0; slot < goals.length; slot += 1) {
    if (monumentGoodsAvailable(scenario, goals[slot])) continue;
    goals[slot] = 0;
    warning = EmpireWarning.MonumentGone;
  }
  // A raised warning keeps the buildings until the next check.
  return warning !== 0 ? warning : withdrawForWarning(scenario);
}

/**
 * Counts the edit time of the objects down.
 * @param {Object[]} objects empire objects, updated in place
 * @returns {void}
 */
function countDown(objects) {
  for (const object of objects) if (object.inUse !== 0 && object.cityTypeCountdown !== 0) object.cityTypeCountdown -= 1;
}

/**
 * Keeps one city of ours and one of the Pharaoh (EmpireEditorObjectsStart and EmpireEditorUpdateCityKinds): with more
 * than one, those that were not edited lately become Egyptian cities.
 * @param {Object} scenario editor scenario, updated in place
 * @returns {boolean} true when a city changed its type
 */
export function settleCityTypes(scenario) {
  const { objects } = scenario.empire;
  let changed = false;
  const demote = (types, replace) => {
    countDown(objects);
    const cities = objects.filter((object) => isCity(object) && types.includes(object.cityType));
    if (cities.length === 1) return;
    for (const city of cities) {
      if (city.cityTypeCountdown !== 0) continue;
      city.cityType = replace(city.cityType);
      changed = true;
    }
  };
  demote([EmpireCityType.Ours], () => EmpireCityType.Egyptian);
  // The native sets this flag for every count of our cities.
  scenario.metadata.kingdomFixed = 1;
  demote([EmpireCityType.PharaohTrade, EmpireCityType.Pharaoh], (type) => (isTradingCity(type) ? EmpireCityType.EgyptianTrade : EmpireCityType.Egyptian));
  return changed;
}

/** Margin around an object that still picks it, and the distance no pick exceeds. */
const PICK_MARGIN = 8;
const PICK_DISTANCE = 10000;

/**
 * Object nearest to a right press (EmpirePickObjectOnRightPress); the table ends at its first free slot.
 * @param {Object} scenario editor scenario
 * @param {{x: number, y: number}} at position on the map
 * @returns {number} object slot, or -1
 */
export function pickObject(scenario, at) {
  const expanded = scenario.metadata.empireExpanded !== 0;
  let picked = -1;
  let nearest = PICK_DISTANCE;
  for (const object of scenario.empire.objects) {
    if (object.inUse === 0) break;
    const [left, top] = expanded ? [object.secondaryX, object.secondaryY] : [object.x, object.y];
    const { imageWidth: width, imageHeight: height } = object;
    if (at.x < left - PICK_MARGIN || at.x >= left + width + PICK_MARGIN || at.y < top - PICK_MARGIN || at.y >= top + height + PICK_MARGIN) continue;
    const distance = Math.max(Math.abs(at.x - left - Math.trunc(width / 2)), Math.abs(at.y - top - Math.trunc(height / 2)));
    if (distance < nearest) [picked, nearest] = [object.index, distance];
  }
  return picked;
}
