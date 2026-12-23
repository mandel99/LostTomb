/**
 * Stage drawing of the monuments (native game/rendering/MonumentSpotDraw.c, ObeliskDraw.c and SunTempleDraw.c, called from
 * CityTop.c). The work spots, stage blocks and obelisk ground use the scene tables of monumentSceneData.js
 * through the registry of monumentRegistry.js. Each building is drawn once from its anchor tile by the city renderer's
 * monumentDraw hook, with the origin of the building's top-left diamond corner. Spot images use the native draw
 * position: the spot draw info already carries the sprite offset, and drawRuntimeImage takes the image's offset off
 * again as ImageDraw does.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { monumentSpotDrawInfo, MONUMENT_ANIM_VIEWS } from "../sim/monumentAnimation.js";
import { ROYAL_TOMB_SPOT_TABLE } from "../sim/monumentSceneData.js";
import { setLibraryPositionVariant } from "../sim/monumentRegistry.js";

/** Image groups of ImageGroups.h used by the monument draws. */
export const MonumentImageGroup = Object.freeze({
  foundation: 568, pyramidBricks: 752, abuSimbelStatueTopFirst: 826, abuSimbelStatueTopSecond: 827,
});
/**
 * Built statue part offsets of the Abu Simbel complex, one row per part: [view 0 x, view 0 y, view 3 x, view 3 y]
 * (native AbuSimbelDrawBuiltParts table of twelve parts).
 */
const ABU_SIMBEL_PART_OFFSETS = Object.freeze([
  [243, -99, -411, -247], [401, -178, -253, -171], [540, -244, -114, -101],
  [243, -159, -411, -307], [401, -238, -253, -231], [540, -304, -114, -161],
  [228, -269, -396, -417], [386, -348, -238, -341], [525, -414, -99, -271],
  [208, -384, -376, -532], [366, -463, -218, -456], [505, -529, -79, -386],
]);
/** Parts below this index take the first statue group; the rest take the second. */
const ABU_SIMBEL_FIRST_GROUP_PARTS = 6;

/** Work-spot counts of the fixed groups (native DrawWorkSpots call counts). */
const SPOT_COUNTS = Object.freeze({ sphinx: 22, sunTemple: 13, library: 27, abuSimbel: 56, caesareum: 27, lighthouse: 15 });
/** Obelisk spot and ground placement: small and large kinds (ObeliskDrawOverlay). */
const OBELISK_LAYOUT = Object.freeze({
  small: Object.freeze({ spots: 10, width: 1, dx: 90, dy: 18, step: 25 }),
  large: Object.freeze({ spots: 18, width: 6, dx: 152, dy: 14, step: 12.5 }),
});
/** Obelisk construction progress at which the ground stops and the stone rises (ObeliskDrawOverlay). */
const OBELISK_PROGRESS_DONE = 100;
const OBELISK_PROGRESS_RISE = 66;
const OBELISK_PROGRESS_START = 33;
/** Ground-column spacing of the obelisk and the fixed offset of the ground images (ObeliskDrawOverlay). */
const OBELISK_COLUMN_OFFSET = 60;
const OBELISK_LEVEL_HEIGHT = 60;
/** Sun temple block offsets from the building origin, one per block (SunTempleDrawStageBlocks). */
const SUN_TEMPLE_BLOCK_OFFSETS = Object.freeze([
  Object.freeze({ x: 60, y: -29 }), Object.freeze({ x: 187, y: -29 }),
  Object.freeze({ x: 82, y: -96 }), Object.freeze({ x: 170, y: -100 }),
]);
/** Block image index of the sun temple stage blocks from the foundation group's first image. */
const SUN_TEMPLE_BLOCK_IMAGE = 13;
/** Blocks drawn for each sun temple stage (SunTempleDrawStageBlocks). */
const SUN_TEMPLE_BLOCKS_BY_STAGE = Object.freeze({ 1: 1, 10: 1, 11: 1, 2: 2, 8: 2, 9: 2, 3: 3, 6: 3, 7: 3, 4: 4, 5: 4 });
/** Royal tomb bindings per table entry (RoyalTombDrawWorkSpots reads three bindings per table row). */
const ROYAL_TOMB_BINDINGS = 3;
/** Number of view directions of the map (MONUMENT_ANIM_VIEWS). */
const VIEWS = MONUMENT_ANIM_VIEWS;
/** Direction of a walker that has arrived (native WalkerDirectionArrived): the artisan of a tomb part is at work. */
const DIRECTION_ARRIVED = 8;
/** Sphinx parts that draw the work spots: the head end for the views 2 and 4, the tail end for the views 0 and 6. */
const SPHINX_SPOT_PARTS = Object.freeze([[2, 5], [0, 3], [0, 3], [2, 5]]);
/** Library part that draws the work spots, by view (native BaseExtras: subtypes 6, 5, 7 and 8). */
const LIBRARY_SPOT_PARTS = Object.freeze([6, 5, 7, 8]);

