/**
 * Map targeting of a player legion (native UnitLegionTargetInput and UnitLegionFortInput, game/ui/UnitCommandUi.c, called
 * from game/platform/WindowsCityKeys.c while the legion command window is the current window). A map click names the
 * target of the active company: its own fort sends it back to the standard, a fighter on the tile makes it attack near
 * that tile, anything else is a march order. The fort variant (charioteers in column) sends the company back to its fort.
 */
import { BuildingType } from "../buildMenu.js";
import { BuildingState } from "../cityState.js";
import { ensureTileChain } from "../tileChain.js";
import { legionAttackNear, legionMoveTo, legionReturnToFort, legionToStandard } from "../legionRoute.js";
import { MAP_SIDE, mapTileOfGrid } from "../../render/cityGeometry.js";
import { commandsLocked } from "./legionOrders.js";

/** Which command window is active: the march target or the fort return (native WindowLegionCommand, WindowFortLegionCommand). */
export const LegionCommandMode = Object.freeze({ target: 1, fort: 2 });
/** Walker action of a corpse (TransportCursorWalkerCorpseAction) and the fight action of a native (TransportCursorNativeFightAction). */
const ACTION_CORPSE = 4;
const ACTION_NATIVE_FIGHT = 11;
/** Walker types the fighter test of FighterKindQualifies accepts: the soldier range and the single kinds. */
const WalkerKind = Object.freeze({
  native: 41, enemyArcher: 43, kingdomSoldier: 57, crocodile: 82, hyena: 83, hippo: 84, enemyTransport: 92, enemyWarship: 93,
  bedouin: 99, egyptianWarship: 100, egyptianTransport: 101, asp: 102, lion: 103, scorpion: 104, mummy: 109,
});
const FIGHTER_KINDS = new Set([
  WalkerKind.crocodile, WalkerKind.hyena, WalkerKind.hippo, WalkerKind.enemyTransport, WalkerKind.enemyWarship,
  WalkerKind.bedouin, WalkerKind.egyptianWarship, WalkerKind.egyptianTransport, WalkerKind.asp, WalkerKind.lion,
  WalkerKind.scorpion, WalkerKind.mummy,
]);
/** Ships never give their formation index as the attack tag. */
const SHIP_KINDS = new Set([WalkerKind.enemyTransport, WalkerKind.egyptianTransport, WalkerKind.enemyWarship, WalkerKind.egyptianWarship]);
/** Attack tag when there is no formation to name. */
const NO_TAG = -1;

/**
 * Tells whether a walker is a fighter the legion can attack (native FighterKindQualifies).
 * @param {{type: number, actionState: number}} walker walker record
 * @returns {boolean} true for soldiers, wild beasts, ships, bedouins, mummies and natives that fight
 */
function isFighter(walker) {
  if (walker.type >= WalkerKind.enemyArcher && walker.type <= WalkerKind.kingdomSoldier) return true;
  if (walker.type === WalkerKind.native && walker.actionState === ACTION_NATIVE_FIGHT) return true;
  return FIGHTER_KINDS.has(walker.type);
}

/**
 * Finds the first fighter on a tile, following the tile chain (native FighterAtGridOffset); corpses are skipped.
 * @param {Object} state city state with walkers and the tile chain
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the walker id, or 0
 */
export function fighterAtTile(state, x, y) {
  const chain = ensureTileChain(state);
  if (!chain) return 0;
  let id = chain.gridHeads[y * MAP_SIDE + x] ?? 0;
  while (id > 0) {
    const walker = chain.walkers[id];
    if (!walker) return 0;
    if (walker.actionState !== ACTION_CORPSE && isFighter(walker)) return id;
    id = walker.nextWalkerIdOnSameTile;
  }
  return 0;
}

/**
 * Formation of the fort or fort ground on a tile (native FormationLegionAtBuilding).
 * @param {Object} state city state with grids.buildingIds and buildings
 * @param {number} x tile column
 * @param {number} y tile row
 * @returns {number} the formation index, or 0
 */
export function legionAtBuilding(state, x, y) {
  const id = state.grids?.buildingIds?.[y * MAP_SIDE + x] ?? 0;
  const building = state.buildings?.[id];
  if (id <= 0 || !building || building.state !== BuildingState.InUse) return 0;
  if (building.buildingType !== BuildingType.FortGround && building.buildingType !== BuildingType.Fort) return 0;
  return building.formationId ?? 0;
}

/**
 * Carries out a map click of the legion command window (native UnitLegionTargetInput for the target mode,
 * UnitLegionFortInput for the fort mode).
 * @param {Object} state city state with formations, walkers, buildings and grids
 * @param {number} mode LegionCommandMode value
 * @param {number} formationId active company
 * @param {{x: number, y: number}} tile clicked grid tile; the orders take its map coordinates
 * @returns {boolean} true when the click was a command, which gives way to the city window; a refused one keeps the window
 */
export function legionMapInput(state, mode, formationId, tile) {
  if (commandsLocked(state) || !tile) return false;
  const formation = state.formations?.[formationId];
  if (!formation || formation.requestEventId >= 0 || formation.cursedBySeth !== 0) return false;
  if (legionAtBuilding(state, tile.x, tile.y) === formationId && formationId !== 0) {
    legionToStandard(state, formationId);
    return true;
  }
  const target = mapTileOfGrid(tile.x, tile.y, state.gridStart ?? 0);
  if (mode === LegionCommandMode.fort) {
    legionReturnToFort(state, target.x, target.y, formationId);
    return true;
  }
  const actor = fighterAtTile(state, tile.x, tile.y);
  if (actor !== 0) {
    const walker = state.walkers[actor];
    const tag = SHIP_KINDS.has(walker.type) ? NO_TAG : walker.formationIndex;
    legionAttackNear(state, target.x, target.y, formationId, { task: tag });
  } else {
    legionMoveTo(state, target.x, target.y, formationId, false);
  }
  return true;
}
