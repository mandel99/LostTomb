/**
 * Religion advisor page (AdvisorReligionDrawLive in HealthReligionAdvisorsLive.c): the five gods with their
 * temples and shrines, festival months, moods, wrath bolts and happy ankhs, the god-count table of the
 * selected mode, and the message about the angriest god.
 */
import { panel, innerPanel, border, sprite, text, centred, centredNumber, multiline, gameText, penLine, runText } from "../advisorPage.js";
import { selectAngriestGod } from "../../../sim/gods.js";
import { BuildingType } from "../../../sim/buildMenu.js";
import { GameFont } from "../../gameFont.js";
import { el, hold, place } from "../../dom.js";

/** Text groups: the page labels, the god names and the god-status labels. */
const TEXTS = 59;
const HEADER_TEXTS = 28;
const GOD_NAMES = 158;
/** Short names of the gods (text group 157, one entry per god), drawn on the status line. */
const GOD_SHORT_NAMES = 157;
const GOD_STATUS = 187;
const MESSAGES = 59;
/** Festival texts: the amounts (group 8), the festival message group (295), the months (160) and the festival graph. */
const AMOUNT_TEXTS = 8;
const FESTIVAL_MESSAGES = 295;
/** Festival status line texts (native group 58): the "since" word, the wait and the month lines. */
const FESTIVAL_TEXTS = 58;
const MONTH_NAMES = 160;
const FESTIVAL_GRAPH_GROUP = 21;
/** Image tags: the advisor portraits, the wrath bolt and the happy ankh. */
const ImageTag = Object.freeze({ Portraits: 397, WrathBolt: 380, HappyAnkh: 278 });
const PORTRAIT = 9;
/** Font names by the native font index (FontNormal 0 ... FontTitle 10). */
export const Font = Object.freeze({ Normal: "Black", Alternate: "Green", Heading: "White", Highlight: "Red", Title: "Title" });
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
/** Left of the dash box that stands for the mood of an unknown god. */
const UNKNOWN_MOOD_X = 460;
/** Wrath bolts and happy ankhs: ten pixels apart, at row + 62 (native Py(row + 62)), after the mood text (native textWidth). */
const ICON_STEP = 10;
const ICON_TOP = 62;
const MODE_COLUMNS = Object.freeze([210, 245, 310, 360]);
/** The festival button row under the gods (native ROW(102, 348, 402, 368)). */
const FESTIVAL_ROW = Object.freeze({ x: 102, y: 348, width: 300, height: 20 });
/** God rows that open the god help (native ReligionGodAction rows: 40..568 by 67 + 40 * god .. 106 + 40 * god). */
const GOD_ROW = Object.freeze({ x: 40, y: 67, width: 528, height: 39 });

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

/** Building types of the five gods by column kind (ReligionBuildingTypeForGod): temple, complex and shrine. */
const GOD_BUILDING_TYPES = Object.freeze({
  temple: [BuildingType.TempleOsiris, BuildingType.TempleRa, BuildingType.TemplePtah, BuildingType.TempleSeth, BuildingType.TempleBast],
  complex: [BuildingType.TempleComplexOsiris, BuildingType.TempleComplexRa, BuildingType.TempleComplexPtah,
    BuildingType.TempleComplexSeth, BuildingType.TempleComplexBast],
  shrine: [BuildingType.ShrineOsiris, BuildingType.ShrineRa, BuildingType.ShrinePtah, BuildingType.ShrineSeth, BuildingType.ShrineBast],
});

/**
 * Building count of a god column: all buildings of the god's type (GodCount reads the total building counts).
 * @param {object} data the page data with the city state
 * @param {string} kind `temple`, `shrine` or `complex`
 * @param {number} god god index 0..4
 * @returns {number} the count, 0 when unknown
 */
export function godBuildingCount(data, kind, god) {
  const type = GOD_BUILDING_TYPES[kind]?.[god];
  return type === undefined ? 0 : data.state?.totalBuildings?.[type] ?? 0;
}

/**
 * Statuses of the five gods (native godEnabled): the live scenario flags, else those of the scenario info.
 * @param {object} data the page data
 * @returns {ArrayLike<number>} status per god
 */
