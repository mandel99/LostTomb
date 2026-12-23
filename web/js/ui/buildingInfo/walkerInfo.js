/**
 * Walker info helpers of the tile window (native InfoDrawWalkerList and InfoDrawWalker in game/ui/BuildingInfoContentLive.c,
 * UnitPanelDrawWarship in game/ui/UnitPanelLive.c): the walkers standing on a tile, the kind and name of the selected
 * walker, and the hull and crew entries of a warship panel.
 */
import { WalkerState } from "../../sim/cityState.js";
import { ensureTileChain } from "../../sim/tileChain.js";
import { scaleValueToPercent } from "../../sim/percentage.js";
import { walkerImage } from "../../sim/walkerImages.js";
import { groupRuntimeId } from "../../sim/buildingImages.js";
import { locateRuntimeImage } from "../../core/startup.js";
import { el, place } from "../dom.js";
import { WalkerKind } from "./walkerPhrase.js";

/** Text group of the walker kind names (native group 64) and of the warship panel (native group 184). */
export const WALKER_KIND_GROUP = 64;
export const SHIP_PANEL_GROUP = 184;

/** Warship panel entries: the hull label, the crew label and the three crew texts (rested, tired, exhausted). */
export const SHIP_TEXT = Object.freeze({ hullLabel: 2, crewLabel: 27, crewRested: 28, crewTired: 29, crewExhausted: 30 });

/** Hull text entries of the warship panel: the upper percentage limit of each entry, from the emptiest to the fullest. */
const HULL_LIMITS = Object.freeze([[15, 8], [30, 7], [50, 6], [70, 5], [90, 4]]);
const HULL_FULL_ENTRY = 3;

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

/** Tiles searched for walkers around the clicked one, as grid index steps in native order. */
const COLLECT_STEPS = Object.freeze([0, -228, 228, 1, -1, -229, -227, 227, 229]);
/** Most walkers the window lists. */
const COLLECT_LIMIT = 7;
/** Action of a dying walker and the action of a ship sent away by a kingdom request. */
const ACTION_DYING = 4;
const ACTION_SHIP_LEAVING = 17;
/** Walker types the window never lists: none, explosion, map flag, flotsam, missiles, creature, seagulls and chariot racers. */
const HIDDEN_TYPES = new Set([0, 6, 36, 37, 59, 60, 61, 62, 63, 65, 71, 72, 74]);
/** The company soldiers and the standard bearer. */
const SOLDIER_FIRST = 11;
const SOLDIER_LAST = 14;
/** The city's own transport ship and warship. */
const TRANSPORT = 77;
const WARSHIP = 78;

/**
 * Whether the info window lists a walker (SelectableWalker): no dead or dying walker, no scenery, and no soldier or
 * warship that serves a kingdom request.
 * @param {{formations?: object[]}} state city state
 * @param {object} walker walker record
 * @returns {boolean} true when the walker can be selected
 */
export function isSelectableWalker(state, walker) {
  if (walker.state === WalkerState.Dead || walker.actionState === ACTION_DYING || HIDDEN_TYPES.has(walker.type)) return false;
  if (walker.type >= SOLDIER_FIRST && walker.type <= SOLDIER_LAST) return (state.formations?.[walker.formationIndex]?.requestEventId ?? -1) < 0;
  if (walker.type === TRANSPORT || walker.type === WARSHIP) {
    return (walker.requestEventId ?? -1) < 0 && walker.actionState !== ACTION_SHIP_LEAVING;
  }
  return true;
}

/**
 * Walkers the info window lists for a tile (CollectWalkers): the selectable walkers of the tile and its eight
 * neighbours in native order, up to seven.
 * @param {object} state city state with walkers, grids and formations
 * @param {number} index grid index of the tile
 * @returns {object[]} the walker records
 */
