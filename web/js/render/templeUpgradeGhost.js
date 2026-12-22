/**
 * Construction preview of a temple complex altar or oracle (native TempleUpgradeDrawPreviewLive of
 * game/monuments/PlacementPreviewLive.c with the tables of game/platform/WindowsCityConstruction.c). A placement the
 * commit would refuse (no complex, the cursor off the complex, an unfinished complex, the upgrade already present, the
 * treasury at its credit limit) shows nine red mask tiles; otherwise the upgrade picture is drawn in the valid colour on
 * the complex part whose picture is the altar's or the oracle's part.
 */
import { MAP_SIDE, gridIndex, gridTileOfMap } from "./cityGeometry.js";
import { drawMaskDiamond } from "./constructionGhost.js";
import { PIXEL_OFFSETS } from "./sphinxGhost.js";
import { BuildingType } from "../sim/buildMenu.js";
import { followLink } from "../sim/fire.js";

/** Mask tiles of the refused preview (native ghostFootprintCounts[3]). */
const SAMPLE_COUNT = 9;
/** Tile pixel halves. */
const TILE_HALF_WIDTH = 30;
const TILE_HALF_HEIGHT = 15;
/** Tint of the valid ghost (RGB565). */
const VALID_TINT = 8163;
/** Treasury at or below which the preview is refused. */
const CREDIT_LIMIT_TREASURY = -5000;
/** Part groups the altar and the oracle replace, and the upgrade group (native groups 571, 570 and 575). */
const ALTAR_PART_GROUP = 571;
const ORACLE_PART_GROUP = 570;
const UPGRADE_GROUP = 575;
/** Upgrade bits of the altar and the oracle on the complex record. */
const ALTAR_UPGRADE = 1;
const ORACLE_UPGRADE = 2;
/** Upgrades a finished complex has. */
const FINISHED_UPGRADES = 2;
/** The views whose top tile of a part lies two tiles on in x, in y or both (native OrientationRight, Bottom, Left). */
const VIEW_RIGHT = 2;
const VIEW_BOTTOM = 4;
const VIEW_LEFT = 6;

/**
 * Whether the preview of an upgrade is refused (the native bad flag).
 * @param {Object} state city state with buildings and city
 * @param {number} id first part of the building under the cursor
 * @param {number} tool TempleComplexAltar or TempleComplexOracle
 * @returns {boolean} true when the masks are drawn
 */
function refused(state, id, tool) {
  const city = state.city;
  const type = state.buildings[id]?.buildingType ?? 0;
  const upgrade = tool === BuildingType.TempleComplexAltar ? ALTAR_UPGRADE : ORACLE_UPGRADE;
  return !city.templeComplexPlaced
    || type < BuildingType.TempleComplexOsiris || type > BuildingType.TempleComplexBast
    || (city.templeComplexUpgrades ?? 0) < FINISHED_UPGRADES
    || ((state.buildings[city.templeComplexBuildingId]?.templeUpgrade ?? 0) & upgrade) !== 0
    || (city.treasury ?? 0) <= CREDIT_LIMIT_TREASURY;
}

/**
 * Draws the altar or oracle preview at the cursor tile.
 * @param {CanvasRenderingContext2D} ctx target context
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawFootprintImage: Function, viewTurn: number, tint: number}} renderer city renderer
 * @param {Object} state city state with buildings, city and gridStart
 * @param {{images: ArrayLike<number>, buildingIds: ArrayLike<number>}} grids city grids
 * @param {{x: number, y: number}} anchor cursor tile (grid coordinates)
 * @param {number} tool TempleComplexAltar or TempleComplexOracle
 * @returns {void}
 */
export function drawTempleUpgradeGhost(ctx, renderer, state, grids, anchor, tool) {
  const view = renderer.viewTurn * 2;
  let id = followLink(state.buildings, grids.buildingIds[gridIndex(anchor.x, anchor.y)] ?? 0);
  if (refused(state, id, tool)) {
    const { sx, sy } = renderer.tileCentre(anchor.x, anchor.y);
    for (let i = 0; i < SAMPLE_COUNT; i++) {
      drawMaskDiamond(ctx, sx + PIXEL_OFFSETS[i][0], sy + PIXEL_OFFSETS[i][1], false);
    }
    renderer.tint = 0;
    return;
  }
  const xOffset = view === VIEW_RIGHT || view === VIEW_BOTTOM ? 2 : 0;
  const yOffset = view === VIEW_BOTTOM || view === VIEW_LEFT ? 2 : 0;
  const base = renderer.groupRuntimeId(tool === BuildingType.TempleComplexAltar ? ALTAR_PART_GROUP : ORACLE_PART_GROUP);
  const upgrade = renderer.groupRuntimeId(UPGRADE_GROUP);
  if (base === null || upgrade === null) return;
  const spriteOffset = tool === BuildingType.TempleComplexAltar ? 2 : 0;
  renderer.tint = VALID_TINT;
  while (id) {
    const b = state.buildings[id];
    const tile = gridTileOfMap(b.x, b.y, state.gridStart ?? 0);
    const image = grids.images[tile.y * MAP_SIDE + tile.x];
    if (image === base || image === base + 3) {
      const { sx, sy } = renderer.tileCentre(tile.x + xOffset, tile.y + yOffset);
      renderer.drawFootprintImage(upgrade + spriteOffset + (image !== base ? 1 : 0), sx - TILE_HALF_WIDTH, sy - TILE_HALF_HEIGHT);
      break;
    }
    id = b.nextPartBuildingId ?? 0;
  }
  renderer.tint = 0;
}
