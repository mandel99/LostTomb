/**
 * Walker classification of the minimap (game/rendering/MinimapWalkers.c, WalkerOverlay.c and MinimapWalkerShipKind
 * in walker/RecordQueries.c). Each function walks the chain of walkers on one tile from its head.
 */
import { OVERLAYS } from "./overlays.js";

/** Walker types by game name (walker/WalkerTypeIds.h). */
const Type = Object.freeze({
  immigrant: 1, emigrant: 2, deliveryMan: 4, citizen: 5, taxCollector: 7, architect: 8, fireman: 10, archer: 11,
  infantry: 12, charioteer: 13, standardBearer: 14, juggler: 15, musician: 16, dancer: 17, senetPlayer: 18, tradeShip: 20,
  protester: 22, criminal: 23, tombRobber: 24, fishingBoat: 25, bazaarTrader: 26, priest: 27, teacher: 29,
  librarian: 30, dentist: 31, physician: 32, herbalist: 33, embalmer: 34, bazaarBuyer: 39, indigenousNative: 41,
  enemyArcher: 43, kingdomSoldier: 57, missionary: 64, deliveryBoy: 66, ferryBoat: 76, transport: 77, warship: 78,
  ballista: 62, crocodile: 82, hyena: 83, hippo: 84, waterCarrier: 87, constable: 88, magistrate: 89,
  enemyTransport: 92, enemyWarship: 93, plaguedCitizen: 98, bedouinInfantry: 99, egyptianWarship: 100,
  egyptianTransport: 101, asp: 102, lion: 103, scorpion: 104, zookeeper: 105, frog: 106, locust: 107, mummy: 109,
});

/** Action of a native that goes to the alert point (WalkerActionIds.h IndigenousNativeActionGoingToAlert). */
const NATIVE_GOING_TO_ALERT = 11;
/** Action of a delivery man waiting at its producer (CartPusherActionWaiting). */
const DELIVERY_WAITING = 8;
/** Bit of a building's problem flags that the problems overlay tests for a citizen's home. */
const PROBLEM_CITIZEN_FLAG = 1 << 12;
/** Resource ids a bazaar delivery man carries for the bazaar access overlay (Grain to GameMeat). */
const FIRST_FOOD = 1;
const LAST_FOOD = 8;
/** Safety bound for tile chains. */
const CHAIN_GUARD = 4096;

/** Result of the land kind: no walker, a plain walker (1), a hostile one (2) or a dangerous animal (3). */
export const LandKind = Object.freeze({ none: 0, walker: 1, hostile: 2, animal: 3 });

/**
 * Whether a walker type is a dangerous animal (WalkerTypeIsDangerousAnimal).
 * @param {number} type walker type
 * @returns {boolean} true for crocodile, hyena, hippo, asp, lion and scorpion
 */
function isDangerousAnimal(type) {
  return type === Type.crocodile || type === Type.hyena || type === Type.hippo
    || type === Type.asp || type === Type.lion || type === Type.scorpion;
}

/**
 * Walks the chain of walkers from a head id; the callback may stop the walk by returning a value other than undefined.
 * @param {Array<Object>} walkers walker records by id
 * @param {number} head first walker id of the tile (0 for none)
 * @param {(walker: Object, id: number) => (number|undefined)} visit callback
 * @returns {number|undefined} the first value the callback returned
 */
function walkChain(walkers, head, visit) {
  let id = head;
  for (let guard = 0; id > 0 && guard < CHAIN_GUARD; guard++) {
    const walker = walkers[id];
    if (!walker) return undefined;
    const result = visit(walker, id);
    if (result !== undefined) return result;
    id = walker.nextWalkerIdOnSameTile ?? 0;
  }
  return undefined;
}

/**
 * MinimapWalkerLandKind: 1 for a soldier of a formation without a kingdom request (archers to charioteers), 2 for
 * hostile soldiers, 3 for a dangerous animal, otherwise 0. The first walker on the chain that decides wins.
 * @param {Array<Object>} walkers walker records by id
 * @param {Array<Object>|undefined} formations formation records by id
 * @param {number} head first walker id of the tile
 * @returns {number} LandKind
 */
