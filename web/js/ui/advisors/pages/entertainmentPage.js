/**
 * Entertainment advisor page (AdvisorEntertainmentCoverageLive in CoverageAdvisorsLive.c): the venue rows
 * with their shows and coverage, and the entertainment advice below them. The page recomputes the god moods
 * and the culture figures of the city before it draws, so opening it changes the city record like the original.
 */
import { panel, innerPanel, sprite, text, centred, centredNumber, multiline, gameText, penLine, runText } from "../advisorPage.js";
import { coverageTextEntry } from "./educationPage.js";
import { stepGodsMood } from "../../../sim/cityPhases.js";
import { stepEntertainment } from "../../../sim/cityPhasesB.js";

/** Text group of the page and the portrait image tag and offset of the entertainment advisor. */
const TEXTS = 58;
const PORTRAITS = 397;
const PORTRAIT_OFFSET = 8;
const PANEL_HEIGHT = 19;
const FIRST_ROW_Y = 80;
const ROW_STEP = 24;
const ADVICE_Y = 220;
/** Font of the venue rows (the native small font id, the heading font of the font table). */
const ROW_FONT = "White";
/** Coverage text entries: zero, the low entries (tenths) and the full entry. */
const COVERAGE = Object.freeze({ zero: 35, low: 36, full: 46 });
/**
 * Venue rows: service count index, label entry, per-service factor, the venue index of the shows (four venues,
 * the fifth row is the festival square) and the coverage index.
 */
const ROWS = Object.freeze([
  { service: 31, label: 47, factor: 400, venue: 0 },
  { service: 30, label: 48, factor: 700, venue: 1 },
  { service: 33, label: 49, factor: 1200, venue: 2 },
  { service: 32, label: 50, factor: 5000, venue: 3 },
  { service: 226, label: 56, factor: 7500, venue: null },
]);

/**
 * Entertainment advice entry: too few entertainment houses gives 10, none missing gives 7 or 8 by the advice
 * flag, otherwise the entry follows the advice mode (AdvisorEntertainmentCoverageLive).
 */
export function entertainmentAdviceEntry(city) {
  const missingMore = city.housesMissingMoreEntertainment ?? 0;
  if (missingMore < (city.housesMissingEntertainment ?? 0)) return 10;
  if (missingMore === 0) return 7 + ((city.entertainmentAdviceFlag ?? 0) !== 0 ? 1 : 0);
  const mode = city.entertainmentAdviceMode ?? 0;
  if (mode === 0) return 9;
  if (mode === 1) return 11;
  if (mode === 2) return 12;
  if (mode === 3) return 13;
  return 14;
}

/**
 * Runs what the original page runs before every draw: the god mood update without its tick step, then the culture
 * calculation (the venue shows, the house averages, the advice mode and the festival costs). A page drawn without
 * the building records of a city leaves its figures as they are.
 * @param {object} [state] city state
 * @returns {void}
 */
export function refreshCultureFigures(state) {
  if (!state?.buildings || !state.city) return;
  stepGodsMood(state, 0);
  stepEntertainment(state);
}

/** Draws the entertainment page. `data.state.city` is the player's city record. Missing fields read as 0. */
export async function entertainmentPage(context, data) {
  refreshCultureFigures(data.state);
  const city = data.state?.city ?? {};
  const services = data.state?.activeBuildings ?? [];
  const coverage = data.state?.venueCoverage ?? [];
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, PANEL_HEIGHT),
    sprite(context, PORTRAITS, PORTRAIT_OFFSET, 10, 10),
    text(60, 12, t(0), "Title"),
    text(180, 42, t(1), "Black"),
    text(180, 62, t(55), "Black"),
    text(260, 62, t(2), "Black"),
    text(340, 62, t(3), "Black"),
    text(480, 62, t(4), "Black"),
    innerPanel(32, 76, 36, 8),
  ];
  ROWS.forEach((row, index) => {
    const y = FIRST_ROW_Y + index * ROW_STEP;
    const shows = row.venue === null ? city.festivalSquareShows ?? 0 : city.venueShows?.[row.venue * 2] ?? 0;
    const amount = (services[row.service] ?? 0) * row.factor;
    nodes.push(text(40, y, t(row.label), ROW_FONT));
    nodes.push(centredNumber(150, y, 100, services[row.service] ?? 0, ROW_FONT));
    nodes.push(centredNumber(230, y, 100, shows, ROW_FONT));
    nodes.push(penLine(context, 340, y, [{ number: amount }, { text: runText(context, TEXTS, 5) }], ROW_FONT));
    nodes.push(centred(470, y, 100, t(coverageTextEntry(coverage[index] ?? 0, COVERAGE.zero, COVERAGE.low, COVERAGE.full)), ROW_FONT));
  });
  nodes.push(multiline(60, ADVICE_Y, 512, t(entertainmentAdviceEntry(city))));
  return nodes;
}