/**
 * Builds the draw context that monumentSpotDrawInfo reads: scripts, group first images and sprite offsets, looked up
 * lazily from the renderer. Missing groups read as NaN, which the draw skips.
 * @param {Object} renderer city renderer (groupRuntimeId, spriteOffsetOf)
 * @param {Object} registry monument animation registry
 * @param {number} mapOrientation native map orientation (renderer quarter turns times two)
 * @returns {{scripts: Array<Object>, groups: Object, images: Object, mapOrientation: number}} the draw context
 */
export function monumentDrawContext(renderer, registry, mapOrientation) {
  const groups = new Proxy({}, {
    get: (_target, key) => ({ firstImage: renderer.groupRuntimeId(Number(key)) ?? Number.NaN }),
  });
  const images = new Proxy({}, {
    get: (_target, key) => {
      if (key === "length") return Number.MAX_SAFE_INTEGER;
      const offset = renderer.spriteOffsetOf(Number(key));
      return { spriteOffsetX: offset.x, spriteOffsetY: offset.y };
    },
  });
  return { scripts: registry.scripts, groups, images, mapOrientation };
}

/**
 * Draws every work spot of one binding list at an origin (native DrawGroup): spots with image zero are skipped.
 * @param {Object} renderer city renderer
 * @param {Object} context draw context (see monumentDrawContext)
 * @param {Array<{spot: Object}>} bindings work-spot bindings
 * @param {number} count number of bindings to draw
 * @param {number} originX origin x in pixels
 * @param {number} originY origin y in pixels
 * @param {number} view view index of the spot positions
 * @returns {void}
 */
export function drawWorkSpots(renderer, context, bindings, count, originX, originY, view) {
  for (let i = 0; i < count && i < bindings.length; i++) {
    const info = monumentSpotDrawInfo(context, bindings[i].spot, view);
    if (!(info.image > 0)) continue;
    renderer.drawRuntimeImage(info.image, originX + info.x, originY + info.y);
  }
}

/**
 * Draws the built statue parts of an Abu Simbel complex on its anchor tile (native AbuSimbelDrawBuiltParts): every part
 * flagged on the root building is drawn at its offset, for the views 0 and 3 only. The part picture is the first of
 * its statue group plus the view's low bit.
 * @param {Object} renderer city renderer (groupRuntimeId, drawRuntimeImage)
 * @param {{abuSimbelBuiltParts?: Array<number | boolean>} | undefined} root root building record of the complex
 * @param {number} originX origin x of the building's top-left diamond corner, in backing-store pixels
 * @param {number} originY origin y of the building's top-left diamond corner, in backing-store pixels
 * @param {number} view map orientation halved
 * @returns {void}
 */
export function drawAbuSimbelBuiltParts(renderer, root, originX, originY, view) {
  if (!root?.abuSimbelBuiltParts || (view !== 0 && view !== 3)) return;
  const firstGroup = renderer.groupRuntimeId(MonumentImageGroup.abuSimbelStatueTopFirst);
  const secondGroup = renderer.groupRuntimeId(MonumentImageGroup.abuSimbelStatueTopSecond);
  for (let part = 0; part < ABU_SIMBEL_PART_OFFSETS.length; part++) {
    if (!root.abuSimbelBuiltParts[part]) continue;
    const first = part < ABU_SIMBEL_FIRST_GROUP_PARTS ? firstGroup : secondGroup;
    if (first === null || first === undefined) continue;
    const [zeroX, zeroY, threeX, threeY] = ABU_SIMBEL_PART_OFFSETS[part];
    const dx = view === 0 ? zeroX : threeX;
    const dy = view === 0 ? zeroY : threeY;
    renderer.drawRuntimeImage(first + (view & 1), originX + dx, originY + dy);
  }
}

