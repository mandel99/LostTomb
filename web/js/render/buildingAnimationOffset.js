/**
 * Frame choice of the animated building images. Port of BuildingAnimationOffset (game/rendering/BuildingAnimationOffset.c):
 * for the main tile of a building whose base image is animated, it decides whether the animation runs and returns the
 * frame number (1 and up) that the draw step adds to the base image; 0 means "draw no animation".
 *
 * The gating reads the building record (workers, stored loads, show days, ...), the building model (laborers) and a few
 * map queries that the caller supplies as hooks. The sprite byte of the tile (frame number, reverse bit) lives in the
 * caller's `sprites` array, as the native `c->sprites`.
 */
import { BuildingType } from "../sim/buildMenu.js";

/** Mask of the frame number in a sprite byte. */
const SPRITE_FRAME_MASK = 127;
/** Radius of the water check of a well (the native call passes 2). */
const WELL_WATER_RADIUS = 2;
/** Results of the house-water query of a well (MapHousesWaterInRadius): no house lacks water, or the area is empty. */
const HOUSES_WATERED = 1;
const NO_HOUSES = 2;
/** Boat order bits of a shipwright: the order kind in the top nibble (4096 is a boat order), the boat type below. */
const ORDER_KIND_MASK = 61440;
const ORDER_KIND_BOAT = 4096;
const ORDER_TYPE_MASK = 4095;
/** Walker type of the fishing boat that a shipwright may build while its storage is empty (WalkerTypeIds.h). */
const FISHING_BOAT_ORDER = 25;
/** Monument stage of a finished lighthouse (BuildingAnimationOffset.c). */
const LIGHTHOUSE_FINISHED_STAGE = 9;

/** Building types that animate only while they hold a stored load (SpecialType in the native file). */
const LOAD_GATED_TYPES = new Set([
  BuildingType.SenetHouse, BuildingType.Mortuary, BuildingType.ScribalSchool, BuildingType.Library, BuildingType.Shipwright,
  BuildingType.Jeweler, BuildingType.CarpentersGuild, BuildingType.BricklayersGuild, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace, BuildingType.CattleRanch, BuildingType.PapyrusMaker,
  BuildingType.Brickworks, BuildingType.ChariotMaker, BuildingType.Zoo, BuildingType.ArtisansGuild, BuildingType.LampMaker,
  BuildingType.PaintMaker,
]);

/** Building types that animate while they have workers (ListedWorkerType in the native file). */
const WORKER_GATED_TYPES = new Set([
  BuildingType.PoliceStation, BuildingType.ArchitectPost, BuildingType.Bazaar, BuildingType.BazaarUp,
  BuildingType.StorageYard, BuildingType.StorageYardUp, BuildingType.Dock, BuildingType.DockUp, BuildingType.GoldMine,
  BuildingType.CopperMine, BuildingType.GemstoneMine, BuildingType.StoneQuarry, BuildingType.SandstoneQuarry,
  BuildingType.LimestoneQuarry, BuildingType.GraniteQuarry, BuildingType.WoodCutter, BuildingType.ClayPit,
  BuildingType.Conservatory, BuildingType.DanceSchool, BuildingType.JugglerSchool, BuildingType.BullfightSchool,
  BuildingType.Granary, BuildingType.GranaryUp,
]);

/**
 * Tells whether a type is in the native SpecialType set: the workshop range Brewery to Potter and the listed guilds,
 * schools and palaces.
 * @param {number} type building type
 * @returns {boolean} true for the types that need a stored load to animate
 */
export function isLoadGatedType(type) {
  return (type >= BuildingType.Brewery && type <= BuildingType.Potter) || LOAD_GATED_TYPES.has(type);
}

/**
 * Context of one frame decision.
 * @typedef {Object} AnimationOffsetContext
 * @property {Uint16Array} buildingIds building id per grid cell
 * @property {Uint8Array} sprites sprite byte per grid cell (frame number and reverse bit)
 * @property {Array<Object>} buildings building records by id
 * @property {(image: number) => ({sprites: number, speed: number, canReverse: boolean}|null|undefined)} record animation record of a runtime image
 * @property {(speed: number) => boolean} shouldAdvance whether an animation speed slot is due this frame
 * @property {(sprite: number, record: Object, due: boolean) => number} advance sprite byte step (advanceSpriteFrame)
 * @property {(type: number) => number} laborers laborers of a building type from the building model
 * @property {(id: number) => boolean} isFloodplainFarm farm with an active occupant on floodplain
 * @property {(id: number, radius: number) => number} housesWaterInRadius MapHousesWaterInRadius (0 dry house, 1 watered, 2 none)
 * @property {(id: number) => boolean} isPalace BuildingStoresTreasuryFunds
 * @property {(id: number) => number} mainBuilding BuildingMainPartId
 * @property {boolean} [cheatAllowAll] the allow-all cheat (off unless set)
 */

