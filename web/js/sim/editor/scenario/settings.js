/**
 * Small settings of the scenario: climate, briefing picture, starting year, flood and gods (native GodButtons.c and the
 * scenario, starting year and flood actions of the editor).
 */

const CLIMATE_COUNT = 3;
/** Briefing pictures. */
const LAST_BRIEF_IMAGE = 26;
const FIRST_LATER_BRIEF_IMAGE = 19;
/** Image tags of the briefing pictures: one tag each for the first ones, then one tag for the later ones. */
const BRIEF_TAG = 28;
const LATER_BRIEF_TAG = 748;
const GOD_STATUS_LAST = 2;

/** Steps of the flood values: the pixels of a text step and the first text entry of each row. */
export const FLOOD_ROWS = Object.freeze([
  { field: "initialSeason", label: 179, step: 15, text: 170 },
  { field: "initialDuration", label: 188, step: 30, text: 187 },
  { field: "initialQuality", label: 192, step: 20, text: 193 },
]);

/**
 * Next climate.
 * @param {Object} metadata scenario fields, updated in place
 * @returns {void}
 */
export function nextClimate(metadata) {
  metadata.climate = metadata.climate + 1 >= CLIMATE_COUNT ? 0 : metadata.climate + 1;
}

/**
 * Steps the briefing picture; the ends wrap.
 * @param {Object} metadata scenario fields, updated in place
 * @param {number} step -1 or 1
 * @returns {void}
 */
export function stepBriefImage(metadata, step) {
  const image = metadata.briefImage + step;
  metadata.briefImage = image < 0 ? LAST_BRIEF_IMAGE : image > LAST_BRIEF_IMAGE ? 0 : image;
}

/**
 * Image tag of a briefing picture.
 * @param {number} image picture number
 * @returns {{tag: number, offset: number}} the tag and the image offset in it
 */
export function briefPicture(image) {
  return image < FIRST_LATER_BRIEF_IMAGE ? { tag: BRIEF_TAG, offset: image } : { tag: LATER_BRIEF_TAG, offset: image - FIRST_LATER_BRIEF_IMAGE };
}

/**
 * Switches free play.
 * @param {Object} metadata scenario fields, updated in place
 * @returns {void}
 */
export function toggleOpenPlay(metadata) {
  metadata.openPlay = metadata.openPlay === 1 ? 0 : 1;
}

/**
 * Changes the starting year between before and after the common era.
 * @param {Object} metadata scenario fields, updated in place
 * @returns {void}
 */
export function flipEra(metadata) {
  metadata.startYear = -metadata.startYear;
}

/**
 * Text entry of a flood value.
 * @param {Object} flood flood settings
 * @param {number} row row of FLOOD_ROWS
 * @returns {number} the entry
 */
export function floodText(flood, row) {
  const { field, step, text } = FLOOD_ROWS[row];
  return Math.trunc(flood[field] / step) + text;
}

/**
 * Next value of a flood row: when the flood comes, how long it lasts and how good it is.
 * @param {Object} flood flood settings, updated in place
 * @param {number} row row of FLOOD_ROWS
 * @returns {void}
 */
export function nextFloodValue(flood, row) {
  if (row === 0) {
    const step = Math.trunc(flood.initialSeason / 15) - 9;
    flood.initialSeason = ((step < 0 || step > 7 ? 0 : step) * 3 + 30) * 5;
  } else if (row === 1) {
    const step = Math.trunc(flood.initialDuration / 30) + 1;
    flood.initialDuration = (step > 4 ? 2 : step) * 30;
  } else {
    const quality = flood.initialQuality + 20;
    flood.initialQuality = quality > 100 ? 0 : quality;
  }
}

/**
 * Next status of a god (EditorNextGodStatus); an unknown god has no temple complex.
 * @param {Object} metadata scenario fields, updated in place
 * @param {number} god god 0 to 4
 * @returns {void}
 */
export function nextGodStatus(metadata, god) {
  const status = metadata.godStatus[god] + 1;
  metadata.godStatus[god] = status > GOD_STATUS_LAST ? 0 : status;
  if (metadata.godStatus[god] === 0) metadata.templeComplexes[god] = 0;
}

/**
 * Switches the temple complex of a god (EditorToggleTempleComplex); only a known god can have one.
 * @param {Object} metadata scenario fields, updated in place
 * @param {number} god god 0 to 4
 * @returns {void}
 */
export function toggleTempleComplex(metadata, god) {
  metadata.templeComplexes[god] = metadata.godStatus[god] === 0 || metadata.templeComplexes[god] !== 0 ? 0 : 1;
}
