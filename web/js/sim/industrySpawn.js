/**
 * Walker generation step of the producers (native Industry of game/building/WalkerGenerationLive.c): farms, quarries,
 * mines, the cattle ranch and the workshops. Each one shows the no-houses problem, keeps its labor seeker while it has
 * road access and covers at most 50 houses, and, with no cart pusher out, sends one with its goods: a farm on a harvest
 * day sends its harvest loads (FarmHarvestLoads), any other producer a load of 100 once its cycle is done. Every
 * delivery restarts the production. A grain farm also sends a straw cart of 100 once a farm has harvested in this
 * pass, unless the city has stopped straw.
 * The steps register themselves in the walker generation building pass (walkerSpawn.js registerBuildingSpawn).
 */
import { BuildingType, ResourceId } from "./buildMenu.js";
import { BuildingState } from "./cityState.js";
import { createWalkerRecord, hasValidSlot, registerBuildingSpawn, registerGenerationPrelude, roadAccessChecked } from "./walkerSpawn.js";
import { industryHasProducedResource, startNewProduction } from "./industry.js";
import { farmHarvestLoads } from "./farms.js";
import { isFarmType } from "./farmTypes.js";

/** Building types of the native Industry case, in the order of the native switch. */
export const INDUSTRY_TYPES = Object.freeze([
  BuildingType.BarleyFarm, BuildingType.FlaxFarm, BuildingType.GrainFarm, BuildingType.LettuceFarm,
  BuildingType.PomegranatesFarm, BuildingType.ChickpeasFarm, BuildingType.StoneQuarry, BuildingType.LimestoneQuarry,
  BuildingType.ClayPit, BuildingType.Brewery, BuildingType.Weaver, BuildingType.Weaponsmith, BuildingType.Jeweler,
  BuildingType.Potter, BuildingType.GoldMine, BuildingType.GemstoneMine, BuildingType.CattleRanch, BuildingType.FigFarm,
  BuildingType.PapyrusMaker, BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.GraniteQuarry,
  BuildingType.CopperMine, BuildingType.SandstoneQuarry, BuildingType.HennaFarm, BuildingType.LampMaker,
  BuildingType.PaintMaker,
]);
/** Problem flag of a building that covers no houses (native Warning: problemFlag 2). */
const PROBLEM_NO_HOUSES = 2;
/** Houses covered up to which a producer keeps its labor seeker (native HasRoadAccess limit 50). */
const SEEKER_COVERED_LIMIT = 50;
/** Walker type of the cart pusher (native DeliveryMan) and its waiting action (native CartPusherActionWaiting). */
const CART_PUSHER_TYPE = 4;
const CART_PUSHER_WAITING = 8;
/** Facing of a new cart pusher (the native spawn passes 4). */
const CART_DIRECTION = 4;
/** Load of a producer that is not a farm, and of the straw cart (native 100). */
const PRODUCER_LOAD = 100;
/** Ticks a new cart waits before it leaves (native 30). */
const CART_WAIT_TICKS = 30;

/**
 * Creates a waiting cart pusher of a producer at its road access (native Spawn of DeliveryMan with its fields).
 * @param {Object} state city state with walkers
 * @param {Object} building producer building record
 * @param {number} id producer building id
 * @param {{x: number, y: number}} road road access tile
 * @param {number} resource resource the cart carries
 * @param {number} amount amount the cart carries
 * @returns {number} the walker id, 0 when the walker table is full
 */
function spawnCart(state, building, id, road, resource, amount) {
  const walkerId = createWalkerRecord(state, { type: CART_PUSHER_TYPE, x: road.x, y: road.y, direction: CART_DIRECTION,
    owner: building.player ?? 0, maxRoamLength: 0 });
  if (walkerId === 0) return 0;
  const cart = state.walkers[walkerId];
  cart.actionState = CART_PUSHER_WAITING;
  cart.carriedAmount = amount & 65535;
  cart.resourceId = resource;
  cart.buildingId = id;
  cart.waitTicks = CART_WAIT_TICKS;
  return walkerId;
}

/**
 * Generation step of one producer (native Industry). The farm-seen flag of the pass is state.generationFarmSeen, which
 * the generation prelude clears.
 * @param {Object} state city state with buildings, walkers, grids and city
 * @param {Object} building producer building record
 * @param {number} [id] building id (the record's id by default)
 * @returns {void}
 */
export function spawnIndustry(state, building, id = building.id) {
  if ((building.housesCovered ?? 0) <= 0) building.problemFlag = PROBLEM_NO_HOUSES;
  const road = roadAccessChecked(state, building, SEEKER_COVERED_LIMIT);
  if (!road || hasValidSlot(state, building, CART_PUSHER_TYPE)) return;
  let payload = PRODUCER_LOAD;
  if (isFarmType(building.buildingType)) {
    payload = farmHarvestLoads(state, id);
    if (!payload) return;
    state.generationFarmSeen = true;
  } else if (!industryHasProducedResource(state.buildings, id)) return;
  startNewProduction(state, id);
  building.walkerId = spawnCart(state, building, id, road, building.resourceId, payload);
  if (state.generationFarmSeen && building.buildingType === BuildingType.GrainFarm &&
      (state.city?.resourcePermissions?.[ResourceId.Straw] ?? 0) === 0) {
    building.shipwrightBoatId = spawnCart(state, building, id, road, ResourceId.Straw, PRODUCER_LOAD);
  }
}

/**
 * Runs the producer step for every farm in use, in building order, as one generation pass would (tests and tools).
 * @param {Object} state city state
 * @returns {Array<{buildingId: number, loads: number}>} farms that sent a harvest cart, with their loads
 */
export function updateFarms(state) {
  state.generationFarmSeen = false;
  const out = [];
  for (let id = 1; id < state.buildings.length; id += 1) {
    const b = state.buildings[id];
    if (!b || b.state !== BuildingState.InUse || !isFarmType(b.buildingType)) continue;
    const before = b.walkerId;
    spawnIndustry(state, b, id);
    if (b.walkerId && b.walkerId !== before) out.push({ buildingId: id, loads: state.walkers[b.walkerId].carriedAmount });
  }
  return out;
}

registerGenerationPrelude((state) => { state.generationFarmSeen = false; });
for (const type of INDUSTRY_TYPES) registerBuildingSpawn(type, spawnIndustry);
