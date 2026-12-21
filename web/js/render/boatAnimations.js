/**
 * Building animations that depend on the boat or ship of the building: water lift, dock, shipwright and fishing wharf.
 * Port of the matching branches of DetailAnimation (game/rendering/CityTop.c) and of BuildingDrawShipwrightAnimation and
 * BuildingDrawFishingWharfAnimation (game/rendering/BuildingAnimations.c). Each function returns the sprite to draw as a
 * runtime image id plus its offset from the tile's top-left corner; the caller subtracts the sprite's own offset.
 */
import { BuildingType } from "../sim/buildMenu.js";

/** Native tile half width and half height in pixels (CityViewState tileHalfWidth, tileHalfHeight). */
const TILE_HALF_WIDTH = 29;
const TILE_HALF_HEIGHT = 15;

/** Image groups of the native image collection. */
const Group = Object.freeze({
  fishingWharf: 515, shipwrightBase: 523, dockBase: 546, waterLiftBase: 547,
  waterLiftFirst: 578, waterLiftSecond: 579, waterLiftThird: 580, waterLiftFourth: 581,
  shipwrightAnimation: 622, fishingWharfBoat: 623, shipwrightTransport: 629, shipwrightFishing: 631,
  dockIdle: 632, dockDocked: 633,
});

/** Water lift sprite groups and offsets per view (native switch on (image - first image) and 3). */
const WATER_LIFT_PLACES = Object.freeze([
  { group: Group.waterLiftFirst, px: 4, py: 0 },
  { group: Group.waterLiftSecond, px: 3, py: -2 },
  { group: Group.waterLiftThird, px: 12, py: 0 },
  { group: Group.waterLiftFourth, px: 15, py: 6 },
]);
/** Dock sprite offsets, two values per view (native offsets table; views 4 to 7 are the docked ships). */
const DOCK_OFFSETS = Object.freeze([132, -7, 115, 25, 60, 20, 49, -4, 152, -13, 123, 16, 65, 14, 38, -12]);
/** Shipwright sprite offsets per view. */
const SHIPWRIGHT_PLACES = Object.freeze([{ x: 110, y: 20 }, { x: 85, y: 20 }, { x: 85, y: 20 }, { x: 100, y: 10 }]);
/** Fishing wharf sprite offsets per view; views 4 to 7 repeat 0 to 3 while the boat unloads. */
const WHARF_PLACES = Object.freeze([
  { x: 75, y: 10 }, { x: 78, y: 7 }, { x: 62, y: 18 }, { x: 48, y: 8 },
  { x: 75, y: 10 }, { x: 78, y: 7 }, { x: 62, y: 18 }, { x: 48, y: 8 },
]);
/** Holder kinds of a shipwright's boatWalkerId: the top nibble selects a walker type or a walker id (native masks). */
const HOLDER_ID_MASK = 4095;
const HOLDER_KIND_MASK = 61440;
const HOLDER_WALKER_TYPE = 4096;
const HOLDER_WALKER_ID = 8192;
/** Walker type ids the shipwright animation reads (WalkerTypeIds.h FishingBoat, Transport). */
const FISHING_BOAT_TYPE = 25;
const TRANSPORT_TYPE = 77;
/** Walker state alive and the dying action (WalkerStateIds.h, WalkerMotionIds.h). */
const WALKER_ALIVE = 1;
const ACTION_DYING = 4;
/** Boat actions: trade ship docked and fishing boat unloading. */
const TRADE_SHIP_DOCKED = 10;
const FISHING_BOAT_UNLOADING = 12;
/** Most dock frames drawn while a ship is docked. */
const DOCKED_FRAME_LIMIT = 20;

/**
 * Tells whether a building type has a boat-dependent animation branch.
 * @param {number} type building type
 * @returns {boolean} true for water lifts, docks, shipwrights and fishing wharves
 */