/**
 * View index of a spot for a direction (native MonumentSpotGetDrawInfoForDirection): the direction less the map
 * orientation, wrapped into the four views.
 * @param {number} direction direction of the building (royalTombView)
 * @param {number} mapOrientation native map orientation
 * @returns {number} view index from 0 to MONUMENT_ANIM_VIEWS - 1
 */
export function directionView(direction, mapOrientation) {
  let view = direction - Math.trunc(mapOrientation / 2);
  if (view < 0) view += VIEWS;
  return view;
}

/**
 * Draws the sun temple stage blocks of a building (native SunTempleDrawStageBlocks).
 * @param {Object} renderer city renderer
 * @param {Object} record building record with monumentStage
 * @param {number} originX origin x in pixels
 * @param {number} originY origin y in pixels
 * @returns {void}
 */
export function drawSunTempleBlocks(renderer, record, originX, originY) {
  const count = SUN_TEMPLE_BLOCKS_BY_STAGE[record.monumentStage ?? 0] ?? 0;
  const first = renderer.groupRuntimeId(MonumentImageGroup.foundation);
  if (first === null) return;
  for (let i = 0; i < count; i++) {
    const offset = SUN_TEMPLE_BLOCK_OFFSETS[i];
    renderer.drawRuntimeImage(first + SUN_TEMPLE_BLOCK_IMAGE + (i & 1), originX + offset.x, originY + offset.y);
  }
}

/**
 * Draws the ground and the work spots of an obelisk (native ObeliskDrawOverlay). The ground rises with the
 * construction progress byte of the building (pyramidWorkPhase).
 * @param {Object} renderer city renderer
 * @param {Object} context draw context (see monumentDrawContext)
 * @param {Object} obelisks registry obelisk bindings {small, large}
 * @param {Object} record obelisk building record (buildingType, pyramidWorkPhase)
 * @param {number} originX origin x in pixels
 * @param {number} originY origin y in pixels
 * @returns {void}
 */
export function drawObelisk(renderer, context, obelisks, record, originX, originY) {
  const small = record.buildingType === BuildingType.SmallObelisk;
  const layout = small ? OBELISK_LAYOUT.small : OBELISK_LAYOUT.large;
  const progress = record.pyramidWorkPhase ?? 0;
  if (progress >= OBELISK_PROGRESS_DONE) return;
  let amount = 0;
  if (progress >= OBELISK_PROGRESS_RISE) amount = (OBELISK_PROGRESS_DONE - progress) * 3;
  else if (progress >= OBELISK_PROGRESS_START) amount = progress * 3 - 99;
  if (progress >= OBELISK_PROGRESS_START && amount > 100) amount = 100;
  const x = originX + layout.dx;
  const y = originY + layout.dy;
  const ground = renderer.groupRuntimeId(MonumentImageGroup.foundation);
  if (ground !== null) {
    let drawn = 0;
    for (let count = 0; drawn < amount; count++) {
      const column = count % 2 !== 0 ? layout.width : -OBELISK_COLUMN_OFFSET - layout.width;
      const rise = (Math.floor(count / 2) + 1) * OBELISK_LEVEL_HEIGHT + Math.floor(layout.width / 2);
      renderer.drawRuntimeImage(ground, x + column, y - rise);
      drawn += layout.step;
    }
  }
  const spots = small ? obelisks.small : obelisks.large;
  drawWorkSpots(renderer, context, spots, layout.spots, x, y, Math.trunc(context.mapOrientation / 2));
}

/**
 * Draws the work spots of a royal tomb chamber for its progress stage (native RoyalTombDrawWorkSpots).
 * @param {Object} renderer city renderer
 * @param {Object} context draw context (see monumentDrawContext)
 * @param {Array<Object>} royalTombBindings flat royal tomb bindings (75 entries)
 * @param {Object} record tomb building record (royalTombChamberKind, royalTombProgress, royalTombView)
 * @param {number} originX origin x in pixels
 * @param {number} originY origin y in pixels
 * @returns {void}
 */
