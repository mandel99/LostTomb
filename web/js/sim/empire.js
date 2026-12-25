/**
 * Empire data of a saved game: the object table (cities, labels, ornaments, invasion points), the trade
 * routes with their rebuilt path samples, and the per-route trade limit and traded tables.
 * Sections come from parseSaveGame (js/assets/saveFile.js): empireObjects, empireRoutes, tradeLimits,
 * tradeAmounts, empireScrollX/Y and selectedEmpireObject. Field offsets are the saved record layout
 * (EmpireObjectRecord stores 98 bytes per object).
 */

/** Saved object record: its size and the number of object slots in the table. */
export const OBJECT_BYTES = 98;
export const OBJECT_CAPACITY = 200;
/** Saved route record: its size and the number of routes. */
export const ROUTE_BYTES = 324;
export const ROUTE_CAPACITY = 50;
/** One trade table (EmpireTradeAmounts): 36 int32 resource amounts, and the table count. */
export const TRADE_TABLE_BYTES = 144;
export const TRADE_TABLE_CAPACITY = 20;
export const RESOURCE_COUNT = 36;
/** Credit limit below which the native editor refuses a route payment (EditorRequestCityPayment). */
export const TREASURY_REFUSAL = -5000;
/** Route units (path samples times pixels per sample) a caravan covers in a month (EmpireRouteTravelMonths). */
const ROUTE_UNITS_PER_MONTH = 400;
/** Slots of sold and bought resource codes in an object record. */
const SOLD_SLOTS = 14;
const BOUGHT_SLOTS = 8;
/** Route points: each point is x, y (int16), segment and a reserved byte. */
export const POINT_BYTES = 6;
export const POINT_CAPACITY = 50;

/** Field offsets of an object record. */
export const OBJECT = Object.freeze({
  kind: 0, inUse: 1, animationFrame: 2, x: 4, y: 6, imageWidth: 8, imageHeight: 10,
  imageId: 12, imageOffset: 14, textAlign: 19, secondaryX: 20, secondaryY: 22,
  cityType: 24, nameId: 25, routeId: 26, isOpen: 27, costToOpen: 28,
  soldResources: 30, boughtResources: 52, invasionPathId: 60, invasionYears: 61,
});
/** Field offsets of a route record. */
export const ROUTE = Object.freeze({
  step: 0, pathBuffer: 4, points: 8, pathLength: 308, pathCapacity: 312, firstObject: 316,
  lastObject: 318, kind: 320, pointCount: 321, inUse: 322,
});

/** Object kinds (EmpireObjectKind). */
export const EmpireObjectKind = Object.freeze({ Ornament: 0, City: 1, Label: 2, InvasionPoint: 3 });
/** City types that trade (the trade panel opens for these only). */
export const EmpireCityType = Object.freeze({
  Ours: 0, PharaohTrade: 1, Pharaoh: 2, EgyptianTrade: 3, Egyptian: 4, ForeignTrade: 5, Foreign: 6,
});
/** Route kinds (EmpireRouteKind): a land route or a sea route. */
export const EmpireRouteKind = Object.freeze({ Land: 1, Sea: 2 });

/** City types whose trade panel opens (the trade code accepts these three types only). */
const TRADE_CITY_TYPES = Object.freeze([EmpireCityType.PharaohTrade, EmpireCityType.EgyptianTrade, EmpireCityType.ForeignTrade]);
/** Milestone weights of the three RA values (NativePlayerMilestoneCode). */
const MILESTONE_FIRST = 1;
const MILESTONE_SECOND = 2;
const MILESTONE_THIRD = 1;

/**
 * True for the city types that open the trade panel (trade routes exist only for trading cities).
 * @param {number} cityType city type code
 * @returns {boolean} whether the city trades
 */
export function isTradingCity(cityType) {
  return TRADE_CITY_TYPES.includes(cityType);
}

/**
 * Decodes one record of the object table.
 * @param {DataView} view view of the section data of empireObjects
 * @param {number} index native object index
 * @returns {object} the object record
 */