export function minimapWalkerLandKind(walkers, formations, head) {
  return walkChain(walkers, head, (walker) => {
    const type = walker.type;
    if (type >= Type.archer && type <= Type.charioteer) return (formations?.[walker.formationIndex]?.requestEventId ?? 0) < 0 ? 1 : 0;
    if ((type >= Type.enemyArcher && type <= Type.kingdomSoldier) || type === Type.bedouinInfantry
      || (type === Type.indigenousNative && walker.actionState === NATIVE_GOING_TO_ALERT)) return LandKind.hostile;
    if (isDangerousAnimal(type)) return LandKind.animal;
    return undefined;
  }) ?? 0;
}

/**
 * MinimapWalkerShipKind: 1 for a friendly ship, 2 for an enemy ship, otherwise 0.
 * @param {Array<Object>} walkers walker records by id
 * @param {number} head first walker id of the tile
 * @returns {number} 0, 1 or 2
 */
export function minimapWalkerShipKind(walkers, head) {
  return walkChain(walkers, head, (walker) => {
    const type = walker.type;
    if (type === Type.warship || type === Type.transport || type === Type.fishingBoat
      || type === Type.ferryBoat || type === Type.tradeShip) return 1;
    if (type === Type.enemyWarship || type === Type.enemyTransport
      || type === Type.egyptianWarship || type === Type.egyptianTransport) return 2;
    return undefined;
  }) ?? 0;
}

/** Temple and temple complex types of each god, in god order (BuildingGroupIndex). */
const TEMPLE_GROUPS = Object.freeze([[60, 65], [61, 66], [62, 67], [63, 68], [64, 69]]);
/** God ids of Ra and Seth (GodIds.h). */
const God = Object.freeze({ Ra: 1, Seth: 3 });
/** Temple types of Seth (TempleSeth, TempleComplexSeth). */
const SETH_TEMPLES = Object.freeze([63, 68]);

/**
 * BuildingGroupIndex: the god of a temple or temple complex, otherwise -1.
 * @param {Array<Object>} buildings building records by id
 * @param {number} id building id
 * @returns {number} god index 0 to 4, or -1
 */
function buildingGroupIndex(buildings, id) {
  const type = buildings?.[id]?.buildingType ?? 0;
  return TEMPLE_GROUPS.findIndex((types) => types.includes(type));
}

/**
 * TempleUpgradePresent: the building holds both upgrades (3) or exactly `upgrade`.
 * @param {Array<Object>} buildings building records by id
 * @param {number} id building id
 * @param {number} upgrade upgrade value 1 or 2
 * @returns {boolean} true when the upgrade is present
 */
function templeUpgradePresent(buildings, id, upgrade) {
  const current = buildings?.[id]?.templeUpgrade ?? 0;
  return current === 3 || current === upgrade;
}

/**
 * WalkerMatchesOverlay: true when the walker belongs to the overlay. The priest tests of the crime and city defenses
 * overlays read the temple complex of the city (`city.templeComplexPlaced`, `city.templeComplexBuildingId`).
 * @param {number} overlay current overlay id (OVERLAYS)
 * @param {Object} walker walker record
 * @param {Array<Object>} buildings building records by id
 * @param {Object} [city] city record of the current player
 * @returns {boolean} true when the walker belongs to the overlay
 */
