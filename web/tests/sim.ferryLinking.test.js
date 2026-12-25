// Tests for the ferry landing linking (js/sim/ferry.js, js/sim/ferryLanding.js): the shore rule, the water tile of a
// landing, the linked pair with its crossing road, the boat spawn, the passengers and the boat images.
import { releaseBuildingLinks } from "../js/sim/buildingLinks.js";
import { test } from "node:test";
import assert from "node:assert/strict";
import {
  linkFerryLanding, ferryRouteIsValid, spawnFerryBoat, boardFerryPassengers, unloadFerryPassengers,
  ferryPassengerCount, enqueueFerryPassenger, FERRY_BOAT_TYPE, FerryAction, PassengerAction, FerryLink,
  ferryLandingArrival, FerryArrival, findFerryOnRoute, ferryQueueSize, FERRY_QUEUE_CAPACITY,
  ferryRadiusCovers, ferryLandingPreview, ferryLandingAt, LANDING_OFF_MAP, createFerryBoatUpdate, createFerryHooks,
  updateFerryLinks,
} from "../js/sim/ferry.js";
import "../js/sim/shipRouting.js";
import { routeCellsTo } from "../js/sim/walkers.js";
import { waterTileNextTo, roadAccessTile } from "../js/sim/ferryLanding.js";
import { ferryBoatImage, FERRY_IMAGE_GROUPS } from "../js/sim/walkerImages.js";
import { checkPlacement, TERRAIN_WATER, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { BuildingState, WalkerState } from "../js/sim/cityState.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { buildFloodDepth, ROUTE_BLOCKED } from "../js/sim/floodDepth.js";

const LANDING_SIZE = 2;

/**
 * Builds grids with the given flags on a set of tiles.
 * @param {Array<[number, number, number]>} tiles [x, y, flags] entries
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array}} grids
 */
function makeGrids(tiles) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (const [x, y, flags] of tiles) terrain[gridIndex(x, y)] = flags;
  return { terrain, buildingIds: new Uint16Array(MAP_SIDE * MAP_SIDE) };
}

/**
 * Builds a rectangle of tiles with the given flags.
 * @param {number} x0 left column
 * @param {number} y0 top row
 * @param {number} x1 right column
 * @param {number} y1 bottom row
 * @param {number} flags terrain flags of each tile
 * @returns {Array<[number, number, number]>} tile entries
 */
function rect(x0, y0, x1, y1, flags) {
  const tiles = [];
  for (let y = y0; y <= y1; y += 1) for (let x = x0; x <= x1; x += 1) tiles.push([x, y, flags]);
  return tiles;
}

/**
 * Builds a city-like state for the ferry tests.
 * @param {{terrain: Uint32Array}} grids grids of the state
 * @returns {Object} state with buildings, walkers, ferry tables and a laborer model
 */
function makeState(grids) {
  return {
    grids,
    buildings: Array.from({ length: 10 }, () => ({ state: BuildingState.Unused })),
    walkers: Array.from({ length: 40 }, () => ({ state: WalkerState.Unused })),
    ferryLink: { ferryState: FerryLink.none, firstFerry: 0 },
    ferryQueues: Array.from({ length: 50 }, () => ({ buildingId: 0, passengers: [] })),
    ferryPaths: [],
    laborConfig: { laborersOf: () => 10 },
  };
}

/**
 * Places a landing record in the state.
 * @param {Object} state city state
 * @param {number} id building id
 * @param {number} x footprint column
 * @param {number} y footprint row
 * @returns {void}
 */
function placeLanding(state, id, x, y) {
  state.buildings[id] = {
    state: BuildingState.InUse, buildingType: BuildingType.FerryLanding, x, y, size: LANDING_SIZE,
    numWorkers: 10, player: 0, walkerId: 0, linkedFerryBuildingId: 0, ferryQueueId: 0, walkerSpawnDelay: 0,
  };
}

/**
 * A lake from column 2 to 30 and rows 2 to 18, with a road tile west of each landing, at (9, 10) and (19, 10). The lake
 * is wide enough for a crossing: the search keeps two tiles of water between the boat and anything that is not water.
 * @returns {{terrain: Uint32Array, buildingIds: Uint16Array}} grids
 */
function lakeGrids() {
  return makeGrids([...rect(2, 2, 30, 18, TERRAIN_WATER), [9, 10, TERRAIN_ROAD], [19, 10, TERRAIN_ROAD]]);
}