export function hasBoatAnimation(type) {
  return type === BuildingType.WaterLift || type === BuildingType.Dock || type === BuildingType.DockUp ||
    type === BuildingType.Shipwright || type === BuildingType.FishingWharf;
}

/**
 * Returns the sprite of a boat-dependent animation.
 * @param {Object} c lookup context
 * @param {number} c.type building type
 * @param {number} c.image runtime image id of the tile's base image
 * @param {number} c.frame animation frame (1 and up)
 * @param {number} c.boatWalkerId the building's boatWalkerId field
 * @param {(group: number) => (number|null)} c.first runtime image id of the first image of a group, null when unknown
 * @param {Array<Object>} c.walkers walker records by id
 * @returns {{image: number, dx: number, dy: number} | null} the sprite and its offset, or null for nothing to draw
 */
export function boatAnimationSprite(c) {
  const base = (group) => c.first(group);
  switch (c.type) {
    case BuildingType.WaterLift: {
      const origin = base(Group.waterLiftBase);
      const sprites = origin === null ? null : WATER_LIFT_PLACES[(c.image - origin) & 3];
      const first = sprites ? base(sprites.group) : null;
      if (first === null) return null;
      return { image: first - 1 + c.frame, dx: sprites.px - 8 + TILE_HALF_WIDTH * 2, dy: sprites.py + TILE_HALF_HEIGHT };
    }
    case BuildingType.Dock:
    case BuildingType.DockUp: {
      const origin = base(Group.dockBase);
      if (origin === null) return null;
      let view = (c.image - origin) & 3;
      const chosen = (view - 1) & 3;
      let group = Group.dockIdle;
      let frame = c.frame;
      const ship = c.boatWalkerId !== 0 ? c.walkers[c.boatWalkerId] : null;
      if (ship && ship.actionState === TRADE_SHIP_DOCKED) {
        view += 4;
        group = Group.dockDocked;
        if (frame > DOCKED_FRAME_LIMIT) frame = DOCKED_FRAME_LIMIT;
      }
      const first = base(group);
      if (first === null) return null;
      return { image: first + chosen - 4 + frame * 4, dx: DOCK_OFFSETS[view * 2], dy: DOCK_OFFSETS[view * 2 + 1] };
    }
    case BuildingType.Shipwright: {
      const holder = c.boatWalkerId & 65535;
      if (holder === 0) return null;
      const kind = holder & HOLDER_KIND_MASK;
      const id = holder & HOLDER_ID_MASK;
      let group = Group.shipwrightAnimation;
      if (kind === HOLDER_WALKER_TYPE) {
        if (id === FISHING_BOAT_TYPE) group = Group.shipwrightFishing;
        else if (id === TRANSPORT_TYPE) group = Group.shipwrightTransport;
      } else if (kind === HOLDER_WALKER_ID) {
        const walker = c.walkers[id];
        if (!walker || walker.state !== WALKER_ALIVE || walker.actionState === ACTION_DYING) return null;
        if (walker.type === TRANSPORT_TYPE) group = Group.shipwrightTransport;
      }
      const origin = base(Group.shipwrightBase);
      const first = base(group);
      const place = origin === null ? null : SHIPWRIGHT_PLACES[c.image - origin];
      if (first === null || !place) return null;
      return { image: first - 1 + c.frame, dx: place.x, dy: place.y };
    }
    case BuildingType.FishingWharf: {
      const origin = base(Group.fishingWharf);
      if (origin === null) return null;
      let view = c.image - origin;
      const imageView = (view - 1) & 3;
      let group = Group.dockIdle;
      const boat = c.boatWalkerId << 16 >> 16;
      if (boat !== 0 && c.walkers[boat]?.actionState === FISHING_BOAT_UNLOADING) {
        group = Group.fishingWharfBoat;
        view += 4;
      }
      const first = base(group);
      const place = WHARF_PLACES[view];
      if (first === null || !place) return null;
      return { image: first + c.frame * 4 - 4 + imageView, dx: place.x, dy: place.y };
    }
    default:
      return null;
  }
}
