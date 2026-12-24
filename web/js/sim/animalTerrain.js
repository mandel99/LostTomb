/**
 * Terrain rules of the animals: which tiles a herd or a predator point may stand on (native EditorTerrainKindResult,
 * game/editor/Validation.c, with the prey and predator rows of game/platform/WindowsSimulation.c).
 * The scenario climate (byte of the saved difficulty cell) and the predator variant come from the scenario metadata.
 */

/**
 * Reads one little-endian integer of the scenario metadata section (same rule as exportKeep metadataValue, kept here so the
 * animal modules do not pull in the whole export-keep import chain).
 * @param {{data: Uint8Array}|undefined} section metadata section
 * @param {number} base byte base of the cell
 * @param {number} index element index
 * @param {boolean} wide true for 32-bit, false for 16-bit
 * @returns {number} the signed value, or 0 when missing
 */
function metadataValue(section, base, index, wide) {
  if (!section) return 0;
  const { data } = section;
  const width = wide ? 4 : 2;
  const offset = base + index * width;
  if (offset + width > data.byteLength) return 0;
  const view = new DataView(data.buffer, data.byteOffset, data.byteLength);
  return wide ? view.getInt32(offset, true) : view.getInt16(offset, true);
}

/** Terrain flags (game/map/TerrainFlags.h) used by the rules. */
const FLAG = Object.freeze({
  tree: 1, rock: 2, water: 4, shrub: 16, garden: 32, road: 64, elevation: 512, rubble: 4096, wall: 16384,
  gatehouse: 32768, floodplain: 65536, marshland: 262144, outsideMap: 524288, oreRock: 1048576,
  secondOreRock: 2097152, dune: 33554432, deepWater: 67108864, monumentSite: 268435456, monumentRock: 536870912,
});

/** Offset of the saved difficulty cell, whose low byte is the scenario climate (native savedDifficulty). */
const CLIMATE_OFFSET = 984;
/** Offset of the predator variant of the scenario metadata (native predatorVariant). */
const PREDATOR_VARIANT_OFFSET = 700;

/** Any rock bit combination (native TerrainMaskAnyRock). */
const ANY_ROCK = FLAG.rock | FLAG.oreRock | FLAG.secondOreRock | FLAG.monumentRock;
/** Tiles no animal point may stand on (native ValidationForbidden). */
const FORBIDDEN = (ANY_ROCK | FLAG.garden | FLAG.rubble | FLAG.wall | FLAG.gatehouse | FLAG.outsideMap | FLAG.monumentSite) >>> 0;
/** Obstacle bits (native TerrainMaskObstacle). */
const OBSTACLE = (ANY_ROCK | FLAG.tree | FLAG.water | FLAG.shrub | FLAG.garden | FLAG.elevation | FLAG.rubble
  | FLAG.marshland | FLAG.dune | FLAG.deepWater) >>> 0;
/** Bits checked against what the point allows (native ValidationChecked). */
const CHECKED = (OBSTACLE | FLAG.road | FLAG.floodplain) >>> 0;

/** Allowed-bit words of the prey rows by climate (native preyTerrain, first word of each row). */
const PREY_ALLOWED = Object.freeze([262144, 0, 0]);
/** Allowed-bit words of the predator rows by climate * 2 + variant (native predatorTerrain, first word of each row). */
const PREDATOR_ALLOWED = Object.freeze([262148, 0, 262148, 0, 33554432, 0]);

/**
 * Scenario climate of the city (low byte of the saved difficulty cell).
 * @param {Object} state city state with scenarioMetadata
 * @returns {number} climate 0 to 2
 */
export function scenarioClimate(state) {
  return metadataValue(state.scenarioMetadata, CLIMATE_OFFSET, 0, true) & 255;
}

/**
 * Predator variant of the scenario (native predatorVariant).
 * @param {Object} state city state with scenarioMetadata
 * @returns {number} variant 0 or 1
 */
export function predatorVariant(state) {
  return metadataValue(state.scenarioMetadata, PREDATOR_VARIANT_OFFSET, 0, false);
}