export function walkerMatchesOverlay(overlay, walker, buildings, city = {}) {
  if (overlay === OVERLAYS.HideCliffs) return true;
  const type = walker.type;
  switch (overlay) {
    case OVERLAYS.Religion: return type === Type.priest;
    case OVERLAYS.Fire: return type === Type.fireman;
    case OVERLAYS.Damage: return type === Type.architect;
    case OVERLAYS.Crime: {
      if (type === Type.constable || type === Type.magistrate || type === Type.protester || type === Type.criminal
        || type === Type.tombRobber || type === Type.archer || type === Type.infantry || type === Type.charioteer || type === Type.standardBearer) return true;
      if (type !== Type.priest || !city.templeComplexPlaced) return false;
      const complex = city.templeComplexBuildingId ?? 0;
      const god = buildingGroupIndex(buildings, complex);
      if (buildingGroupIndex(buildings, walker.buildingId) !== god) return false;
      const desired = god === God.Ra ? 1 : god === God.Seth ? 2 : 0;
      return desired !== 0 && templeUpgradePresent(buildings, complex, desired);
    }
    case OVERLAYS.Entertainment: return (type >= Type.juggler && type <= Type.senetPlayer) || type === Type.zookeeper;
    case OVERLAYS.Juggler: return type === Type.juggler;
    case OVERLAYS.Musician: return type === Type.musician;
    case OVERLAYS.Dancer: return type === Type.dancer;
    case OVERLAYS.SenetPlayers: return type === Type.senetPlayer;
    case OVERLAYS.Zookeepers: return type === Type.zookeeper;
    case OVERLAYS.Education: return type === Type.librarian || type === Type.teacher;
    case OVERLAYS.ScribalSchools: case OVERLAYS.WaterCrossings: return type === Type.teacher;
    case OVERLAYS.Library: return type === Type.librarian;
    case OVERLAYS.Dentist: return type === Type.dentist;
    case OVERLAYS.Physician: return type === Type.physician;
    case OVERLAYS.Apothecary: case OVERLAYS.Malaria: return type === Type.herbalist;
    case OVERLAYS.Mortuary: return type === Type.embalmer;
    case OVERLAYS.TaxIncome: return type === Type.taxCollector;
    case OVERLAYS.BazaarAccess:
      if (type === Type.bazaarTrader || type === Type.bazaarBuyer || type === Type.deliveryBoy || type === Type.fishingBoat) return true;
      return type === Type.deliveryMan && walker.resourceId >= FIRST_FOOD && walker.resourceId <= LAST_FOOD;
    case OVERLAYS.Labor: return type === Type.citizen;
    case OVERLAYS.Native: return type === Type.indigenousNative || type === Type.missionary;
    case OVERLAYS.Problems:
      if (type === Type.deliveryMan) return walker.actionState === DELIVERY_WAITING && walker.waitReason !== 0;
      if (type === Type.citizen) return ((buildings?.[walker.buildingId]?.problemOverlayFlags ?? 0) & PROBLEM_CITIZEN_FLAG) !== 0;
      return type === Type.frog || type === Type.mummy || type === Type.locust;
    case OVERLAYS.Disease: return type === Type.physician || type === Type.plaguedCitizen;
    case OVERLAYS.Water: return type === Type.waterCarrier;
    case OVERLAYS.EmptyHousing: return type === Type.immigrant || type === Type.emigrant;
    case OVERLAYS.CityDefenses:
      return (type >= Type.archer && type <= Type.standardBearer) || (type >= Type.indigenousNative && type <= Type.ballista)
        || type === Type.transport || type === Type.warship || type === Type.constable || type === Type.enemyTransport
        || type === Type.enemyWarship || type === Type.bedouinInfantry || type === Type.egyptianWarship || type === Type.egyptianTransport
        || (type === Type.priest && SETH_TEMPLES.includes(buildings?.[walker.buildingId]?.buildingType ?? 0)
          && Boolean(city.templeComplexPlaced) && templeUpgradePresent(buildings, city.templeComplexBuildingId ?? 0, 2));
    case OVERLAYS.Magistrate: return type === Type.magistrate;
    default: return false;
  }
}

/**
 * MinimapWalkerOtherKind: 1 when a walker of the tile is shown by the current overlay, or without an overlay when it
 * is a protester, criminal, tomb robber, locust, frog or mummy; the cliff-hiding overlay shows none.
 * @param {number} overlay current overlay id
 * @param {Array<Object>} walkers walker records by id
 * @param {Array<Object>} buildings building records by id
 * @param {number} head first walker id of the tile
 * @param {Object} [city] city record of the current player (temple complex of the priest tests)
 * @returns {number} 0 or 1
 */
export function minimapWalkerOtherKind(overlay, walkers, buildings, head, city = {}) {
  return walkChain(walkers, head, (walker) => {
    if (overlay === OVERLAYS.HideCliffs) return 0;
    if (walkerMatchesOverlay(overlay, walker, buildings, city)) return 1;
    if (overlay === OVERLAYS.None) {
      const type = walker.type;
      if (type === Type.protester || type === Type.criminal || type === Type.tombRobber
        || type === Type.locust || type === Type.frog || type === Type.mummy) return 1;
    }
    return undefined;
  }) ?? 0;
}