function decodeEmpireObject(view, index) {
  const base = index * OBJECT_BYTES;
  return {
    index,
    kind: view.getUint8(base + OBJECT.kind),
    animationFrame: view.getUint8(base + OBJECT.animationFrame),
    x: view.getInt16(base + OBJECT.x, true),
    y: view.getInt16(base + OBJECT.y, true),
    imageWidth: view.getInt16(base + OBJECT.imageWidth, true),
    imageHeight: view.getInt16(base + OBJECT.imageHeight, true),
    imageId: view.getUint16(base + OBJECT.imageId, true),
    imageOffset: view.getUint16(base + OBJECT.imageOffset, true),
    inUse: view.getUint8(base + OBJECT.inUse),
    textAlign: view.getUint8(base + OBJECT.textAlign),
    cityType: view.getUint8(base + OBJECT.cityType),
    nameId: view.getUint8(base + OBJECT.nameId),
    routeId: view.getUint8(base + OBJECT.routeId),
    isOpen: view.getUint8(base + OBJECT.isOpen) !== 0,
    // The object's own flag stays as loaded; the live flag is the city record's (linkCityRecords).
    scenarioIsOpen: view.getUint8(base + OBJECT.isOpen),
    costToOpen: view.getInt16(base + OBJECT.costToOpen, true),
    sold: Array.from({ length: SOLD_SLOTS }, (_, i) => view.getUint8(base + OBJECT.soldResources + i)).filter(Boolean),
    bought: Array.from({ length: BOUGHT_SLOTS }, (_, i) => view.getUint8(base + OBJECT.boughtResources + i)).filter(Boolean),
    invasionPathId: view.getUint8(base + OBJECT.invasionPathId),
    invasionYears: view.getUint8(base + OBJECT.invasionYears),
  };
}

/**
 * Number of leading records of the object table that are in use: the table of the map loop ends at the first unused one.
 * @param {DataView} view view of the section data of empireObjects
 * @param {number} count records the data holds
 * @returns {number} index of the first unused record, or the count
 */
function listedObjectCount(view, count) {
  let index = 0;
  while (index < count && view.getUint8(index * OBJECT_BYTES + OBJECT.inUse) !== 0) index += 1;
  return index;
}

/**
 * Decodes the object table. Like the native map loop, the table ends at the first unused record.
 * @param {Uint8Array} data section data of empireObjects
 * @returns {Array<object>} object records; the array index is the native object index
 */
export function decodeEmpireObjects(data) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.min(OBJECT_CAPACITY, Math.floor(data.byteLength / OBJECT_BYTES));
  const listed = listedObjectCount(view, count);
  return Array.from({ length: listed }, (_, index) => decodeEmpireObject(view, index));
}

/**
 * Decodes the records behind the first unused record that are marked in use. The map loop never reaches them, but the
 * steps of a load and of a save that walk the whole table (the picture refresh, the search of the cities at the ends of a
 * route) read and change them as any other record. Such records are left-over memory of the program that wrote the file.
 * @param {Uint8Array} data section data of empireObjects
 * @returns {Array<object>} object records in table order, each with its native object index
 */
export function decodeStrayEmpireObjects(data) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.min(OBJECT_CAPACITY, Math.floor(data.byteLength / OBJECT_BYTES));
  const stray = [];
  for (let index = listedObjectCount(view, count) + 1; index < count; index += 1) {
    if (view.getUint8(index * OBJECT_BYTES + OBJECT.inUse) !== 0) stray.push(decodeEmpireObject(view, index));
  }
  return stray;
}

/**
 * Rebuilds the path samples of a route from its points and step, as the native SavedRouteRebuild does:
 * samples every `step` pixels along each segment, its end included, truncated toward zero. The length and the
 * direction are single precision.
 * @param {{step: number, points: Array<{x: number, y: number}>}} route route with its points
 * @returns {Array<{x: number, y: number, segment: number}>} path samples
 */
export function rebuildRoutePath(route) {
  const samples = [];
  for (let i = 1; i < route.points.length; i += 1) appendSegmentSamples(samples, route, i);
  return samples;
}

/**
 * Appends the samples of one route segment, from the point before `pointIndex` to that point (one pass of the segment
 * loop of SavedRouteRebuild).
 * @param {Array<{x: number, y: number, segment: number}>} samples path samples, appended to
 * @param {{step: number, points: Array<{x: number, y: number}>}} route route with its points
 * @param {number} pointIndex index of the point the segment ends at (1 or more)
 * @returns {void}
 */
