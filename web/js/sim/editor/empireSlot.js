/**
 * Loads an empire of the empire file into the map (native EmpireFileLoadSlot of editor/EmpireFileRoutes.c, the Reset button
 * of the empire editor).
 *
 * The original then writes the empire back into the file. That step is left out: the file is a part of the installed game,
 * and the write stores the records in another size than the read takes, so a second Reset would read damaged objects. With the
 * file as the game installs it, read only, the write has no effect in the original either.
 */
import { OBJECT_BYTES, OBJECT_CAPACITY, POINT_CAPACITY, ROUTE, ROUTE_BYTES, ROUTE_CAPACITY, EmpireRouteKind } from "../empire.js";
import { upgradeEmpireObjectFlags } from "../mapUpgrade.js";
import { clearRoute, resampleRoute } from "./scenario/empireRoutes.js";
import { decodeObjectSlots, decodeRouteSlots } from "./scenario/scenarioState.js";

/** The empire file of the game. */
export const EMPIRE_FILE = "Pharaoh2.emp";
/** Layout of the file: the slot headers, then the objects in their first record size, then the routes of each slot. */
const SLOT_COUNT = 40;
const SLOT_HEADER_BYTES = 32;
const OBJECTS_AT = 1280;
const FILE_OBJECT_BYTES = 76;
const ROUTES_AT = 785280;
const SLOT_ROUTE_BYTES = 16200;
/** Offset of the path pointer in a route record; a stored route has none. */
const ROUTE_PATH = 4;
/** Sample distance of a new route and the longest one. */
const DEFAULT_STEP = 5;
const LONGEST_STEP = 50;

/**
 * Reads the empire of a slot. The objects always come from the first slot, only the routes from the chosen one.
 * @param {ArrayBuffer} file bytes of the empire file
 * @param {number} slot slot of the routes
 * @param {{empireObjects: {data: Uint8Array}, empireCitySlots?: {data: Uint8Array}}} sections sections of the map; the slot
 *   header is copied to the current slot
 * @param {number} currentSlot slot of the running game (the climate the map started with)
 * @returns {{objects: Object[], routes: Object[]}|null} the empire, or null for a slot outside the file
 */
export function readEmpireSlot(file, slot, sections, currentSlot) {
  if (slot < 0 || slot >= SLOT_COUNT) return null;
  sections.empireCitySlots?.data.copyWithin(currentSlot * SLOT_HEADER_BYTES, slot * SLOT_HEADER_BYTES, (slot + 1) * SLOT_HEADER_BYTES);
  const bytes = new Uint8Array(file);
  const stored = sections.empireObjects.data.slice();
  for (let index = 0; index < OBJECT_CAPACITY; index += 1) {
    const at = OBJECTS_AT + index * FILE_OBJECT_BYTES;
    stored.set(bytes.subarray(at, at + FILE_OBJECT_BYTES), index * OBJECT_BYTES);
  }
  upgradeEmpireObjectFlags(new DataView(stored.buffer));
  const objects = decodeObjectSlots({ data: stored });

  const routeBytes = new Uint8Array(ROUTE_CAPACITY * ROUTE_BYTES);
  routeBytes.set(bytes.subarray(ROUTES_AT + slot * SLOT_ROUTE_BYTES).subarray(0, routeBytes.length));
  const view = new DataView(routeBytes.buffer);
  const routes = decodeRouteSlots({ data: routeBytes });
  clearRoute(routes[0]);
  routes.forEach((route, index) => {
    const base = index * ROUTE_BYTES;
    const points = index === 0 ? 0 : view.getUint8(base + ROUTE.pointCount);
    const damaged = view.getUint32(base + ROUTE_PATH, true) !== 0 || view.getInt32(base + ROUTE.pathCapacity, true) !== 0
      || points > POINT_CAPACITY || route.kind > EmpireRouteKind.Sea || route.step < 1 || route.step > LONGEST_STEP;
    if (damaged) {
      Object.assign(route, { step: DEFAULT_STEP, kind: EmpireRouteKind.Land, inUse: 0, firstObject: -1, lastObject: -1 });
      clearRoute(route);
    } else resampleRoute(route, objects);
  });
  return { objects, routes };
}
