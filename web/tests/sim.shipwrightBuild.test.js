/** Tests of the boat building branch of the shipyard (sim/shipyardRepair.js, sim/shipwrightBoats.js). */
import { test } from "node:test";
import assert from "node:assert/strict";
import { WalkerState, BuildingState } from "../js/sim/cityState.js";
import { BuildingType } from "../js/sim/buildMenu.js";
import { MAP_SIDE, gridIndex } from "../js/render/cityGeometry.js";
import { TERRAIN_WATER, TERRAIN_ROAD } from "../js/sim/constructionRequirements.js";
import { serveShipQueue } from "../js/sim/shipyardRepair.js";
import {
  BoatType, shipwrightBoatNeeded, shipwrightBoatDestination, boatInitTransport, boatInitCombat,
} from "../js/sim/shipwrightBoats.js";

/**
 * Builds a city with a shipyard at (15, 15) with a road on its west side and water on its east side, plus the given wharves.
 * @param {number[]} wharfTypes building types of the wharves, from building id 3
 * @returns {Object} city state
 */
function makeCity(wharfTypes) {
  const terrain = new Uint32Array(MAP_SIDE * MAP_SIDE);
  for (let y = 10; y < 22; y += 1) terrain[gridIndex(14, y)] = TERRAIN_ROAD;
  for (let y = 10; y < 22; y += 1) for (let x = 16; x < 26; x += 1) terrain[gridIndex(x, y)] = TERRAIN_WATER;
  const state = {
    walkers: Array.from({ length: 30 }, () => ({ state: WalkerState.Unused })),
    grids: { terrain }, gridStart: 0, orientation: 0,
    buildings: [null, null, {
      id: 2, x: 15, y: 15, size: 2, state: BuildingState.InUse, buildingType: BuildingType.Shipwright, repairQueueId: 1,
      numWorkers: 10, storedAmount: 0, boatWalkerId: 0, farmProgress: 0, housesCovered: 100, hasRoadAccess: 1,
    }],
    laborConfig: { laborersOf: () => 10 },
    largestRoadNetworks: [{ id: 0 }],
    walkerTypes: {
      [BoatType.Fishing]: { maximumDamage: 30 },
      [BoatType.Transport]: { maximumDamage: 50, speed: 3 },
      [BoatType.Warship]: { maximumDamage: 80, speed: 2, attack: 10, fastRunTileLimit: 7, modelColumnM: 4, modelColumnN: 5 },
    },
  };
  wharfTypes.forEach((buildingType, index) => {
    state.buildings.push({
      id: 3 + index, x: 20, y: 12 + index, size: 2, state: BuildingState.InUse, buildingType, numWorkers: 5, shipwrightBoatId: 0,
    });
  });
  return state;
}

test("the demand lists fishing boats first, counting wharf boats and shipyard orders", () => {
  const state = makeCity([BuildingType.TransportWharf, BuildingType.FishingWharf]);
  assert.equal(shipwrightBoatNeeded(state), BoatType.Fishing);
  state.buildings[2].boatWalkerId = 4096 | BoatType.Fishing;
  assert.equal(shipwrightBoatNeeded(state), BoatType.Transport);
  state.buildings[2].boatWalkerId = 4096 | BoatType.Transport;
  state.buildings[4].shipwrightBoatId = 6;
  state.walkers[6] = { id: 6, state: WalkerState.Alive, type: BoatType.Fishing, buildingId: 4 };
  assert.equal(shipwrightBoatNeeded(state), null);
});

test("a stale wharf boat is cleared and the wharf is the destination", () => {
  const state = makeCity([BuildingType.WarshipWharf, BuildingType.WarshipWharf]);
  state.buildings[3].shipwrightBoatId = 7;
  state.walkers[7] = { id: 7, state: WalkerState.Alive, type: BoatType.Warship, buildingId: 3 };
  assert.equal(shipwrightBoatDestination(state, BoatType.Warship), 4);
  state.walkers[7].buildingId = 9;
  assert.equal(shipwrightBoatDestination(state, BoatType.Warship), 3);
  assert.equal(state.buildings[3].shipwrightBoatId, 0);
  assert.equal(shipwrightBoatDestination(state, BoatType.Transport), 0);
});

test("an idle shipyard orders a fishing boat, builds it and launches it to the wharf", () => {
  const state = makeCity([BuildingType.FishingWharf]);
  const yard = state.buildings[2];
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 4096 | BoatType.Fishing);
  for (let day = 0; day < 15; day += 1) serveShipQueue(state, yard);
  assert.equal(yard.farmProgress, 150);
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 0);
  assert.equal(yard.farmProgress, 0);
  const boat = state.walkers[state.buildings[3].shipwrightBoatId];
  assert.equal(boat.type, BoatType.Fishing);
  assert.equal(boat.buildingId, 3);
  assert.equal(boat.actionState, 8);
  assert.equal(boat.hitPoints, 30);
  assert.equal(boat.maximumHitPoints, 30);
  assert.equal(boat.x, 17);
});

test("a transport order needs 100 stored goods, uses them and initialises the ship", () => {
  const state = makeCity([BuildingType.TransportWharf]);
  const yard = state.buildings[2];
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 0);
  yard.storedAmount = 150;
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 4096 | BoatType.Transport);
  for (let day = 0; day < 16; day += 1) serveShipQueue(state, yard);
  assert.equal(yard.storedAmount, 50);
  const ship = state.walkers[state.buildings[3].shipwrightBoatId];
  assert.deepEqual([ship.type, ship.hitPoints, ship.maximumHitPoints, ship.movementSpeed], [BoatType.Transport, 50, 50, 3]);
});

test("a build order without a free wharf is dropped, and the progress stops without goods", () => {
  const state = makeCity([BuildingType.TransportWharf]);
  const yard = state.buildings[2];
  yard.boatWalkerId = 4096 | BoatType.Warship;
  yard.farmProgress = 40;
  serveShipQueue(state, yard);
  assert.equal(yard.boatWalkerId, 0);
  assert.equal(yard.farmProgress, 0);
  yard.boatWalkerId = 4096 | BoatType.Transport;
  serveShipQueue(state, yard);
  assert.equal(yard.farmProgress, 0);
  assert.equal(yard.boatWalkerId, 4096 | BoatType.Transport);
});

test("the warship initialisation sets the combat values from the model", () => {
  const state = makeCity([]);
  state.walkers[5] = { id: 5, state: WalkerState.Alive, type: BoatType.Warship };
  boatInitCombat(state, 5);
  const ship = state.walkers[5];
  assert.deepEqual(
    [ship.hitPoints, ship.movementSpeed, ship.fastRunTileLimit, ship.framesPerImage, ship.frameTick, ship.combatAttack, ship.combatAttackBonus],
    [80, 2, 7, 4, 5, 10, 2],
  );
  state.walkers[6] = { id: 6, state: WalkerState.Alive, type: BoatType.Transport, hasLegionAboard: 1 };
  boatInitTransport(state, 6);
  assert.equal(state.walkers[6].hasLegionAboard, 0);
});