export function appendSegmentSamples(samples, route, pointIndex) {
  const from = route.points[pointIndex - 1];
  const to = route.points[pointIndex];
  const dx = to.x - from.x;
  const dy = to.y - from.y;
  const length = Math.fround(Math.sqrt(dx * dx + dy * dy));
  if (length === 0 || route.step === 0) return;
  const ratioX = Math.fround(dx / length);
  const ratioY = Math.fround(dy / length);
  for (let distance = 0; distance <= length; distance += route.step) {
    samples.push({
      x: Math.trunc(from.x + ratioX * distance),
      y: Math.trunc(from.y + ratioY * distance),
      segment: pointIndex - 1,
    });
  }
}

/**
 * Decodes the route table. A route with fewer than two points is not in use (the native map clears it).
 * @param {Uint8Array} data section data of empireRoutes
 * @returns {Array<object>} routes indexed by route id, each with its points and rebuilt `path`
 */
export function decodeEmpireRoutes(data) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.min(ROUTE_CAPACITY, Math.floor(data.byteLength / ROUTE_BYTES));
  return Array.from({ length: count }, (_, index) => {
    const base = index * ROUTE_BYTES;
    const pointCount = Math.min(POINT_CAPACITY, view.getUint8(base + ROUTE.pointCount));
    const points = Array.from({ length: pointCount }, (__, p) => {
      const at = base + ROUTE.points + p * POINT_BYTES;
      return { x: view.getInt16(at, true), y: view.getInt16(at + 2, true) };
    });
    const route = {
      index,
      step: view.getUint8(base + ROUTE.step),
      kind: view.getUint8(base + ROUTE.kind),
      pointCount,
      points,
      pathLength: view.getInt32(base + ROUTE.pathLength, true),
      // The cells the saved-game read tests before it samples a route again (empireLoad.js): the stored point count and the
      // sample buffer cells, which a written file holds empty.
      storedPointCount: view.getUint8(base + ROUTE.pointCount),
      pathBuffer: view.getUint32(base + ROUTE.pathBuffer, true),
      pathCapacity: view.getInt32(base + ROUTE.pathCapacity, true),
      firstObject: view.getInt16(base + ROUTE.firstObject, true),
      lastObject: view.getInt16(base + ROUTE.lastObject, true),
      inUse: view.getUint8(base + ROUTE.inUse) !== 0 && pointCount >= 2,
      path: [],
    };
    route.path = route.inUse ? rebuildRoutePath(route) : [];
    return route;
  });
}

/**
 * Decodes a table of trade rows (tradeLimits or tradeAmounts): one row per route, 36 resource amounts each.
 * @param {Uint8Array} data section data
 * @returns {Array<number[]>} rows of resource amounts, indexed by resource code
 */
export function decodeTradeTable(data) {
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  const count = Math.min(TRADE_TABLE_CAPACITY, Math.floor(data.byteLength / TRADE_TABLE_BYTES));
  return Array.from({ length: count }, (_, row) =>
    Array.from({ length: RESOURCE_COUNT }, (__, r) => view.getInt32(row * TRADE_TABLE_BYTES + r * 4, true)));
}

/**
 * Applies the RA trade milestones to a trade quota (GodsRaAdjustValue). The three milestone values
 * (bonus, penalty, minor penalty in months) select one of the adjustment tables.
 * @param {number} value quota before the adjustment
 * @param {number} bonus first RA value (positive gives a bonus)
 * @param {number} penalty second RA value (positive gives a penalty)
 * @param {number} minorPenalty third RA value (positive gives a minor penalty)
 * @returns {number} the adjusted quota
 */
export function adjustTradeQuota(value, bonus, penalty, minorPenalty) {
  if (value === 0) return 0;
  const milestone = (bonus > 0 ? MILESTONE_FIRST : 0) - (penalty > 0 ? MILESTONE_SECOND : 0)
    - (minorPenalty > 0 ? MILESTONE_THIRD : 0);
  if (milestone === MILESTONE_FIRST) {
    if (value === 25) return 40;
    if (value === 15) return 25;
    return value < 15 ? 15 : value;
  }
  if (milestone === -MILESTONE_FIRST) {
    if (value === 40) return 25;
    if (value === 25) return 15;
    if (value === 15) return 0;
    return value;
  }
  if (milestone >= 0) return value;
  if (value === 40) return 15;
  if (value === 25 || value === 15) return 0;
  return value;
}