export function drawRoyalTombSpots(renderer, context, royalTombBindings, record, originX, originY) {
  const table = ROYAL_TOMB_SPOT_TABLE[record.royalTombChamberKind] ?? -1;
  if (table < 0) return;
  const view = directionView(record.royalTombView ?? 0, context.mapOrientation);
  for (let i = 0; i < ROYAL_TOMB_BINDINGS; i++) {
    const binding = royalTombBindings[table * ROYAL_TOMB_BINDINGS + i];
    if (!binding || binding.tag !== (record.royalTombProgress ?? 0)) continue;
    drawWorkSpots(renderer, context, [binding], 1, originX, originY, view);
  }
}

/**
 * Draws the stage parts of the building on an anchor tile (native CityTop BaseExtras, and the Abu Simbel branch of
 * DrawBase): the sun temple blocks, the obelisk ground and the work spots of every monument group, each on the one part
 * that carries them in the view. Other parts and building types draw nothing: the mausoleum shows through its tile
 * pictures and the pyramid parts through pyramidDraw.js.
 * @param {Object} renderer city renderer
 * @param {{registry: Object, buildings?: Array<Object>, walkers?: Array<Object>, partId?: number}} monuments monument
 *   registry, the building and walker records and the record id of the part
 * @param {Object | null | undefined} record building record of the tile
 * @param {number} originX origin x of the building's top-left diamond corner, in backing-store pixels
 * @param {number} originY origin y of the building's top-left diamond corner, in backing-store pixels
 * @returns {void}
 */
export function drawMonumentStages(renderer, monuments, record, originX, originY) {
  if (!record || !monuments?.registry) return;
  const { registry } = monuments;
  const mapOrientation = renderer.orientation;
  const context = monumentDrawContext(renderer, registry, mapOrientation);
  const view = Math.trunc(mapOrientation / 2);
  const part = record.subtype ?? 0;
  switch (record.buildingType) {
    case BuildingType.SmallObelisk:
    case BuildingType.LargeObelisk:
      drawObelisk(renderer, context, registry.obelisks, record, originX, originY);
      return;
    case BuildingType.Sphinx:
      if (!SPHINX_SPOT_PARTS[view]?.includes(part)) return;
      drawWorkSpots(renderer, context, registry.sphinx, SPOT_COUNTS.sphinx, originX, originY, view);
      return;
    case BuildingType.SunTemple:
      if (part !== 0) return;
      drawSunTempleBlocks(renderer, record, originX, originY);
      drawWorkSpots(renderer, context, registry.sunTemple, SPOT_COUNTS.sunTemple, originX, originY, view);
      return;
    case BuildingType.AlexandriaLibrary:
      if (part !== LIBRARY_SPOT_PARTS[view]) return;
      setLibraryPositionVariant(registry, view & 1);
      drawWorkSpots(renderer, context, registry.library, SPOT_COUNTS.library, originX, originY, view);
      return;
    case BuildingType.AbuSimbel: {
      // Native CityTop DrawBase draws the built parts, then the work spots, only on part 0 for the views 0 and 4 and on
      // part 1 for the views 2 and 6.
      const drawingPart = mapOrientation === 0 || mapOrientation === 4 ? 0 : 1;
      if ((record.subtype ?? 0) !== drawingPart) return;
      const root = monuments.buildings?.[(monuments.partId ?? 0) - (record.subtype ?? 0)];
      drawAbuSimbelBuiltParts(renderer, root, originX, originY, view);
      drawWorkSpots(renderer, context, registry.abuSimbel, SPOT_COUNTS.abuSimbel, originX, originY, view);
      return;
    }
    case BuildingType.Caesareum:
      if (part !== 0) return;
      drawWorkSpots(renderer, context, registry.caesareum, SPOT_COUNTS.caesareum, originX, originY, view);
      return;
    case BuildingType.Lighthouse:
      if (part !== 0) return;
      drawWorkSpots(renderer, context, registry.lighthouse, SPOT_COUNTS.lighthouse, originX, originY, view);
      return;
    case BuildingType.SmallRoyalTomb:
    case BuildingType.MediumRoyalTomb:
    case BuildingType.LargeRoyalTomb:
    case BuildingType.GrandRoyalTomb:
      // Only an open part with an artisan at work shows its spots.
      if (!record.tombCanTakeWorkers || monuments.walkers?.[record.monumentWorkerId ?? 0]?.direction !== DIRECTION_ARRIVED) return;
      drawRoyalTombSpots(renderer, context, registry.royalTombBindings, record, originX, originY);
      return;
    default:
      return;
  }
}
