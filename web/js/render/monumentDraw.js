/**
 * Stage drawing of the monuments (native game/rendering/MonumentSpotDraw.c, ObeliskDraw.c, SunTempleDraw.c and
 * PyramidDraw.c). The work spots, stage blocks and obelisk ground use the scene tables of monumentSceneData.js
 * through the registry of monumentRegistry.js. Each building is drawn once from its anchor tile by the city renderer's
 * monumentDraw hook, with the origin of the building's top-left diamond corner. Spot images use the native draw
 * position: the spot draw info already carries the sprite offset, and drawRuntimeImage takes the image's offset off
 * again as ImageDraw does.
 */
import { BuildingType } from "../sim/buildMenu.js";
import { monumentSpotDrawInfo, MONUMENT_ANIM_VIEWS } from "../sim/monumentAnimation.js";
import { ROYAL_TOMB_SPOT_TABLE } from "../sim/monumentSceneData.js";
import { setLibraryPositionVariant } from "../sim/monumentRegistry.js";
import { mausoleumPartImage } from "../sim/mausoleumProgress.js";
import { MAUSOLEUM_PART_ROWS } from "../sim/mausoleumParts.js";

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
/** Pyramid style value of the pyramid with the ramp shapes (native PyramidStyle 3, drawn by render/pyramidDraw.js). */
const RAMP_SHAPED_STYLE = 3;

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
 * Draws the ramps of a pyramid part (native PyramidDraw.c Ramps, the styles without ramp shapes). The ramp image and
 * the ramp anchors are read from the record; records without them draw nothing.
 * @param {Object} renderer city renderer
 * @param {Object} record pyramid part record (rampImageId, pyramidRamp1Height, pyramidRamp2Height, rampX1, rampY1,
 *   rampX2, rampY2)
 * @param {number} originX origin x in pixels
 * @param {number} originY origin y in pixels
 * @param {number} style PyramidStyle value of the city
 * @returns {void}
 */
export function drawPyramidRamps(renderer, record, originX, originY, style) {
  if (!record.rampImageId || style === RAMP_SHAPED_STYLE) return;
  if (record.pyramidRamp1Height) {
    renderer.drawRuntimeImage(record.rampImageId, originX + (record.rampX1 ?? 0), originY + (record.rampY1 ?? 0));
  }
  if (record.pyramidRamp2Height) {
    renderer.drawRuntimeImage(record.rampImageId, originX + (record.rampX2 ?? 0), originY + (record.rampY2 ?? 0));
  }
}

/** Letter of each block part's sprite library name, maus{size}_{stage}{letter} (native MausoleumQueryImage scripts). */
const MAUSOLEUM_BLOCK_LETTERS = "abcd";
/** Bit of the root's carpenter flags for block 0 (native MausoleumFlag carpenterFirst; block k uses bit 4 + k). */
const CARPENTER_FLAG_BASE = 1 << 4;
/** Monument stage limits of a block part: at least one subtile (255) and the full mask (65535), native MausoleumQueryImage. */
const BLOCK_STAGE_ONE = 255;
const BLOCK_STAGE_FULL = 65535;

/**
 * Draws one block part of a mausoleum (native MausoleumQueryImage, kinds 0 to 3): the block's sprite library for its
 * stage, from the maus sprite libraries. The stage is 0 until the block's carpenter flag is set on the root and its
 * subtile mask is started; then 1, and 2 when the mask is full.
 * @param {Object} renderer city renderer (drawLibraryImage)
 * @param {{subtype: number, monumentStage?: number, mausoleumOrientation?: number}} record block part record
 * @param {number} kind low byte of the part kind (0 to 3)
 * @param {number} rootFlags complexProgressFlags of the mausoleum root
 * @param {number} originX origin x of the part's top-left diamond corner, in backing-store pixels
 * @param {number} originY origin y of the part's top-left diamond corner, in backing-store pixels
 * @param {number} mapOrientation native map orientation (renderer quarter turns times two)
 * @param {number} size scenario mausoleum size (native mausoleumSize, 0 to 2), the library name's first digit
 * @returns {void}
 */
function drawMausoleumBlock(renderer, record, kind, rootFlags, originX, originY, mapOrientation, size) {
  const mask = record.monumentStage ?? 0;
  let stage = 0;
  if (mask >= BLOCK_STAGE_ONE && (rootFlags & (CARPENTER_FLAG_BASE << kind)) !== 0) {
    stage = mask >= BLOCK_STAGE_FULL ? 2 : 1;
  }
  const library = `maus${size}_${stage + 1}${MAUSOLEUM_BLOCK_LETTERS[kind]}`;
  const variant = Math.trunc(((record.mausoleumOrientation ?? 0) + mapOrientation) / 2) & 1;
  renderer.drawLibraryImage(library, variant, originX, originY);
}