/**
 * Tells whether a terrain word is allowed for an animal kind (native EditorTerrainKindResult). In the map editor a kind
 * with allowed ground stands only on that ground.
 * @param {Object} state city state with scenarioMetadata
 * @param {number} terrain terrain flags of the tile
 * @param {number} mode 1 for the herd animals (prey rows), 0 for the predators
 * @returns {boolean} true when the tile is allowed
 */
export function animalTerrainAllowed(state, terrain, mode) {
  const scene = scenarioClimate(state);
  const allowed = mode !== 0 ? PREY_ALLOWED[scene] ?? 0 : PREDATOR_ALLOWED[scene * 2 + predatorVariant(state)] ?? 0;
  if ((terrain & FORBIDDEN) !== 0) return false;
  const masked = (terrain & CHECKED) >>> 0;
  if (allowed !== 0 || masked !== 0) {
    if (state.editorActive) return (masked & allowed) !== 0;
    if ((masked & FLAG.water) !== 0 && (allowed & FLAG.water) === 0) return false;
    if ((masked & FLAG.marshland) !== 0 && (allowed & FLAG.marshland) === 0) return false;
  }
  return true;
}

/**
 * Tells whether a land point of the scenario may stand on a terrain word (native EditorTerrainAllowed).
 * @param {number} terrain terrain flags of the tile
 * @returns {boolean} true when the tile is allowed
 */
export function landPointAllowed(terrain) {
  if ((terrain & FORBIDDEN) !== 0) return false;
  return (terrain & CHECKED & (FLAG.water | FLAG.marshland)) === 0;
}

/**
 * Palette of the hunters and their arrows (native climate cell used as the palette).
 * @param {Object} state city state with scenarioMetadata and the optional palette override
 * @returns {number} palette 0 to 2
 */
export function huntPalette(state) {
  return state.palette ?? scenarioClimate(state);
}

/**
 * Rules of the predators by scenario row (variant + 2 * climate): walker type, whether the animal swims, the ticks between
 * two hunts, the hunt radius and the herd rule (members, respawn, spawn and move delays, move radius) (native 48-byte rows of the animal terrain tables; the radius is also the target distance
 * of the search).
 */
export const PREDATOR_RULES = Object.freeze([
  Object.freeze({ walkerType: 84, amphibious: 1, huntDelay: 90, huntRadius: 4, maximumWalkers: 3, noRespawn: 0, spawnDelay: 16, moveDelay: 0, moveRadius: 0 }),
  Object.freeze({ walkerType: 102, amphibious: 0, huntDelay: 30, huntRadius: 6, maximumWalkers: 6, noRespawn: 0, spawnDelay: 16, moveDelay: 30, moveRadius: 2 }),
  Object.freeze({ walkerType: 82, amphibious: 1, huntDelay: 50, huntRadius: 2, maximumWalkers: 1, noRespawn: 0, spawnDelay: 32, moveDelay: 0, moveRadius: 0 }),
  Object.freeze({ walkerType: 103, amphibious: 0, huntDelay: 18, huntRadius: 14, maximumWalkers: 4, noRespawn: 1, spawnDelay: 12, moveDelay: 18, moveRadius: 10 }),
  Object.freeze({ walkerType: 83, amphibious: 0, huntDelay: 16, huntRadius: 10, maximumWalkers: 7, noRespawn: 1, spawnDelay: 8, moveDelay: 16, moveRadius: 10 }),
  Object.freeze({ walkerType: 104, amphibious: 0, huntDelay: 20, huntRadius: 6, maximumWalkers: 2, noRespawn: 0, spawnDelay: 20, moveDelay: 20, moveRadius: 7 }),
]);

/**
 * Rule of the predators of the scenario (native index predatorVariant + 2 * difficulty byte).
 * @param {Object} state city state with scenarioMetadata
 * @returns {{walkerType: number, amphibious: number, huntDelay: number, huntRadius: number} | undefined} the rule
 */
export function predatorRule(state) {
  return PREDATOR_RULES[predatorVariant(state) + scenarioClimate(state) * 2];
}
