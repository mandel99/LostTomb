/**
 * Health advisor page (AdvisorHealthDrawLive in HealthReligionAdvisorsLive.c): the health demand text, the
 * three service rows with their coverage, the plague and food lines and the health demand advice.
 */
import { adjustByPercentage } from "../../../sim/percentage.js";
import { panel, innerPanel, sprite, text, centred, multiline, gameText } from "../advisorPage.js";

/** Text group of the page and the image tag of the advisor portraits. */
const TEXTS = 56;
const PORTRAITS = 397;
/** Portrait offset of the health advisor and the heights of the page (in 16-pixel blocks). */
const PORTRAIT_OFFSET = 6;
const PANEL_HEIGHT = 22;
/** Vertical positions of the page's lines. */
const FIRST_ROW_Y = 112;
const ROW_STEP = 20;
const PLAGUE_LINE_Y = 214;
const LINE_Y = 194;
const FOOD_LINE_Y = 250;
const ADVICE_Y = 275;
/** Service rows: service count index, label entry and coverage index. */
const ROWS = Object.freeze([
  { service: 206, label: 39, coverage: 10 },
  { service: 49, label: 40, coverage: 8 },
  { service: 47, label: 42, coverage: 11 },
]);
/** Index of the service count of the lower line and its label entry. */
const SERVICE_LINE = 46;
const SERVICE_LINE_ENTRY = 59;
/** Health demand advice by demand kind: the base entry plus the house flag (a switch in the native code). */
const DEMAND_BASE = Object.freeze({ 1: 7, 2: 9, 3: 11, 4: 13 });
const DEMAND_NONE_ENTRY = 15;
const DEMAND_FLAGS = Object.freeze({ 1: "housesRequiringCourthouse", 2: "housesRequiringDentist", 3: "housesRequiringHealth", 4: "housesRequiringMoreCourthouse" });

/**
 * Coverage entry of a service row: 2 when the coverage is zero, 53 at 100 or more, otherwise 43 plus a tenth
 * of the coverage (AdvisorHealthDrawLive).
 */
export function coverageEntry(coverage) {
  if (coverage === 0) return 2;
  if (coverage >= 100) return 53;
  return Math.trunc(coverage / 10) + 43;
}

/**
 * Plague line entry for the number of plague houses: none, few, some, many or very many (AdvisorHealthDrawLive).
 */
export function plagueEntry(count) {
  if (count === 0) return 54;
  if (count < 3) return 55;
  if (count < 6) return 56;
  if (count > 8) return 58;
  return 57;
}

/** Draws the health advisor page. `data.state.city` is the player's city record. Missing fields read as 0. */
export async function healthPage(context, data) {
  const city = data.state?.city ?? {};
  const services = city.serviceCounts ?? [];
  const coverage = city.coverage ?? [];
  const population = city.population ?? 0;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(0, 0, 40, PANEL_HEIGHT),
    sprite(context, PORTRAITS, PORTRAIT_OFFSET, 10, 10),
    text(60, 12, t(0), "Title"),
  ];
  const demandEntry = population < 200 ? 16 : Math.trunc((city.healthRating ?? 0) / 10) + 17;
  nodes.push(multiline(60, 46, 512, t(demandEntry)));
  nodes.push(text(180, 94, t(3)), text(290, 94, t(4)), text(478, 94, t(5)));
  nodes.push(innerPanel(32, 108, 36, 4));
  ROWS.forEach((row, index) => {
    const y = FIRST_ROW_Y + index * ROW_STEP;
    const cover = coverage[row.coverage] ?? 0;
    const amount = cover && population ? adjustByPercentage(population, cover) : 0;
    nodes.push(text(40, y, t(row.label), "Heading"));
    nodes.push(centred(150, y, 100, String(services[row.service] ?? 0), "Heading"));
    nodes.push(text(280, y, [amount, " ", t(6)], "Heading"));
    nodes.push(centred(420, y, 200, t(coverageEntry(cover)), "Heading"));
  });
  nodes.push(text(60, LINE_Y, [services[SERVICE_LINE] ?? 0, " ", t(SERVICE_LINE_ENTRY)]));
  nodes.push(multiline(60, PLAGUE_LINE_Y, 512, t(plagueEntry(city.plagueHouseCount ?? 0))));
  nodes.push(text(60, FOOD_LINE_Y, [city.foodTypesAvailable ?? 0, " ", t(61)]));
  const demand = city.healthDemand ?? 0;
  const advice = DEMAND_BASE[demand]
    ? DEMAND_BASE[demand] + ((city[DEMAND_FLAGS[demand]] ?? 0) !== 0 ? 1 : 0)
    : DEMAND_NONE_ENTRY;
  nodes.push(multiline(60, ADVICE_Y, 512, t(advice)));
  return nodes;
}