/**
 * The first city object that uses a route (EmpireCityIsTradeRouteOpen reads the city records).
 * @param {Array<object>} objects decoded objects
 * @param {number} routeId route id
 * @returns {object|null} the city object or null
 */
export function routeCity(objects, routeId) {
  return objects.find((o) => o.kind === EmpireObjectKind.City && o.routeId === routeId) ?? null;
}

/**
 * Whether a route is open: its city is open (EmpireCityIsTradeRouteOpen).
 * @param {Array<object>} objects decoded objects
 * @param {number} routeId route id
 * @returns {boolean} true when open
 */
export function routeIsOpen(objects, routeId) {
  return routeCity(objects, routeId)?.isOpen ?? false;
}

/**
 * Whether a city can trade a resource: it has a limit above zero after the RA adjustment
 * (EmpireCityHasTradeLimit).
 * @param {{routeId: number}} city city object
 * @param {Array<number[]>} limits trade limit rows
 * @param {number} resource resource code
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {boolean} true when the city has a limit for the resource
 */
export function hasTradeLimit(city, limits, resource, ra) {
  return adjustedLimit(city, limits, resource, ra) > 0;
}

/**
 * The trade limit of a city's route for a resource after the RA adjustment (AdjustedLimit).
 * @param {{routeId: number}} city city object
 * @param {Array<number[]>} limits trade limit rows
 * @param {number} resource resource code
 * @param {{bonus: number, penalty: number, minorPenalty: number}} ra RA trade values
 * @returns {number} the adjusted limit, or 0 when the route has no row
 */
export function adjustedLimit(city, limits, resource, ra) {
  const row = limits[city.routeId];
  if (!row) return 0;
  return adjustTradeQuota(row[resource] ?? 0, ra.bonus, ra.penalty, ra.minorPenalty);
}

/**
 * Trade-limit values of the RA gods from a city state: the three months values, zero when absent.
 * @param {object} state city state (may hold `city.raTradeBonusMonths` and the penalties)
 * @returns {{bonus: number, penalty: number, minorPenalty: number}} the RA trade values
 */
export function raTradeValues(state) {
  const city = state?.city ?? {};
  return {
    bonus: city.raTradeBonusMonths ?? 0,
    penalty: city.raTradePenaltyMonths ?? 0,
    minorPenalty: city.raTradeMinorPenaltyMonths ?? 0,
  };
}

/** Bytes of one empire city record (EmpireCityRecord) and the count of records in the saved section (EmpireCityCount). */
export const CITY_RECORD_BYTES = 106;
export const CITY_RECORD_COUNT = 61;
/** Field offsets of an empire city record. */
export const CITY_FIELD = Object.freeze({
  inUse: 0, kind: 2, nameId: 3, routeId: 4, isOpen: 5, buys: 6, sells: 42, traderEntryDelay: 82, traderBlocked: 84, mapObject: 86,
  isSeaTrade: 88, traderWalkers: 90,
});
/** Trader walker slots of an empire city record. */
export const CITY_TRADER_SLOTS = 8;

/**
 * Decodes the empire city records of the saved section (EmpireCityRecord: in use, kind, name id, route id, open flag, the
 * bought and sold flags by resource, the trader entry delay, the trader block, the trader walkers and the map object).
 * @param {Uint8Array} data section bytes
 * @returns {Array<{inUse: number, kind: number, nameId: number, routeId: number, isOpen: number, buys: number[], sells: number[],
 *   traderEntryDelay: number, traderBlocked: number, mapObject: number, isSeaTrade: number, traderWalkers: number[]}>}
 *   the city records, the trailing partial one dropped
 */