export function collectWalkers(state, index) {
  const found = [];
  const heads = ensureTileChain(state)?.gridHeads;
  if (!heads) return found;
  for (const step of COLLECT_STEPS) {
    let id = heads[index + step] ?? 0;
    for (let guard = 0; id > 0 && guard < state.walkers.length; guard += 1) {
      const walker = state.walkers[id];
      if (!walker) break;
      if (isSelectableWalker(state, walker)) found.push(walker);
      if (found.length >= COLLECT_LIMIT) return found;
      id = walker.nextWalkerIdOnSameTile ?? 0;
    }
  }
  return found;
}

/**
 * Company or ship whose own panel replaces the window (SelectMilitary): the first soldier or ship of the list.
 * @param {object[]} walkers the listed walkers
 * @returns {{formationId?: number, ship?: object}|null} the company of a soldier, the ship, or null
 */
export function selectedMilitary(walkers) {
  for (const walker of walkers) {
    if (walker.type >= SOLDIER_FIRST && walker.type <= SOLDIER_LAST) return { formationId: walker.formationIndex };
    if (walker.type === TRANSPORT || walker.type === WARSHIP) return { ship: walker };
  }
  return null;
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

/** Columns of the map grid (index = row * GRID_SIZE + column). */
const GRID_SIZE = 228;

/** Width and height of a walker picture in a list box, inside the box at 2, 2 (native width 12 counts eight-byte groups, which are 48 pixels). */
export const PREVIEW_WIDTH = 48;
export const PREVIEW_HEIGHT = 48;

/** Enemy ship kinds, whose panel shows the kind as a single line at the top (native WalkerText group 64 at 28, 108). */
const ENEMY_SHIP_KINDS = new Set([WalkerKind.EnemyTransport, WalkerKind.EnemyWarship, WalkerKind.EgyptianWarship,
  WalkerKind.EgyptianTransport]);
/** Enemy soldier kinds: the enemy formation kind line of the native panel (group 37 at 28, 149). */
const ENEMY_SOLDIER_FIRST = WalkerKind.EnemyArcher;
const ENEMY_SOLDIER_LAST = WalkerKind.EnemyEliteInfantry;
/** Text group of the enemy formation kinds (native group 37, entry formation enemyType plus 14). */
export const ENEMY_FORMATION_GROUP = 37;
export const ENEMY_FORMATION_OFFSET = 14;

/**
 * Enemy panel layout of a walker kind (native InfoDrawWalker enemy branches): `ship` for enemy ships, `soldier` for
 * enemy soldiers (and Bedouin infantry), or null for every other kind.
 * @param {number} type walker type
 * @returns {"ship" | "soldier" | null} the enemy panel of the kind
 */
export function enemyPanelKind(type) {
  if (ENEMY_SHIP_KINDS.has(type)) return "ship";
  if ((type >= ENEMY_SOLDIER_FIRST && type <= ENEMY_SOLDIER_LAST) || type === WalkerKind.BedouinInfantry) return "soldier";
  return null;
}

/**
 * Runtime image id a walker draws with (native InfoPrepareWalkerPictures): the base of its group plus the group offset
 * for a type with a verified walk group, otherwise the image id of its record.
 * @param {object} context game context with the image tags and runtime images
 * @param {{type: number, imageId?: number}} walker walker record
 * @param {number} [orientation] city orientation (Orientation value)
 * @returns {number} runtime image id, or 0 when the walker has none
 */
export function walkerRuntimeId(context, walker, orientation = 0) {
  const fallback = walker.imageId ?? 0;
  const image = walkerImage(walker, { orientation });
  if (!image) return fallback;
  const base = groupRuntimeId(context, image.group);
  return base === null ? fallback : base + image.offset;
}

/**
 * Top-left corner of a walker's crop in the city view (native InfoPrepareWalkerPictures): the corner the figure was
 * drawn at, clamped so the crop does not start left of or above the limits.
 * @param {{left: number, top: number}} corner drawn corner of the figure in backing-store pixels
 * @param {number} [minimumY] top limit of the crop (native menu bar height; 0 when the view has no menu bar)
 * @returns {{x: number, y: number}} crop origin in backing-store pixels
 */
export function captureOrigin(corner, minimumY = 0) {
  return { x: Math.max(0, Math.round(corner.left)), y: Math.max(minimumY, Math.round(corner.top)) };
}

/**
 * Crops a walker picture out of the city map (native InfoPrepareWalkerPreview and InfoPrepareWalkerPictures): the view
 * is moved so the walker's tile is at the canvas centre, the map is drawn with this walker alone, and the PREVIEW_WIDTH
 * by PREVIEW_HEIGHT pixels at the figure's corner are copied. The previous camera is restored and the map drawn again.
 * A figure that was not drawn leaves the crop empty.
 * @param {object} renderer city renderer with its canvas, camera, setCamera, draw, selectedWalker and selectedCorner
 * @param {{gridOffset: number}} walker walker record
 * @returns {HTMLCanvasElement} canvas of the crop
 */
export function captureWalkerStrip(renderer, walker) {
  const saved = { ...renderer.camera };
  const out = el("canvas", { width: PREVIEW_WIDTH, height: PREVIEW_HEIGHT });
  try {
    renderer.setCamera(walker.gridOffset % GRID_SIZE, Math.trunc(walker.gridOffset / GRID_SIZE));
    renderer.selectedWalker = walker;
    renderer.selectedCorner = null;
    renderer.draw();
    if (renderer.selectedCorner) {
      const origin = captureOrigin(renderer.selectedCorner);
      out.getContext("2d").drawImage(renderer.canvas, origin.x, origin.y, PREVIEW_WIDTH, PREVIEW_HEIGHT,
        0, 0, PREVIEW_WIDTH, PREVIEW_HEIGHT);
    }
  } finally {
    renderer.selectedWalker = null;
    renderer.setCamera(saved.x, saved.y);
    renderer.draw();
  }
  return out;
}

/**
 * Walker picture inside a list box at (x, y) of the window (native preview of InfoDrawWalkerList): with the city
 * renderer, the crop of the rendered city map at the walker (captureWalkerStrip). Without a renderer the walker's sprite
 * is drawn unscaled, centred horizontally and aligned to the bottom of the strip. The strip clips what does not fit.
 * A missing image leaves the strip empty.
 * @param {object} context game context with the image tags, runtime images and sprites
 * @param {object} walker walker record
 * @param {number} x left of the strip in window pixels
 * @param {number} y top of the strip in window pixels
 * @param {number} [orientation] city orientation
 * @param {Function} [onClick] click handler of the strip
 * @param {object | null} [renderer] city renderer the crop is taken from
 * @returns {Promise<object>} the placed strip
 */
export async function walkerPreviewNode(context, walker, x, y, orientation = 0, onClick = null, renderer = null) {
  const strip = el("div", { class: "walker-preview-strip" });
  strip.style.overflow = "hidden";
  if (renderer?.canvas) {
    strip.append(captureWalkerStrip(renderer, walker));
    if (onClick) strip.addEventListener("click", onClick);
    return place(strip, x, y, PREVIEW_WIDTH, PREVIEW_HEIGHT);
  }
  const picture = el("img", { alt: "", class: "walker-preview" });
  picture.style.position = "absolute";
  picture.style.maxWidth = "none";
  picture.style.maxHeight = "none";
  const location = locateRuntimeImage(context.runtimeImages ?? [], walkerRuntimeId(context, walker, orientation));
  if (location) {
    const decoded = await context.sprites.decode(location.library, location.imageIndex);
    picture.src = (await context.sprites.imageUrl(location.library, location.imageIndex)) ?? "";
    if (decoded) {
      picture.style.width = `${decoded.width}px`;
      picture.style.height = `${decoded.height}px`;
      picture.style.left = `${Math.floor(PREVIEW_WIDTH / 2) - Math.floor(decoded.width / 2)}px`;
      picture.style.top = `${PREVIEW_HEIGHT - decoded.height}px`;
    }
  }
  strip.append(picture);
  if (onClick) strip.addEventListener("click", onClick);
  return place(strip, x, y, PREVIEW_WIDTH, PREVIEW_HEIGHT);
}