test("the landing rule takes a water search that costs nothing", () => {
  const grids = makeGrids([]);
  assert.equal(checkPlacement(grids, null, BuildingType.FerryLanding, 5, 10, null, 0, 0).ok, true);
  assert.equal(checkPlacement(grids, null, BuildingType.FerryLanding, 5, 10, null, 0, 999).ok, false);
});

test("the water tile of a landing is the first ring tile with eight water neighbours", () => {
  const grids = lakeGrids();
  assert.deepEqual(waterTileNextTo(grids, 10, 10, LANDING_SIZE), { x: 11, y: 9 });
  const single = makeGrids([[10, 9, TERRAIN_WATER]]);
  assert.equal(waterTileNextTo(single, 10, 10, LANDING_SIZE), null);
});

test("the road access of a landing skips the water tiles and takes the road tile", () => {
  const access = roadAccessTile(lakeGrids(), null, 10, 10, LANDING_SIZE);
  assert.deepEqual(access, { x: 9, y: 10 });
});

test("two landings link into a pair, mark the crossing road and return the link to none", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  assert.deepEqual(linkFerryLanding(state, 1), { linked: false });
  assert.equal(state.ferryLink.ferryState, FerryLink.firstPlaced);
  assert.equal(state.buildings[1].ferryQueueId > 0, true);

  placeLanding(state, 2, 20, 10);
  assert.deepEqual(linkFerryLanding(state, 2), { linked: true });
  assert.equal(state.buildings[1].linkedFerryBuildingId, 2);
  assert.equal(state.buildings[2].linkedFerryBuildingId, 1);
  assert.equal(state.ferryLink.ferryState, FerryLink.none);
  assert.equal(grids.terrain[gridIndex(11, 9)] & TERRAIN_ROAD, 0, "the link alone lays no crossing");
  // The citizen routing rebuild that ends a commit lays the crossing in its link pass, from the landing with the lower id.
  updateFerryLinks(state, grids);
  // The crossing runs from the water tile of the first landing (11, 9) to that of the second (21, 9). The water beside
  // the road tile at (19, 10) is closed and the tiles next to closed water are refused, so the search leaves row 9 and
  // passes along row 7; the trace from the far end takes, among equal steps, the left one before down, right and up, so
  // it stays on row 7 until the column of the first landing.
  const crossing = [[11, 9], [11, 8], [11, 7], [15, 7], [20, 7], [20, 8], [21, 8], [21, 9]];
  for (const [x, y] of crossing) assert.notEqual(grids.terrain[gridIndex(x, y)] & TERRAIN_ROAD, 0, `road at ${x}, ${y}`);
  for (const [x, y] of [[15, 9], [17, 9], [16, 8], [21, 7], [10, 7]]) assert.equal(grids.terrain[gridIndex(x, y)] & TERRAIN_ROAD, 0, `no road at ${x}, ${y}`);
});

test("a lake too narrow to keep the boat clear of its shores gets no crossing", () => {
  const grids = makeGrids([...rect(6, 6, 24, 12, TERRAIN_WATER), [9, 10, TERRAIN_ROAD], [19, 10, TERRAIN_ROAD]]);
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  assert.equal(grids.terrain[gridIndex(11, 9)] & TERRAIN_ROAD, 0);
  assert.equal(grids.terrain[gridIndex(21, 9)] & TERRAIN_ROAD, 0);
});

test("the crossing search reads the stored water grid: a tile it closes is not sailed", () => {
  const grids = makeGrids(rect(2, 2, 40, 18, TERRAIN_WATER));
  const state = makeState(grids);
  state.mapWidth = MAP_SIDE;
  state.mapHeight = MAP_SIDE;
  buildFloodDepth(state);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  // The straight way along row 9 is closed in the stored grid alone; the terrain still shows open water there.
  grids.floodDepth[gridIndex(15, 9)] = ROUTE_BLOCKED;
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  // The tiles around the closed one are refused, so the way leaves row 9. The ways above and below are as long; the
  // trace from the far end takes the step down before the step up, which leads it along row 11.
  const crossing = [[10, 9], [10, 10], [10, 11], [13, 11], [17, 11], [17, 10], [17, 9], [19, 9], [20, 9]];
  for (const [x, y] of crossing) assert.notEqual(grids.terrain[gridIndex(x, y)] & TERRAIN_ROAD, 0, `road at ${x}, ${y}`);
  for (let x = 11; x <= 16; x += 1) assert.equal(grids.terrain[gridIndex(x, 9)] & TERRAIN_ROAD, 0, `no road at ${x}, 9`);
  assert.equal(grids.terrain[gridIndex(13, 7)] & TERRAIN_ROAD, 0);
});