export function decodeEmpireCities(data) {
  const cities = [];
  const count = Math.min(CITY_RECORD_COUNT, Math.floor(data.byteLength / CITY_RECORD_BYTES));
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  for (let i = 0; i < count; i += 1) {
    const at = i * CITY_RECORD_BYTES;
    cities.push({
      inUse: data[at + CITY_FIELD.inUse], kind: data[at + CITY_FIELD.kind], nameId: data[at + CITY_FIELD.nameId], routeId: data[at + CITY_FIELD.routeId], isOpen: data[at + CITY_FIELD.isOpen],
      mapObject: view.getInt16(at + CITY_FIELD.mapObject, true),
      buys: Array.from(data.subarray(at + CITY_FIELD.buys, at + CITY_FIELD.buys + RESOURCE_COUNT)),
      sells: Array.from(data.subarray(at + CITY_FIELD.sells, at + CITY_FIELD.sells + RESOURCE_COUNT)),
      traderEntryDelay: view.getInt16(at + CITY_FIELD.traderEntryDelay, true),
      traderBlocked: view.getInt16(at + CITY_FIELD.traderBlocked, true),
      isSeaTrade: data[at + CITY_FIELD.isSeaTrade],
      traderWalkers: Array.from({ length: CITY_TRADER_SLOTS }, (_, slot) => view.getInt16(at + CITY_FIELD.traderWalkers + slot * 2, true)),
    });
  }
  return cities;
}

/**
 * Links the city objects to their city records: the first used record of an object (WorldMapGetCityForObject) gives its
 * open flag, which is the one the original reads and opens (EmpireCityRecord isOpen).
 * @param {Array<object>} objects decoded objects, updated in place (isOpen, cityId)
 * @param {Array<{inUse: number, isOpen: number, mapObject: number}>} cities decoded city records
 * @returns {void}
 */
export function linkCityRecords(objects, cities) {
  for (const object of objects) {
    if (object.kind !== EmpireObjectKind.City) continue;
    const id = cities.findIndex((city) => city.inUse !== 0 && city.mapObject === object.index);
    if (id < 0) continue;
    object.cityId = id;
    object.isOpen = cities[id].isOpen !== 0;
  }
}

/**
 * Opens or closes the route of a city, on its object and on its city record.
 * @param {{cities?: Array<{isOpen: number}>}|null|undefined} empire empire data (readEmpire)
 * @param {{isOpen: boolean, cityId?: number}} city city object
 * @param {boolean} open the new state
 * @returns {void}
 */
export function setCityOpen(empire, city, open) {
  city.isOpen = open;
  const record = empire?.cities?.[city.cityId];
  if (record) record.isOpen = open ? 1 : 0;
}

/**
 * The city object of an empire city id (EmpireCityRecord mapObject). Walkers, events and messages name a city by its
 * record id, which differs from its object index; without city records the id is taken as the object index.
 * @param {{objects?: object[], cities?: object[]}|null|undefined} empire empire data (readEmpire)
 * @param {number} cityId empire city id (0 for none)
 * @returns {object|null} the city object, or null
 */
export function cityObject(empire, cityId) {
  if (!cityId) return null;
  const record = empire?.cities?.[cityId];
  if (empire?.cities?.length && !record) return null;
  return empire?.objects?.[record?.mapObject ?? cityId] ?? null;
}

/**
 * Whether a city sells a resource (native EmpireCityRecord sells): the flag of the city's record. The scenario start and
 * a status change of the city set the flags from the object's sold list for our city and the trading city types and
 * clear them for the other types, so a city that lost its route sells nothing although its object still lists the
 * goods. Data without city records reads the object's list.
 * @param {{cities?: Array<{sells?: number[]}>}|null|undefined} empire empire data (readEmpire)
 * @param {{cityId?: number, sold?: number[]}|null|undefined} city city object
 * @param {number} resource resource code
 * @returns {boolean} true when the city sells the resource
 */
export function citySells(empire, city, resource) {
  const flags = empire?.cities?.[city?.cityId]?.sells;
  return flags ? (flags[resource] ?? 0) !== 0 : (city?.sold ?? []).includes(resource);
}

/**
 * Whether a city buys a resource (native EmpireCityRecord buys): the flag of the city's record, kept like the sells
 * flag (citySells). Data without city records reads the object's list.
 * @param {{cities?: Array<{buys?: number[]}>}|null|undefined} empire empire data (readEmpire)
 * @param {{cityId?: number, bought?: number[]}|null|undefined} city city object
 * @param {number} resource resource code
 * @returns {boolean} true when the city buys the resource
 */
export function cityBuys(empire, city, resource) {
  const flags = empire?.cities?.[city?.cityId]?.buys;
  return flags ? (flags[resource] ?? 0) !== 0 : (city?.bought ?? []).includes(resource);
}

