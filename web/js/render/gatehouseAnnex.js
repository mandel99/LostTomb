/**
 * Annex of the upgraded gatehouse: the statue and the god picture drawn on top of a GatehouseUp building (native
 * game/rendering/TempleAnnexDraw.c TempleComplexDrawAnnex, called by CityTop DrawDetail for an unanimated GatehouseUp
 * tile with the draw edge bit). The god is the patron god, else the local god, else the first god; the part order,
 * the part offsets and the god image groups are the gate tables of game/building/TempleImageTables.c.
 */
import { DIAMOND_LEFT, DIAMOND_TOP, MAP_SIDE } from "./cityGeometry.js";
import { WalkerDirection } from "../sim/walkers.js";
import { BuildingState } from "../sim/cityState.js";

/** Image group of the statue pictures (native ImageGroupStatueAnimation). */
const STATUE_GROUP = 489;
/** Image group of the annex picture per god, Osiris first (native gateGods). */
const GATE_GODS = Object.freeze([486, 482, 485, 483, 484]);
/** Part order per facing, four parts each (native gateOrder). */
const GATE_ORDER = Object.freeze([
  [0, 1, 2, 3], [0, 1, 2, 3], [0, 2, 1, 3], [3, 1, 2, 0], [3, 2, 1, 0], [3, 2, 1, 0], [3, 1, 2, 0], [0, 2, 1, 3],
]);
/** Gate parts {onRoad, size, dy, dx} (native gateParts). */
const GATE_PARTS = Object.freeze([
  Object.freeze({ onRoad: 0, size: 2, dy: 0, dx: 0 }), Object.freeze({ onRoad: 1, size: 1, dy: 2, dx: 0 }),
  Object.freeze({ onRoad: 1, size: 1, dy: 2, dx: 1 }), Object.freeze({ onRoad: 0, size: 2, dy: 3, dx: 0 }),
]);
/** God status values (native GodStatusLocal and GodStatusPatron). */
const GOD_STATUS_LOCAL = 1;
const GOD_STATUS_PATRON = 2;
/** Tint word of a building deleted by the player (native TempleComplexDrawAnnex, the 5-6-5 mask of the demolition colour). */
const DELETED_TINT = 63587;
/** Number of gods and the first god (native Osiris). */
const GOD_COUNT = 5;
/** Facings of the native directions that draw the flipped picture. */
const FLIPPED_FACINGS = new Set([WalkerDirection.top, WalkerDirection.bottomRight, WalkerDirection.bottom, WalkerDirection.topLeft]);

/**
 * First god with a status (native CityGodWithStatus).
 * @param {ArrayLike<number>} statuses god status per god
 * @param {number} status wanted status
 * @returns {number} the god, or -1
 */
function godWithStatus(statuses, status) {
  for (let god = 0; god < GOD_COUNT; god++) if (statuses[god] === status) return god;
  return -1;
}

/**
 * Draws the two annex pictures of a gatehouse (native TempleComplexDrawAnnex).
 * @param {{tileCentre: Function, groupRuntimeId: Function, drawRuntimeImage: Function, orientation: number}} renderer city renderer
 * @param {{x: number, y: number, orientation?: number, state?: number}} building GatehouseUp record (map tile, direction byte, state)
 * @param {ArrayLike<number>} godStatuses god status per god
 * @param {number} gridStart grid index of the map's first tile
 * @returns {void}
 */
export function drawGatehouseAnnex(renderer, building, godStatuses, gridStart) {
  let god = godWithStatus(godStatuses, GOD_STATUS_PATRON);
  if (god < 0) {
    god = godWithStatus(godStatuses, GOD_STATUS_LOCAL);
    if (god < 0) god = 0;
  }
  const statue = renderer.groupRuntimeId(STATUE_GROUP);
  const godPicture = renderer.groupRuntimeId(GATE_GODS[god]);
  const direction = building.orientation ?? 0;
  const mapOrientation = renderer.orientation * 2;
  let facing = direction + mapOrientation;
  if (facing > 7) facing -= 8;
  const flipped = FLIPPED_FACINGS.has(facing);
  const flip = flipped ? 1 : 0;
  const shiftX = flipped ? -1 : 12;
  const shiftY = flipped ? -65 : -64;
  const gridX = gridStart % MAP_SIDE;
  const gridY = Math.floor(gridStart / MAP_SIDE);
  for (let slot = 2; slot <= 3; slot++) {
    const part = GATE_PARTS[GATE_ORDER[facing][slot]];
    let tileX = building.x;
    let tileY = building.y;
    if (direction === WalkerDirection.top) {
      tileX += part.dx;
      tileY += part.dy;
    } else if (direction === WalkerDirection.topRight) {
      tileX += part.dy;
      tileY += part.dx;
    }
    let image;
    let offsetX = 0;
    let offsetY = 0;
    if (slot === 2) {
      if (statue === null) continue;
      image = statue + flip;
      offsetX = shiftX;
      offsetY = shiftY;
    } else {
      const delta = part.size - 1;
      if (mapOrientation === 2) tileX += delta;
      else if (mapOrientation === 4) {
        tileX += delta;
        tileY += delta;
      } else if (mapOrientation !== 0) tileY += delta;
      if (godPicture === null) continue;
      image = godPicture + flip;
    }
    const { sx, sy } = renderer.tileCentre(tileX + gridX, tileY + gridY);
    // A building deleted by the player draws both pictures with the deleted tint, reset after each draw.
    renderer.tint = building.state === BuildingState.DeletedByPlayer ? DELETED_TINT : 0;
    renderer.drawRuntimeImage(image, sx - DIAMOND_LEFT + offsetX, sy - DIAMOND_TOP + offsetY);
    renderer.tint = 0;
  }
}