test("a city whose map starts inside the grid marks its crossing at the shifted tiles", () => {
  const origin = gridIndex(30, 40);
  const grids = makeGrids(rect(36, 46, 54, 52, TERRAIN_WATER));
  grids.mapOrigin = origin;
  const state = makeState(grids);
  state.mapOrigin = origin;
  state.gridStart = origin;
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  assert.notEqual(grids.terrain[gridIndex(41, 49)] & TERRAIN_ROAD, 0);
  assert.notEqual(grids.terrain[gridIndex(45, 49)] & TERRAIN_ROAD, 0);
});

test("a second landing with no water path to the first is refused", () => {
  const grids = makeGrids([...rect(6, 6, 9, 12, TERRAIN_WATER), ...rect(20, 6, 24, 12, TERRAIN_WATER)]);
  const state = makeState(grids);
  placeLanding(state, 1, 8, 9);
  linkFerryLanding(state, 1);
  assert.equal(ferryRouteIsValid(grids, 22, 9, 8, 9, LANDING_SIZE, 0, 0, FerryLink.firstPlaced, 10, 0).valid, false);
});

test("a linked landing spawns a boat after its delay and the boat idles at the water", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  let boat = 0;
  for (let tick = 0; tick < 4 && boat === 0; tick += 1) boat = spawnFerryBoat(state, 1);
  assert.ok(boat > 0);
  const walker = state.walkers[boat];
  assert.equal(walker.type, FERRY_BOAT_TYPE);
  assert.equal(walker.actionState, FerryAction.idle);
  assert.equal(walker.buildingId, 1);
  assert.equal(state.buildings[1].walkerId, boat);
  assert.equal(spawnFerryBoat(state, 1), 0, "a second boat waits while the first one lives");
});

test("passengers board the boat from the queue and step off at the far landing", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  let boat = 0;
  for (let tick = 0; tick < 4 && boat === 0; tick += 1) boat = spawnFerryBoat(state, 1);
  state.walkers[5] = { state: WalkerState.Alive, actionState: PassengerAction.waitingForFerry, actionStateBeforeWait: 3 };
  state.walkers[6] = { state: WalkerState.Alive, actionState: PassengerAction.waitingForFerry, actionStateBeforeWait: 3 };
  enqueueFerryPassenger(state, state.buildings[1].ferryQueueId, 5);
  enqueueFerryPassenger(state, state.buildings[1].ferryQueueId, 6);
  boardFerryPassengers(state, boat, 1, 1);
  assert.equal(state.walkers[5].actionState, PassengerAction.onFerry);
  assert.equal(state.walkers[6].actionState, PassengerAction.waitingForFerry);
  assert.equal(ferryPassengerCount(state, boat), 1);
  unloadFerryPassengers(state, boat, 2);
  assert.equal(state.walkers[5].actionState, 3);
  assert.deepEqual([state.walkers[5].x, state.walkers[5].y], [19, 10]);
  assert.equal(ferryPassengerCount(state, boat), 0);
});

test("boat images follow the native sail, idle, sinking and wreck groups", () => {
  const idle = { direction: 0, previousDirection: 0, actionState: FerryAction.idle, animationFrame: 0, waitTicks: 0 };
  assert.deepEqual(ferryBoatImage(idle, 0, false), { group: FERRY_IMAGE_GROUPS.idle, offset: 0 });
  const sailing = { direction: 2, previousDirection: 0, actionState: FerryAction.toFarDock, animationFrame: 3, waitTicks: 0 };
  assert.deepEqual(ferryBoatImage(sailing, 0, false), { group: FERRY_IMAGE_GROUPS.sail, offset: 8 + 2 });
  const sinking = { direction: 0, previousDirection: 0, actionState: 4, animationFrame: 0, waitTicks: 0 };
  assert.deepEqual(ferryBoatImage(sinking, 0, false), { group: FERRY_IMAGE_GROUPS.sink, offset: 0 });
  const wreck = { direction: 0, previousDirection: 0, actionState: 4, animationFrame: 0, waitTicks: 40 };
  assert.deepEqual(ferryBoatImage(wreck, 0, false), { group: FERRY_IMAGE_GROUPS.wreck, offset: 7 });
});