/**
 * The owner of the trade route of a ship's city (native cities[city].routeId). City 0 stands for a ship that has left: the
 * original reads the first city record for it like any other.
 * @param {{objects?: object[], cities?: object[]}|undefined} empire empire data
 * @param {number} cityId empire city id, or 0
 * @returns {{routeId: number}|null} city object or record with the route, or null without empire data
 */
export function shipTradeCity(empire, cityId) {
  if (cityId !== 0 || !empire) return cityObject(empire, cityId);
  return empire.cities?.[0] ?? { routeId: 0 };
}

/**
 * The empire city id of a city object: its record id, or its object index without city records.
 * @param {{index: number, cityId?: number}} city city object
 * @returns {number} the city id
 */
export function cityIdOf(city) {
  return city.cityId ?? city.index;
}

/**
 * The record that keeps the trader state of a city (traderEntryDelay, traderBlocked, traderWalkers): the empire city record,
 * or the object itself without city records.
 * @param {{objects?: object[], cities?: object[]}|null|undefined} empire empire data (readEmpire)
 * @param {number} cityId empire city id
 * @returns {object|null} the record, or null when there is none
 */
export function cityTraderRecord(empire, cityId) {
  return empire?.cities?.[cityId] ?? cityObject(empire, cityId);
}

/**
 * The cities the native loops over city ids 1 to 60 visit, in id order: the used records with their objects.
 * @param {{objects?: object[], cities?: object[]}|null|undefined} empire empire data (readEmpire)
 * @returns {Array<{id: number, city: object}>} city ids and city objects
 */
export function empireCityList(empire) {
  const list = [];
  const records = empire?.cities ?? [];
  const end = records.length ? Math.min(CITY_RECORD_COUNT, records.length) : Math.min(CITY_RECORD_COUNT, empire?.objects?.length ?? 0);
  for (let id = 1; id < end; id += 1) {
    if (records.length && !records[id].inUse) continue;
    const city = cityObject(empire, id);
    if (city && (city.kind ?? EmpireObjectKind.City) === EmpireObjectKind.City) list.push({ id, city });
  }
  return list;
}

/**
 * Rewrites the kind and the trade flags of a city record from its object after its type changed (SetCityType).
 * @param {{cities?: object[]}|null|undefined} empire empire data (readEmpire)
 * @param {{cityType: number, cityId?: number, sold?: number[], bought?: number[]}} city city object
 * @returns {void}
 */
export function refreshCityTradeFlags(empire, city) {
  const record = empire?.cities?.[city.cityId];
  if (!record?.sells || !record.buys) return;
  const trades = city.cityType === EmpireCityType.Ours || isTradingCity(city.cityType);
  record.kind = city.cityType;
  for (let resource = 1; resource < RESOURCE_COUNT; resource += 1) {
    record.sells[resource] = trades && city.sold.includes(resource) ? 1 : 0;
    record.buys[resource] = trades && city.bought.includes(resource) ? 1 : 0;
  }
}

/**
 * Travel months of a route (EmpireRouteTravelMonths): its path length times its step, divided by the units per month,
 * at least 1.
 * @param {{pathLength: number, step: number}} route empire route
 * @returns {number} travel months, at least 1
 */
export function routeTravelMonths(route) {
  const months = Math.trunc(((route.pathLength * route.step) | 0) / ROUTE_UNITS_PER_MONTH);
  return months < 1 ? 1 : months;
}

/**
 * The first used route that joins a city to our first city (EmpireRouteFindForCity). Routes with fewer than two points
 * that the scan passes lose their use.
 * @param {{objects?: object[], routes?: object[], cities?: object[]}|null|undefined} empire empire data (readEmpire)
 * @param {number} cityId city slot
 * @returns {{index: number, oursFirst: boolean}} the route index, or -1, and whether it starts at our city
 */
export function routeFindForCity(empire, cityId) {
  const none = { index: -1, oursFirst: false };
  const ours = (empire?.objects ?? []).find((o) => o.inUse !== 0 && o.kind === EmpireObjectKind.City && o.cityType === EmpireCityType.Ours);
  if (ours === undefined) return none;
  const theirs = empire.cities?.[cityId]?.mapObject ?? 0;
  const routes = empire.routes ?? [];
  for (let index = 0; index < ROUTE_CAPACITY && index < routes.length; index += 1) {
    const route = routes[index];
    if (route.pointCount < 2) route.inUse = false;
    if (route.inUse && (route.firstObject === theirs || route.lastObject === theirs) &&
        (route.firstObject === ours.index || route.lastObject === ours.index)) {
      return { index, oursFirst: route.firstObject === ours.index };
    }
  }
  return none;
}