/**
 * Draws one mausoleum part on its anchor tile (native MausoleumQueryImage through the surface map): block parts from
 * their sprite libraries, the other parts the image of their stage from the ground or foundation groups.
 * @param {Object} renderer city renderer (groupRuntimeId, drawRuntimeImage, drawLibraryImage, orientation)
 * @param {{subtype: number, monumentStage?: number, mausoleumOrientation?: number}} record part record
 * @param {number} rootFlags complexProgressFlags of the mausoleum root
 * @param {number} originX origin x of the part's top-left diamond corner, in backing-store pixels
 * @param {number} originY origin y of the part's top-left diamond corner, in backing-store pixels
 * @param {number} mapOrientation native map orientation (renderer quarter turns times two)
 * @param {number} size scenario mausoleum size (native mausoleumSize, 0 to 2)
 * @returns {void}
 */
function drawMausoleumPart(renderer, record, rootFlags, originX, originY, mapOrientation, size) {
  const kind = MAUSOLEUM_PART_ROWS[record.subtype]?.[3] & 255;
  if (kind <= 3) {
    drawMausoleumBlock(renderer, record, kind, rootFlags, originX, originY, mapOrientation, size);
    return;
  }
  const image = mausoleumPartImage(kind, record.monumentStage ?? 0, record.mausoleumOrientation ?? 0, mapOrientation);
  if (!image) return;
  const first = renderer.groupRuntimeId(image.group);
  if (first === null || first === undefined) return;
  renderer.drawRuntimeImage(first + image.offset, originX, originY);
}

/**
 * Draws the stage parts of the building on an anchor tile: the sun temple blocks, the obelisk ground, the work spots of
 * every monument group and the pyramid ramps. Other building types draw nothing.
 * @param {Object} renderer city renderer
 * @param {{registry: Object, style: number, mausoleumSize?: number, buildings?: Array<Object>, partId?: number}} monuments
 *   monument registry, city pyramid style, scenario mausoleum size, and for a mausoleum part the building records and
 *   the record id of the part
 * @param {Object | null | undefined} record building record of the tile (a mausoleum part is its own record)
 * @param {number} originX origin x of the building's top-left diamond corner, in backing-store pixels
 * @param {number} originY origin y of the building's top-left diamond corner, in backing-store pixels
 * @returns {void}
 */
export function drawMonumentStages(renderer, monuments, record, originX, originY) {
  if (!record || !monuments?.registry) return;
  const { registry } = monuments;
  const mapOrientation = renderer.orientation;
  const context = monumentDrawContext(renderer, registry, mapOrientation);
  const variant = Math.trunc(mapOrientation / 2) & 1;
  switch (record.buildingType) {
    case BuildingType.Mausoleum: {
      const rootFlags = monuments.buildings?.[(monuments.partId ?? 0) - record.subtype]?.complexProgressFlags ?? 0;
      drawMausoleumPart(renderer, record, rootFlags, originX, originY, mapOrientation, monuments.mausoleumSize ?? 0);
      return;
    }
    case BuildingType.SmallObelisk:
    case BuildingType.LargeObelisk:
      drawObelisk(renderer, context, registry.obelisks, record, originX, originY);
      return;
    case BuildingType.Sphinx:
      drawWorkSpots(renderer, context, registry.sphinx, SPOT_COUNTS.sphinx, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    case BuildingType.SunTemple:
      drawSunTempleBlocks(renderer, record, originX, originY);
      drawWorkSpots(renderer, context, registry.sunTemple, SPOT_COUNTS.sunTemple, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    case BuildingType.Library:
      setLibraryPositionVariant(registry, variant);
      drawWorkSpots(renderer, context, registry.library, SPOT_COUNTS.library, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    case BuildingType.AbuSimbel: {
      // Native CityTop DrawBase draws the built parts, then the work spots, only on part 0 for the views 0 and 4 and on
      // part 1 for the views 2 and 6.
      const drawingPart = mapOrientation === 0 || mapOrientation === 4 ? 0 : 1;
      if ((record.subtype ?? 0) !== drawingPart) return;
      const root = monuments.buildings?.[(monuments.partId ?? 0) - (record.subtype ?? 0)];
      drawAbuSimbelBuiltParts(renderer, root, originX, originY, Math.trunc(mapOrientation / 2));
      drawWorkSpots(renderer, context, registry.abuSimbel, SPOT_COUNTS.abuSimbel, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    }
    case BuildingType.Caesareum:
      drawWorkSpots(renderer, context, registry.caesareum, SPOT_COUNTS.caesareum, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    case BuildingType.Lighthouse:
      drawWorkSpots(renderer, context, registry.lighthouse, SPOT_COUNTS.lighthouse, originX, originY, Math.trunc(mapOrientation / 2));
      return;
    case BuildingType.SmallRoyalTomb:
    case BuildingType.MediumRoyalTomb:
    case BuildingType.LargeRoyalTomb:
    case BuildingType.GrandRoyalTomb:
      drawRoyalTombSpots(renderer, context, registry.royalTombBindings, record, originX, originY);
      return;
    case BuildingType.Pyramid:
      drawPyramidRamps(renderer, record, originX, originY, monuments.style ?? 0);
      return;
    default:
      return;
  }
}
