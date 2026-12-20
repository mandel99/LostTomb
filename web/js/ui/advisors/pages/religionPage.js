/**
 * Religion advisor page (AdvisorReligionDrawLive in HealthReligionAdvisorsLive.c): the five gods with their
 * temples and shrines, festival months, moods, wrath bolts and happy ankhs, the god-count table of the
 * selected mode, and the message about the angriest god.
 */
import { panel, innerPanel, sprite, text, centred, multiline, gameText } from "../advisorPage.js";

/** Text groups: the page labels, the god names and the god-status labels. */
const TEXTS = 59;
const HEADER_TEXTS = 28;
const GOD_NAMES = 158;
const GOD_STATUS = 187;
const MESSAGES = 59;
/** Image tags: the advisor portraits, the wrath bolt and the happy ankh. */
const ImageTag = Object.freeze({ Portraits: 397, WrathBolt: 380, HappyAnkh: 278 });
const PORTRAIT = 9;
/** Font names by the native font index (FontNormal 0 ... FontTitle 10). */
export const Font = Object.freeze({ Normal: "Black", Alternate: "Green", Heading: "Heading", Highlight: "Red", Title: "Title" });
/** Row layout: five gods, 40 pixels apart, starting at y 66. */
const GOD_COUNT = 5;
const ROW_STEP = 40;
const ROW_TOP = 66;
/** Columns of the god table. */
const TEMPLE_X = 260;
const SHRINE_X = 330;
const COMPLEX_X = 200;
const MONTHS_X = 390;
const MOOD_X = 450;
const MODE_COLUMNS = Object.freeze([210, 245, 310, 360]);

/**
 * Number of icons drawn for a value in tenths (one wrath bolt or happy ankh per ten points).
 * @param {number} value the god's wrath bolts or happy ankhs
 * @returns {number} the icon count
 */
export function iconCount(value) {
  return Math.max(0, Math.trunc((value ?? 0) / 10));
}

/**
 * Text entry of the message about the religion demand and the angriest god (the chain at the end of
 * AdvisorReligionDrawLive).
 * @param {object} city the player record
 * @returns {number} the entry of the message group
 */
export function religionMessageEntry(city) {
  const god = city.angriestGod ?? 0;
  if (god > 0 && (city.godWrathBolts?.[god - 1] ?? 0) > 4) return god + 14;
  const state = city.religionDemand ?? 0;
  const flag = city.housesRequiringReligion ?? 0;
  if (state === 1) return 9 + (flag !== 0 ? 1 : 0);
  if (state === 2) return 11;
  if (state === 3) return 12;
  return flag ? god + 14 : 13;
}

/**
 * Building count of a god column: `data.godBuildings` holds `temple`, `shrine` and `complex` arrays indexed by
 * god (the counts ReligionBuildingTypeForGod resolves in the native draw).
 * @param {object} data the page data
 * @param {string} kind `temple`, `shrine` or `complex`
 * @param {number} god god index 0..4
 * @returns {number} the count, 0 when unknown
 */
export function godBuildingCount(data, kind, god) {
  return data.godBuildings?.[kind]?.[god] ?? 0;
}

/**
 * Draws one god row in the status mode: the status label, the building counts, festival months, mood and
 * the wrath bolts and happy ankhs below the mood.
 * @param {object} context the port context with the texts
 * @param {object} city the player record
 * @param {object} data the page data
 * @param {number} god god index 0..4
 * @returns {Promise<object[]>} the row nodes
 */
async function godStatusRow(context, city, data, god) {
  const row = god * ROW_STEP;
  const y = ROW_TOP + row;
  const enabled = (city.godEnabled?.[god] ?? 0) !== 0;
  const nodes = [
    text(100, 67 + row, gameText(context, GOD_STATUS, city.godEnabled?.[god] ?? 0), Font.Normal),
    text(40, 87 + row, gameText(context, GOD_NAMES, god), Font.Alternate),
  ];
  if (enabled) {
    nodes.push(
      centred(TEMPLE_X, y, 50, String(godBuildingCount(data, "temple", god)), Font.Heading),
      centred(SHRINE_X, y, 50, String(godBuildingCount(data, "shrine", god)), Font.Heading),
      centred(MONTHS_X, y, 50, String(city.godMonthsSinceFestival?.[god] ?? 0), Font.Heading),
      text(MOOD_X, y, gameText(context, TEXTS, (city.godDisplayedMoods?.[god] ?? 0) / 10 + 20), Font.Heading),
    );
    for (let j = 0; j < iconCount(city.godWrathBolts?.[god]); j += 1) {
      nodes.push(sprite(context, ImageTag.WrathBolt, 0, MOOD_X + j * 10, y + 62));
    }
    for (let j = 0; j < iconCount(city.godHappyAnkhs?.[god]); j += 1) {
      nodes.push(sprite(context, ImageTag.HappyAnkh, 0, MOOD_X + j * 10, y + 62));
    }
  } else {
    for (const x of [TEMPLE_X, SHRINE_X, MONTHS_X, MOOD_X]) nodes.push(centred(x, y, 50, gameText(context, TEXTS, 37), Font.Heading));
  }
  nodes.push(city.templeEnabled?.[god] === 1
    ? centred(COMPLEX_X, y, 50, String(godBuildingCount(data, "complex", god)), Font.Heading)
    : centred(COMPLEX_X, y, 50, gameText(context, TEXTS, 37), Font.Heading));
  return nodes;
}

/**
 * Draws one god row in the mood mode: wrath bolts, happy ankhs, moods and displayed moods as numbers.
 * @param {object} city the player record
 * @param {number} god god index 0..4
 * @returns {object[]} the row nodes
 */
function godMoodRow(city, god) {
  const y = ROW_TOP + god * ROW_STEP;
  const values = [city.godWrathBolts?.[god], city.godHappyAnkhs?.[god], city.godMoods?.[god], city.godDisplayedMoods?.[god]];
  return values.map((value, column) => centred(MODE_COLUMNS[column], y, 50, String(value ?? 0), Font.Heading));
}

/**
 * Draws the religion page. `data.state.city` is the player record, `data.godBuildings` holds the per-god building
 * counts and `data.mode` selects the status (0) or mood (other) table.
 * @param {object} context the port context with the text groups
 * @param {object} data the page data `{ state, info, parsed, ... }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function religionPage(context, data) {
  const city = data.state?.city ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, 27),
    sprite(context, ImageTag.Portraits, PORTRAIT, 10, 10),
    text(60, 12, t(0), Font.Title),
    centred(180, 32, 65, t(5), Font.Normal),
    text(325, 46, gameText(context, HEADER_TEXTS, 150), Font.Normal),
    text(255, 46, t(1), Font.Normal),
    centred(180, 46, 65, t(2), Font.Normal),
    text(490, 46, t(3), Font.Normal),
    centred(390, 18, 65, t(6), Font.Normal),
    centred(390, 32, 65, t(8), Font.Normal),
    centred(390, 46, 65, t(7), Font.Normal),
    innerPanel(32, 60, 36, 13),
  ];
  if ((data.mode ?? 0) === 0) {
    for (let god = 0; god < GOD_COUNT; god += 1) nodes.push(...(await godStatusRow(context, city, data, god)));
  } else {
    for (let god = 0; god < GOD_COUNT; god += 1) nodes.push(...godMoodRow(city, god));
  }
  nodes.push(multiline(60, 272, 512, gameText(context, MESSAGES, religionMessageEntry(city)), Font.Normal));
  return nodes;
}