function godStatuses(data) {
  return data.state?.godConfig?.godStatus ?? data.info?.godStatus ?? [];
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
  const status = godStatuses(data)[god] ?? 0;
  const enabled = status !== 0;
  const nodes = [
    text(40, 67 + row, gameText(context, GOD_SHORT_NAMES, god), Font.Heading),
    text(100, 67 + row, gameText(context, GOD_STATUS, status), Font.Heading),
    text(40, 87 + row, gameText(context, GOD_NAMES, god), Font.Alternate),
  ];
  if (enabled) {
    const mood = gameText(context, TEXTS, Math.trunc((city.godDisplayedMoods?.[god] ?? 0) / 10) + 20);
    // The icons follow the text width that the mood label's draw left behind (the pen advance, not the centring width).
    const moodWidth = context.fonts ? await context.fonts.penAdvance(mood, GameFont[Font.Heading]) : 0;
    nodes.push(
      centredNumber(TEMPLE_X, y, 50, godBuildingCount(data, "temple", god), Font.Heading),
      centredNumber(SHRINE_X, y, 50, godBuildingCount(data, "shrine", god), Font.Heading),
      centredNumber(MONTHS_X, y, 50, city.godMonthsSinceFestival?.[god] ?? 0, Font.Heading),
      text(MOOD_X, y, mood, Font.Heading),
    );
    const icons = MOOD_X + moodWidth;
    for (let j = 0; j < iconCount(city.godWrathBolts?.[god]); j += 1) {
      nodes.push(sprite(context, ImageTag.WrathBolt, 0, icons + j * ICON_STEP, row + ICON_TOP));
    }
    for (let j = 0; j < iconCount(city.godHappyAnkhs?.[god]); j += 1) {
      nodes.push(sprite(context, ImageTag.HappyAnkh, 0, icons + j * ICON_STEP, row + ICON_TOP));
    }
  } else {
    for (const x of [TEMPLE_X, SHRINE_X, MONTHS_X, UNKNOWN_MOOD_X]) nodes.push(centred(x, y, 50, gameText(context, TEXTS, 37), Font.Heading));
  }
  nodes.push(data.info?.complexesAllowed?.[god] === 1
    ? centredNumber(COMPLEX_X, y, 50, godBuildingCount(data, "complex", god), Font.Heading)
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
  return values.map((value, column) => centredNumber(MODE_COLUMNS[column], y, 50, value ?? 0, Font.Heading));
}

/**
 * Message entry of the festival status (AdvisorFestivalStatusLive): the planned festival's message when one is
 * planned, the waiting message when both waits are set, otherwise the message by months since the last festival.
 * @param {object} city the player record
 * @returns {number} entry of the festival message group
 */
export function festivalMessageEntry(city) {
  const size = city.festivalSize ?? 0;
  const months = city.festivalMonthsLeft ?? 0;
  if (size) {
    const base = size === 1 ? 10 : size === 2 ? 20 : 31;
    return base + months - 1;
  }
  const since = city.monthsSinceFestival ?? 0;
  if (city.festivalWaitA && city.festivalWaitB) return since <= 1 ? 7 : 8 + (since > 6 ? 1 : 0);
  if (since <= 1) return 0;
  if (since <= 6) return 1;
  if (since <= 12) return 2;
  if (since <= 18) return 3;
  if (since <= 24) return 4;
  return 5 + (since > 30 ? 1 : 0);
}

/**
 * Festival status under the gods (AdvisorFestivalStatusLive): the months since the last festival, the planned
 * festival or the wait line, the festival bar and the message, beside the festival graph.
 * @param {object} context the port context with the texts
 * @param {object} city the player record
 * @param {number} month current month (0 to 11)
 * @returns {{nodes: object[], row: object[]}} the status nodes and the festival row the festival button holds
 */
function festivalStatus(context, city, month) {
  const t = (entry) => gameText(context, FESTIVAL_TEXTS, entry);
  const since = city.monthsSinceFestival ?? 0;
  const nodes = [
    innerPanel(48, 320, 34, 6),
    sprite(context, FESTIVAL_GRAPH_GROUP, 15, 460, 323),
    penLine(context, 112, 328, [
      { amount: { value: since, word: (plural) => runText(context, AMOUNT_TEXTS, plural ? 5 : 4) } }, { text: runText(context, FESTIVAL_TEXTS, 15) }], Font.Heading),
  ];
  // The festival row (its border and status line) is held by the festival button.
  const size = city.festivalSize ?? 0;
  const row = size ? [] : [border(102, 348, 300, 20)];
  const months = city.festivalMonthsLeft ?? 0;
  if (size) {
    const limit = size === 1 ? 2 : size === 2 ? 3 : 4;
    const first = runText(context, FESTIVAL_TEXTS, months > limit ? 53 : 34);
    const until = months === 1 ? t(54) : gameText(context, MONTH_NAMES, (months + month) % 12);
    row.push(penLine(context, 102, 352, [{ text: first }, { text: until }], Font.Heading));
  } else if (city.festivalWaitA && city.festivalWaitB) {
    row.push(centred(102, 352, 300, t(52), Font.Heading));
  } else {
    row.push(centred(102, 352, 300, t(16), Font.Heading));
  }
  nodes.push(multiline(56, 373, 380, gameText(context, FESTIVAL_MESSAGES, festivalMessageEntry(city)), Font.Heading));
  return { nodes, row };
}

/** Resolves a list of nodes, node lists and promises of them to one flat node list. */
async function settle(nodes) {
  const settled = await Promise.all([nodes].flat(Infinity));
  return (await Promise.all(settled.flat(Infinity))).flat(Infinity);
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
  const godRows = [];
  for (let god = 0; god < GOD_COUNT; god += 1) {
    godRows.push(await settle((data.mode ?? 0) === 0 ? await godStatusRow(context, city, data, god) : godMoodRow(city, god)));
  }
  // The page picks the god of its message on every draw (CityGodsSelectAngriest).
  city.angriestGod = selectAngriestGod(godStatuses(data), city.godWrathBolts ?? [], city.godDisplayedMoods ?? []);
  nodes.push(multiline(60, 272, 512, gameText(context, MESSAGES, religionMessageEntry(city)), Font.Normal));
  const festival = festivalStatus(context, city, data.state?.month ?? 0);
  nodes.push(...festival.nodes);
  /* The festival row opens the festival window (native ReligionFestivalAction, row 102..402 by 348..368). */
  nodes.push(hold(place(el("button", { type: "button", class: "plain", onclick: () => data.festivalWindow?.() }),
    FESTIVAL_ROW.x, FESTIVAL_ROW.y, FESTIVAL_ROW.width, FESTIVAL_ROW.height), ...(await settle(festival.row))));
  // Each god row is a button holding the row's texts and pictures.
  for (let god = 0; god < GOD_COUNT; god += 1) {
    nodes.push(hold(place(el("button", { type: "button", class: "plain", "aria-label": gameText(context, GOD_NAMES, god), onclick: () => data.godHelp?.(god) }),
      GOD_ROW.x, GOD_ROW.y + ROW_STEP * god, GOD_ROW.width, GOD_ROW.height), ...godRows[god]));
  }
  return nodes;
}