test("a walker whose road route reaches the staffed linked landing joins the queue with the wait action", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  // The crossing ends at (21, 9), above the landing tile (21, 10).
  grids.buildingIds[gridIndex(21, 10)] = 2;
  state.walkers[5] = { state: WalkerState.Alive, actionState: 3, actionStateBeforeWait: 0 };
  const cells = routeCellsTo(grids, gridIndex(11, 9), gridIndex(21, 10));
  assert.notEqual(cells, null);
  assert.equal(cells[cells.length - 1], gridIndex(21, 10));
  assert.equal(findFerryOnRoute(state, cells, 1), 1);
  assert.equal(ferryLandingArrival(state, 5, 1, cells), FerryArrival.queued);
  assert.equal(state.walkers[5].actionState, PassengerAction.waitingForFerry);
  assert.equal(state.walkers[5].actionStateBeforeWait, 3);
  assert.equal(ferryQueueSize(state, state.buildings[1].ferryQueueId), 1);
  assert.equal(ferryLandingArrival(state, 5, 1, cells), FerryArrival.queued);
  assert.equal(ferryQueueSize(state, state.buildings[1].ferryQueueId), 1);
});

test("a walker whose route does not reach the linked landing keeps walking, and an unstaffed one is rerouted", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  grids.buildingIds[gridIndex(20, 10)] = 2;
  state.walkers[5] = { state: WalkerState.Alive, actionState: 3, actionStateBeforeWait: 0 };
  assert.equal(ferryLandingArrival(state, 5, 1, [gridIndex(11, 10)]), FerryArrival.onRoute);
  state.buildings[2].numWorkers = 0;
  assert.equal(ferryLandingArrival(state, 5, 1, [gridIndex(20, 10)]), FerryArrival.reroute);
  assert.equal(state.walkers[5].actionState, 3);
});

test("a full passenger queue turns the walker away", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  grids.buildingIds[gridIndex(20, 10)] = 2;
  const slot = state.buildings[1].ferryQueueId;
  for (let i = 0; i < FERRY_QUEUE_CAPACITY; i += 1) state.ferryQueues[slot].passengers.push(0);
  state.walkers[5] = { state: WalkerState.Alive, actionState: 3, actionStateBeforeWait: 0 };
  assert.equal(ferryLandingArrival(state, 5, 1, [gridIndex(20, 10)]), FerryArrival.turnedAway);
  assert.equal(state.walkers[5].actionState, 3);
});

test("removing a linked landing unlinks its partner and resumes the waiting passengers (BuildingReleaseLinks)", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  grids.buildingIds[gridIndex(10, 10)] = 1;
  state.walkers[5] = { state: WalkerState.Alive, actionState: 3, actionStateBeforeWait: 0 };
  // The passenger waits at the partner landing; the removed landing's own queue id is cleared first, as natively.
  ferryLandingArrival(state, 5, 2, [gridIndex(10, 10)]);
  state.city ??= {};
  releaseBuildingLinks(state, 1);
  assert.equal(state.buildings[2].linkedFerryBuildingId, -1);
  assert.equal(state.buildings[1].ferryQueueId, 0);
  assert.equal(state.walkers[5].actionState, 3);
  assert.equal(ferryQueueSize(state, state.buildings[2].ferryQueueId), 0);
});

test("the route cone reaches the tiles ahead of the view orientation within twice the radius", async () => {
  const { WalkerDirection } = await import("../js/sim/walkers.js");
  assert.equal(ferryRadiusCovers(10, 10, 10, 8, WalkerDirection.top, 1), true, "two tiles up at radius 1");
  assert.equal(ferryRadiusCovers(10, 10, 10, 7, WalkerDirection.top, 1), false, "beyond twice the radius");
  assert.equal(ferryRadiusCovers(10, 10, 12, 10, WalkerDirection.right, 1), true, "right turns the cone east");
  assert.equal(ferryRadiusCovers(10, 10, 12, 12, WalkerDirection.right, 1), true, "the cone widens with distance");
  assert.equal(ferryRadiusCovers(10, 10, 10, 12, WalkerDirection.right, 1), false, "no tile straight across the cone");
  assert.equal(ferryRadiusCovers(10, 10, 14, 10, WalkerDirection.right, 1), false, "no tile past the reach");
});