/**
 * Advances the sprite byte of a tile (AdvanceSprite). A speed slot that is not due keeps the stored byte and returns
 * its frame; a due slot stores the next byte and returns its frame.
 * @param {AnimationOffsetContext} c context
 * @param {number} image runtime image id of the tile
 * @param {number} tile grid index of the tile
 * @param {number} sprite the tile's current sprite byte
 * @returns {number} the frame number
 */
function advanceSprite(c, image, tile, sprite) {
  const record = c.record(image);
  if (!record) return sprite & SPRITE_FRAME_MASK;
  if (!c.shouldAdvance(record.speed)) return sprite & SPRITE_FRAME_MASK;
  const next = c.advance(sprite, record, true);
  c.sprites[tile] = next;
  return next & SPRITE_FRAME_MASK;
}

/**
 * Advances only while the building has workers (WorkersThenAdvance).
 * @param {AnimationOffsetContext} c context
 * @param {number} workers workers of the building
 * @param {number} image runtime image id
 * @param {number} tile grid index
 * @param {number} sprite sprite byte
 * @returns {number} the frame number, or 0
 */
function workersThenAdvance(c, workers, image, tile, sprite) {
  return workers > 0 ? advanceSprite(c, image, tile, sprite) : 0;
}

/**
 * Whether a shipwright with an empty store may still animate: it holds a boat order for a fishing boat.
 * @param {{boatOrder?: number}} b shipwright record
 * @returns {boolean} true for a fishing boat order
 */
function shipwrightAllowsEmpty(b) {
  const order = (b.boatOrder ?? 0) & 65535;
  return (order & ORDER_KIND_MASK) === ORDER_KIND_BOAT && (order & ORDER_TYPE_MASK) === FISHING_BOAT_ORDER;
}

/**
 * Returns the animation frame of a building tile (BuildingAnimationOffset,.
 * @param {AnimationOffsetContext} c context
 * @param {number} image runtime image id of the tile's base image
 * @param {number} tile grid index of the tile
 * @returns {number} the frame number to draw (1 and up), or 0 for no animation
 */
export function buildingAnimationOffset(c, image, tile) {
  const buildingId = c.buildingIds[tile];
  const sprite = c.sprites[tile];
  if (buildingId === 0) return advanceSprite(c, image, tile, sprite);
  const b = c.buildings[buildingId];
  if (!b) return 0;
  const workers = b.numWorkers ?? 0;
  if (c.isFloodplainFarm(buildingId)) return workersThenAdvance(c, workers, image, tile, sprite);
  const type = b.buildingType;
  if (type === BuildingType.LampMaker) {
    return workers > 0 && (b.storedAmount ?? 0) > 0 && (b.secondaryInputStock ?? 0) > 0 ? advanceSprite(c, image, tile, sprite) : 0;
  }
  if (type === BuildingType.Well) {
    const water = c.housesWaterInRadius(buildingId, WELL_WATER_RADIUS);
    return water === HOUSES_WATERED || water === NO_HOUSES ? 0 : 1;
  }
  if (type === BuildingType.WaterSupply || type === BuildingType.WaterLift) {
    return workers > 0 && (b.waterAccessState ?? 0) !== 0 ? advanceSprite(c, image, tile, sprite) : 0;
  }
  const palace = c.isPalace(buildingId);
  if (!palace && isLoadGatedType(type)) {
    if (c.cheatAllowAll) return workersThenAdvance(c, workers, image, tile, sprite);
    const allowEmpty = type === BuildingType.Shipwright && shipwrightAllowsEmpty(b);
    const stored = b.storedAmount ?? 0;
    if (stored <= 0 && !allowEmpty) return 0;
    if ((type === BuildingType.Brickworks || type === BuildingType.Zoo) && (b.secondaryInputStock ?? 0) <= 0) return 0;
    return workersThenAdvance(c, workers, image, tile, sprite);
  }
  if (WORKER_GATED_TYPES.has(type)) return workersThenAdvance(c, workers, image, tile, sprite);
  if (type === BuildingType.SenetHouse || (type === BuildingType.Zoo && palace)) {
    return workersThenAdvance(c, workers, image, tile, sprite);
  }
  if (type === BuildingType.Booth || type === BuildingType.Bandstand || type === BuildingType.Pavilion) {
    const main = c.buildings[c.mainBuilding(buildingId)];
    if (!main || (main.numWorkers ?? 0) <= 0) return 0;
    let show;
    if (type === BuildingType.Booth) show = main.jugglerShowDays;
    else if (type === BuildingType.Bandstand) show = main.musicianShowDays;
    else show = main.templeUpgrade;
    return (show ?? 0) !== 0 ? advanceSprite(c, image, tile, sprite) : 0;
  }
  if (type === BuildingType.Sphinx) return advanceSprite(c, image, tile, sprite);
  if (type === BuildingType.Lighthouse) {
    return b.monumentStage === LIGHTHOUSE_FINISHED_STAGE ? advanceSprite(c, image, tile, sprite) : 0;
  }
  if (workers > 0 || c.laborers(type) === 0) return advanceSprite(c, image, tile, sprite);
  return 0;
}
