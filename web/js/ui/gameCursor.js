/**
 * The mouse cursors of the game (native ApplicationWindowCreate cursor load, CursorSelect in
 * game/runtime/CursorSelection.c and the cursor block of the game frame, GameFrameUpdateCursor in
 * game/runtime/GameFrameLive.c). The cursor pictures come from the resources of Pharaoh.exe in the game folder; the
 * selected one becomes the CSS cursor of the whole page, as the native window shows its selected cursor everywhere.
 */
import { readExeCursors } from "../assets/cursorResources.js";
import { FormationLayout } from "../sim/military/formationIds.js";
import { SOLDIER_TYPES } from "../sim/military/soldiers.js";
import { BuildingType } from "../sim/buildMenu.js";

/** Cursor selectors of the game frame (CursorSelector of CursorSelection.h, named by their cursor picture). */
export const CursorSelector = Object.freeze({
  normal: 0,
  personDirection: 1,
  clearLand: 2,
  boat: 3,
  boatFigureA: 4,
  boatFigureB: 5,
  boatDownA: 6,
  boatDownB: 7,
  sword: 8,
  bow: 9,
  cart: 10,
  particlesA: 11,
  particlesB: 12,
  particlesC: 13,
  particlesD: 14,
  combat: 15,
  boatHorizontal: 16,
  boatRight: 17,
  boatBrush: 18,
});

/**
 * Cursor resource id of each selector (nativeCursorBySelector of CursorSelection.c with the resource ids of
 * ApplicationWindow.c cursorResources).
 */
const RESOURCE_OF_SELECTOR = Object.freeze([
  102, 150, 130, 142, 144, 145, 146, 147, 136, 148, 149, 152, 153, 154, 155, 156, 157, 159, 160,
]);

/** CSS property and root class that carry the selected cursor (css/main.css). */
const CURSOR_PROPERTY = "--game-cursor";
const CURSOR_CLASS = "game-cursor";

/** CSS cursor values by selector, filled by installGameCursors, and the selector shown now. */
const cursorValues = [];
let current = -1;

/**
 * Turns a decoded cursor into a CSS cursor value with its hot spot.
 * @param {{hotX: number, hotY: number, width: number, height: number, pixels: Uint8ClampedArray}} cursor decoded cursor
 * @returns {string} the CSS cursor value
 */
function cssCursor(cursor) {
  const canvas = document.createElement("canvas");
  canvas.width = cursor.width;
  canvas.height = cursor.height;
  canvas.getContext("2d").putImageData(new ImageData(cursor.pixels, cursor.width, cursor.height), 0, 0);
  return `url("${canvas.toDataURL("image/png")}") ${cursor.hotX} ${cursor.hotY}, auto`;
}

/**
 * Loads the cursors from Pharaoh.exe of the game folder and shows the normal cursor (native LoadNativeCursors, then
 * the default selector the window shows before the first frame). Without the executable the page keeps the browser
 * cursor.
 * @param {{tryReadBytes: (name: string) => Promise<ArrayBuffer | null>}} gameFolder the opened game folder
 * @returns {Promise<boolean>} true when the game cursors are installed
 */
export async function installGameCursors(gameFolder) {
  const bytes = await gameFolder.tryReadBytes("Pharaoh.exe");
  if (!bytes) return false;
  let cursors;
  try {
    cursors = readExeCursors(bytes);
  } catch (error) {
    console.warn("Pharaoh.exe cursors unreadable:", error.message);
    return false;
  }
  RESOURCE_OF_SELECTOR.forEach((id, selector) => {
    const cursor = cursors.get(id);
    cursorValues[selector] = cursor ? cssCursor(cursor) : null;
  });
  if (!cursorValues[CursorSelector.normal]) return false;
  current = -1;
  selectCursor(CursorSelector.normal);
  document.documentElement.classList.add(CURSOR_CLASS);
  return true;
}

/**
 * Shows the cursor of a selector (native CursorSelect): a selector out of the table shows the normal cursor.
 * @param {number} selector CursorSelector value
 * @returns {void}
 */
export function selectCursor(selector) {
  const chosen = selector >= 0 && selector < RESOURCE_OF_SELECTOR.length ? selector : CursorSelector.normal;
  if (chosen === current) return;
  const value = cursorValues[chosen];
  if (!value) return;
  current = chosen;
  document.documentElement.style.setProperty(CURSOR_PROPERTY, value);
}

/** Windows of the game frame that choose their own cursor (native window ids read by GameFrameUpdateCursor). */
export const CursorWindow = Object.freeze({ other: 0, city: 1, legionCommand: 2, fortLegionCommand: 3 });

/** Cursor of each layout of a legion without a fighter under the mouse (GameFrameUpdateCursor). */
const LAYOUT_CURSOR = new Map([
  [FormationLayout.TightLine, CursorSelector.particlesA],
  [FormationLayout.TightLineTurned, CursorSelector.particlesB],
  [FormationLayout.LooseLine, CursorSelector.particlesC],
  [FormationLayout.LooseLineTurned, CursorSelector.particlesD],
  [FormationLayout.Charge, CursorSelector.combat],
]);

/**
 * Chooses the cursor of the game frame (native GameFrameUpdateCursor): the legion command shows the sword for
 * infantry or the bow for other legions over a fighter, else the cursor of the legion layout; the fort legion command
 * shows the cart; the city shows the clear land cursor while that tool is active; every other window the normal one.
 * The transport and warship command windows choose their cursors in shipCursorSelector (sim/military/shipCommands.js).
 * @param {{window: number, formation?: {walkerType?: number, layout?: number} | null, fighterId?: number,
 *   tool?: number | null}} frame the window in front, the selected legion, the fighter under the mouse and the tool
 * @returns {number} CursorSelector value
 */
export function frameCursorSelector(frame) {
  switch (frame.window) {
    case CursorWindow.legionCommand:
      if (frame.fighterId) return frame.formation?.walkerType === SOLDIER_TYPES.infantry ? CursorSelector.sword : CursorSelector.bow;
      return LAYOUT_CURSOR.get(frame.formation?.layout) ?? CursorSelector.personDirection;
    case CursorWindow.fortLegionCommand:
      return CursorSelector.cart;
    case CursorWindow.city:
      return frame.tool === BuildingType.ClearLand ? CursorSelector.clearLand : CursorSelector.normal;
    default:
      return CursorSelector.normal;
  }
}