test("a landing waiting for its partner is the existing first landing of the preview", () => {
  const grids = makeGrids([]);
  const state = makeState(grids);
  state.mapWidth = MAP_SIDE;
  state.mapHeight = MAP_SIDE;
  placeLanding(state, 1, 10, 10);
  state.buildings[1].linkedFerryBuildingId = -1;
  placeLanding(state, 2, 20, 10);
  state.buildings[2].linkedFerryBuildingId = 3;
  for (const [id, x, y] of [[1, 10, 10], [2, 20, 10]]) {
    for (const [dx, dy] of [[0, 0], [1, 0], [0, 1], [1, 1]]) grids.buildingIds[gridIndex(x + dx, y + dy)] = id;
  }
  assert.equal(ferryLandingPreview(state, 30, 30, 5, 0), null, "no landing under the cursor leaves the flag");
  assert.equal(ferryLandingPreview(state, 20, 10, 5, 0), false, "a linked landing is refused");
  assert.equal(state.ferryLink.ferryState, FerryLink.none);
  assert.equal(ferryLandingPreview(state, 10, 10, 5, 0), true);
  assert.deepEqual(state.ferryLink, { ferryState: FerryLink.existingFirst, firstFerry: 1 });
  assert.equal(ferryLandingPreview(state, 10, 10, 5, 0), null, "a later stage leaves the flag");
});

test("a boat spawned while all 49 boat paths are in use gets path 0", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  state.ferryPaths = Array.from({ length: 50 }, (_, slot) => (slot === 0 ? null : { active: 1, children: [0, 0, 0, 0] }));
  let boat = 0;
  for (let tick = 0; tick < 4 && boat === 0; tick += 1) boat = spawnFerryBoat(state, 1);
  assert.ok(boat > 0);
  assert.equal(state.walkers[boat].formationId, 0);
  assert.equal(state.ferryPaths.length, 50);
});

test("the landing test past the map edge is true, and empty ground there refuses the link", () => {
  const state = Object.assign(makeState(makeGrids([])), { gridStart: 0, mapWidth: MAP_SIDE, mapHeight: MAP_SIDE });
  assert.equal(ferryLandingAt(state, 60, 60, 0), 0);
  assert.equal(ferryLandingAt(state, MAP_SIDE - 1, 60, 0), LANDING_OFF_MAP);
  assert.equal(ferryLandingPreview(state, 60, 60, 5, 0), null);
  assert.equal(ferryLandingPreview(state, MAP_SIDE - 1, 60, 5, 0), false);
  assert.equal(state.ferryLink.ferryState, FerryLink.none);
});

test("the boat sails to the far landing with the waiting passengers and comes back", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  let boat = 0;
  for (let tick = 0; tick < 4 && boat === 0; tick += 1) boat = spawnFerryBoat(state, 1);
  const walker = state.walkers[boat];
  walker.terrainUsage = 0;
  const home = [walker.x, walker.y];
  state.walkers[5] = { id: 5, state: WalkerState.Alive, actionState: PassengerAction.waitingForFerry, actionStateBeforeWait: 3 };
  enqueueFerryPassenger(state, state.buildings[1].ferryQueueId, 5);
  const update = createFerryBoatUpdate(createFerryHooks);
  let farthest = walker.x;
  for (let tick = 0; tick < 3000 && state.walkers[5].actionState !== 3; tick += 1) {
    update(state, walker);
    farthest = Math.max(farthest, walker.x);
  }
  assert.deepEqual([state.walkers[5].x, state.walkers[5].y], [19, 10], "the passenger steps off at the far road tile");
  assert.ok(farthest > home[0], "the boat left its landing");
  for (let tick = 0; tick < 3000 && walker.actionState !== FerryAction.loading; tick += 1) update(state, walker);
  assert.deepEqual([walker.x, walker.y], home);
  assert.equal(walker.actionState, FerryAction.loading);
});

/**
 * Builds the lake city with its two linked landings and the boat of the first one.
 * @returns {{state: Object, boat: number}} the state and the boat walker id
 */
function linkedCityWithBoat() {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  let boat = 0;
  for (let tick = 0; tick < 4 && boat === 0; tick += 1) boat = spawnFerryBoat(state, 1);
  return { state, boat };
}

