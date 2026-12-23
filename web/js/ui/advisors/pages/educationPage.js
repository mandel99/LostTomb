/**
 * Education advisor page (AdvisorEducationCoverageLive in CoverageAdvisorsLive.c): the school and library
 * service rows with their coverage, and the education advice below them.
 */
import { panel, innerPanel, sprite, text, centred, centredNumber, multiline, gameText, penLine, runText } from "../advisorPage.js";

/** Text group of the page and the portrait image tag and offset of the education advisor. */
const TEXTS = 57;
const PORTRAITS = 397;
const PORTRAIT_OFFSET = 7;
const PANEL_HEIGHT = 16;
/** Rows: their service count index, label entries, the coverage index and the per-service factor. */
const ROWS = Object.freeze([
  { service: 51, label: 28, amountLabel: 4, coverage: 5, factor: 300 },
  { service: 53, label: 29, amountLabel: 6, coverage: 6, factor: 800 },
]);
const FIRST_ROW_Y = 105;
const ROW_STEP = 20;
const ADVICE_Y = 180;
/** Font of the service rows (the native small font id, the heading font of the font table). */
const ROW_FONT = "White";
/** Coverage text entries: zero, the low entries (tenths) and the full entry. */
const COVERAGE = Object.freeze({ zero: 7, low: 8, full: 18 });

/**
 * Coverage text entry for `value`: the zero entry at 0, the full entry at 100 or more, otherwise the low
 * entry plus a tenth of the value (CoverageText in CoverageAdvisorsLive.c).
 */
export function coverageTextEntry(value, zero, low, full) {
  if (value === 0) return zero;
  if (value >= 100) return full;
  return Math.trunc(value / 10) + low;
}

/**
 * Education advice entry: by the education demand kind, then by whether the schools and libraries are missing
 * (AdvisorEducationCoverageLive). `city` supplies the demand and the house counts; `coverage` the coverage array.
 */
export function educationAdviceEntry(city, coverage) {
  const mode = city.educationDemand ?? 0;
  const school = city.housesRequiringSchool ?? 0;
  const library = city.housesRequiringLibrary ?? 0;
  if (mode === 1) return 19 + (school !== 0 ? 1 : 0);
  if (mode === 2) return 21 + (library !== 0 ? 1 : 0);
  if (mode === 3) return 23;
  if (!school) return 24;
  if (!library) return 25 + ((coverage[5] ?? 0) < 100 ? 1 : 0);
  return (coverage[5] ?? 0) <= (coverage[6] ?? 0) ? 26 : 27;
}

/** Draws the education page. `data.state.city` is the player's city record. Missing fields read as 0. */
export async function educationPage(context, data) {
  const city = data.state?.city ?? {};
  const services = data.state?.activeBuildings ?? [];
  const coverage = data.state?.serviceCoverage ?? [];
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, PANEL_HEIGHT),
    sprite(context, PORTRAITS, PORTRAIT_OFFSET, 10, 10),
    text(60, 12, t(0), "Title"),
    text(180, 86, t(1), "Black"),
    text(290, 86, t(2), "Black"),
    text(478, 86, t(3), "Black"),
    innerPanel(32, 100, 36, 3),
  ];
  ROWS.forEach((row, index) => {
    const y = FIRST_ROW_Y + index * ROW_STEP;
    const amount = (services[row.service] ?? 0) * row.factor;
    nodes.push(text(40, y, t(row.label), ROW_FONT));
    nodes.push(centredNumber(150, y, 100, services[row.service] ?? 0, ROW_FONT));
    nodes.push(penLine(context, 280, y, [{ number: amount }, { text: runText(context, TEXTS, row.amountLabel) }], ROW_FONT));
    nodes.push(centred(420, y, 200, t(coverageTextEntry(coverage[row.coverage] ?? 0, COVERAGE.zero, COVERAGE.low, COVERAGE.full)), ROW_FONT));
  });
  nodes.push(multiline(60, ADVICE_Y, 512, t(educationAdviceEntry(city, coverage))));
  return nodes;
}