/**
 * Reads the empire data from a parsed save. Missing sections give empty tables.
 * `scroll` is the saved map offset and `selected` the selected object's index (-1 when none);
 * the saved selection is 1-based, as the native window reads it.
 * @param {{sections: object}} parsed parsed save (parseSaveGame result)
 * @returns {{objects: object[], strayObjects: object[], routes: object[], cities: object[], limits: number[][],
 *   traded: number[][], scroll: {x: number, y: number}, selected: number}} empire data; strayObjects are the records in use
 *   behind the first unused one (decodeStrayEmpireObjects)
 */
export function readEmpire(parsed) {
  const sections = parsed?.sections ?? {};
  const objects = sections.empireObjects ? decodeEmpireObjects(sections.empireObjects.data) : [];
  const picked = sectionInt32(sections, "selectedEmpireObject") - 1;
  const cities = sections.empireCities ? decodeEmpireCities(sections.empireCities.data) : [];
  linkCityRecords(objects, cities);
  return {
    objects,
    strayObjects: sections.empireObjects ? decodeStrayEmpireObjects(sections.empireObjects.data) : [],
    routes: sections.empireRoutes ? decodeEmpireRoutes(sections.empireRoutes.data) : [],
    cities,
    limits: sections.tradeLimits ? decodeTradeTable(sections.tradeLimits.data) : [],
    traded: sections.tradeAmounts ? decodeTradeTable(sections.tradeAmounts.data) : [],
    scroll: { x: sectionInt32(sections, "empireScrollX"), y: sectionInt32(sections, "empireScrollY") },
    selected: objects[picked] ? picked : -1,
  };
}

/**
 * Reads the first little-endian int32 of a one-value section.
 * @param {object} sections parsed sections
 * @param {string} name section name
 * @returns {number} the stored value, or 0 when the section is missing
 */
function sectionInt32(sections, name) {
  const section = sections[name];
  if (!section || section.data.byteLength < 4) return 0;
  return new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength).getInt32(0, true);
}

/** Popup messages of the open route button (EditorRequestCityPayment): the refusal, and the land and sea questions. */
export const RoutePopup = Object.freeze({ refused: 119, land: 2, sea: 4 });

/**
 * Popup the open route button shows (EditorRequestCityPayment): at or below the refusal limit the treasury refuses
 * with an acknowledged message, else the land or sea question of the city's route asks to pay.
 * @param {{city: {treasury: number}}} state city state
 * @param {object} city decoded city object
 * @param {Array<{kind: number}>} routes decoded routes by id
 * @returns {{popup: number, ask: boolean}} the popup message and whether it asks
 */
export function tradeRoutePopup(state, city, routes) {
  if (state.city.treasury <= TREASURY_REFUSAL) return { popup: RoutePopup.refused, ask: false };
  return { popup: routes[city.routeId]?.kind === EmpireRouteKind.Land ? RoutePopup.land : RoutePopup.sea, ask: true };
}

/**
 * Opens the trade route of a trading city once its question was accepted (EditorConfirmCityPayment): its cost is paid
 * as construction spending (FinanceProcessConstruction: the treasury and this year's construction) and the city is
 * marked open. Nothing changes for a city that is not a closed trading city.
 * @param {{city: {treasury: number, constructionCurrentYear?: number}, onEvent?: Function}} state city state
 * @param {object|undefined} city decoded city object
 * @returns {boolean} true when the route was opened
 */
export function openTradeRoute(state, city) {
  if (!state?.city || !city || city.kind !== EmpireObjectKind.City || city.isOpen) return false;
  if (!isTradingCity(city.cityType)) return false;
  state.city.treasury = (state.city.treasury - city.costToOpen) | 0;
  state.city.constructionCurrentYear = ((state.city.constructionCurrentYear ?? 0) + city.costToOpen) >>> 0;
  setCityOpen(state.empire, city, true);
  state.onEvent?.("treasuryChanged", { treasury: state.city.treasury });
  return true;
}