test("a new boat gets a path whose passenger slots and spare words all hold minus one", () => {
  const { state, boat } = linkedCityWithBoat();
  const path = state.ferryPaths[state.walkers[boat].formationId];
  assert.equal(path.active, 1);
  assert.deepEqual(path.children, [-1, -1, -1, -1]);
  assert.deepEqual(path.spare, [-1, -1, -1, -1, -1, -1]);
});

test("unloading covers as many slots as hold a passenger, so one behind an empty slot stays aboard", () => {
  const { state, boat } = linkedCityWithBoat();
  state.walkers[5] = { state: WalkerState.Alive, actionState: PassengerAction.onFerry, actionStateBeforeWait: 3 };
  const path = state.ferryPaths[state.walkers[boat].formationId];
  path.children[1] = 5;
  unloadFerryPassengers(state, boat, 2);
  assert.deepEqual(path.children, [-1, 5, -1, -1], "only the first slot was read and emptied");
  assert.equal(state.walkers[5].actionState, PassengerAction.onFerry);
  path.children[0] = 5;
  path.children[1] = -1;
  unloadFerryPassengers(state, boat, 2);
  assert.deepEqual(path.children, [-1, -1, -1, -1]);
  assert.equal(state.walkers[5].actionState, 3);
});

test("a boat whose landings lost their workers sinks at once: it is dead, its path ends and its first passenger leaves the slot", () => {
  const { state, boat } = linkedCityWithBoat();
  const walker = state.walkers[boat];
  state.walkers[5] = { id: 5, state: WalkerState.Alive, actionState: PassengerAction.onFerry, waitTicks: 0 };
  state.walkers[6] = { id: 6, state: WalkerState.Alive, actionState: PassengerAction.onFerry, waitTicks: 0 };
  const path = state.ferryPaths[walker.formationId];
  path.children[0] = 5;
  path.children[1] = 6;
  state.buildings[1].numWorkers = 0;
  walker.actionState = FerryAction.idle;
  createFerryBoatUpdate(createFerryHooks)(state, walker);
  assert.equal(walker.state, WalkerState.Dead);
  assert.equal(walker.waitTicks, 1, "the wait starts below zero and counts one tick");
  assert.equal(path.active, 0);
  // The native loop reads the passenger count again on each round: after the first slot empties, one passenger is
  // left, so the round for the second slot does not run.
  assert.deepEqual(path.children, [-1, 6, -1, -1]);
  assert.equal(state.walkers[5].waitTicks, 1);
  assert.equal(state.walkers[5].state, WalkerState.Alive, "the passenger keeps its record and its on-ferry action");
  assert.equal(state.walkers[6].waitTicks, 0);
});

test("a boat spawn that finds the walker table full still takes a path and leaves id 0 in the landing", () => {
  const grids = lakeGrids();
  const state = makeState(grids);
  placeLanding(state, 1, 10, 10);
  linkFerryLanding(state, 1);
  placeLanding(state, 2, 20, 10);
  linkFerryLanding(state, 2);
  updateFerryLinks(state, grids);
  for (let id = 1; id < state.walkers.length; id += 1) state.walkers[id] = { id, state: WalkerState.Alive, type: 0, buildingId: 0 };
  state.buildings[1].walkerId = 0;
  for (let tick = 0; tick < 4; tick += 1) spawnFerryBoat(state, 1);
  assert.equal(state.buildings[1].walkerId, 0);
  assert.equal(state.ferryPaths[1].active, 1, "the path stays in use");
  assert.equal(state.walkers[0].formationId, 1, "the boat fields went to record zero");
  assert.equal(state.walkers[0].buildingId, 1);
});

test("the passenger slots and the spare words of a boat path survive a save round trip", async () => {
  const { decodeFerryPaths, encodeFerryPaths, FERRY_RECORD_COUNT, FERRY_PATH_RECORD_BYTES } = await import("../js/sim/savedFerry.js");
  const { state, boat } = linkedCityWithBoat();
  const slot = state.walkers[boat].formationId;
  const stored = new Uint8Array(FERRY_RECORD_COUNT * FERRY_PATH_RECORD_BYTES);
  const paths = decodeFerryPaths({ data: encodeFerryPaths({ state, baseline: () => stored.slice() }) });
  assert.equal(paths[slot].active, 1);
  assert.deepEqual(paths[slot].children, [-1, -1, -1, -1]);
  assert.deepEqual(paths[slot].spare, [-1, -1, -1, -1, -1, -1]);
});
