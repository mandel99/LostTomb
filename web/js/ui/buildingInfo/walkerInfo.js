/**
 * Walker info helpers of the tile window (native InfoDrawWalkerList and InfoDrawWalker in game/ui/BuildingInfoContentLive.c,
 * UnitPanelDrawWarship in game/ui/UnitPanelLive.c): the walkers standing on a tile, the kind and name of the selected
 * walker, and the hull and crew entries of a warship panel.
 */
import { WalkerState } from "../../sim/cityState.js";
import { scaleValueToPercent } from "../../sim/percentage.js";

/** Text group of the walker kind names (native group 64) and of the warship panel (native group 184). */
export const WALKER_KIND_GROUP = 64;
export const SHIP_PANEL_GROUP = 184;

/** Warship panel entries: the hull label, the crew label and the three crew texts (rested, tired, exhausted). */
export const SHIP_TEXT = Object.freeze({ hullLabel: 2, crewLabel: 27, crewRested: 28, crewTired: 29, crewExhausted: 30 });

/** Hull text entries of the warship panel: the upper percentage limit of each entry, from the emptiest to the fullest. */
const HULL_LIMITS = Object.freeze([[15, 8], [30, 7], [50, 6], [70, 5], [90, 4]]);
const HULL_FULL_ENTRY = 3;

/** Window height in blocks of the warship panel: fits the order buttons and the description below them. */
export const WARSHIP_WINDOW_BLOCKS = 18;

/**
 * Index of the walker shown in the tile window (native EADCE4 list index), kept inside the walker list.
 * @param {number | undefined} selected index chosen in the list, or undefined before any choice
 * @param {number} count walkers on the tile
 * @returns {number} the selected index, 0 when there is no valid choice
 */
export function selectedWalkerIndex(selected, count) {
  if (count <= 0 || !Number.isInteger(selected)) return 0;
  return Math.min(Math.max(selected, 0), count - 1);
}

/**
 * Walkers that stand on a map tile: the alive walker records with a valid id at the tile (native walker grid).
 * @param {Array<object>} walkers walker records indexed by walker id (index 0 unused)
 * @param {number} x map tile column
 * @param {number} y map tile row
 * @returns {Array<object>} the walker records on the tile, in id order
 */
export function walkersOnTile(walkers, x, y) {
  return (walkers ?? []).filter((walker) => walker && walker.id > 0 && walker.state === WalkerState.Alive
    && walker.x === x && walker.y === y);
}

/**
 * Hull text entry of a warship (UnitPanelHullText): the hit points as a percentage of the maximum, classified into
 * entries 3 (full) to 8 (empty). A ship without a maximum counts as empty.
 * @param {number} hitPoints current hit points of the ship
 * @param {number} maximumHitPoints hit points of a new ship
 * @returns {number} the text entry of the warship panel
 */
export function hullEntry(hitPoints, maximumHitPoints) {
  const { value } = scaleValueToPercent(hitPoints ?? 0, maximumHitPoints ?? 0);
  for (const [limit, entry] of HULL_LIMITS) {
    if (value <= limit) return entry;
  }
  return HULL_FULL_ENTRY;
}

/**
 * Crew text entry of a warship (UnitPanelCrewText through ShipCrewText): the movement phase 0 is rested, 1 tired and
 * any other value exhausted.
 * @param {number} movementPhase movement phase of the ship
 * @returns {number} the text entry of the warship panel
 */
export function crewEntry(movementPhase) {
  if (movementPhase === 0) return SHIP_TEXT.crewRested;
  return movementPhase === 1 ? SHIP_TEXT.crewTired : SHIP_TEXT.crewExhausted;
}

/**
 * Name of a walker as a text reference (native WalkerName): the name group and name id the walker was given. A
 * walker without a name group has no name.
 * @param {{nameGroup?: number, nameId?: number}} walker walker record
 * @returns {{group: number, entry: number} | null} the name text, or null when the walker has none
 */
export function walkerNameEntry(walker) {
  if ((walker.nameGroup ?? -1) < 0) return null;
  return { group: walker.nameGroup, entry: walker.nameId ?? 0 };
}
