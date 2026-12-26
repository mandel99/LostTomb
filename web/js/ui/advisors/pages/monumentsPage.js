/**
 * Monuments advisor page (AdvisorDrawProvisionPanel in game/ui/AdvisorGraphsLive.c and MonumentProvisionDrawLive in
 * game/ui/MonumentProvisionLive.c): the burial provisions the monuments still need, and one row per monument goal of
 * the scenario with its message, its progress and the highlight of the focused unfinished row. A click on a monument
 * row centres the city on an unfinished monument (MonumentAdvisorGoto).
 */
import { el, hold, place } from "../../dom.js";
import { panel, innerPanel, border, text, gameText, runText, sprite, penLine } from "../advisorPage.js";
import { countProvisionKinds, burialRequired, burialDelivered } from "../../../sim/burialGoods.js";
import { monumentDefinitionOf } from "../../../sim/monumentMenu.js";
import { pyramidBuildProgressReport } from "../../../sim/pyramidProgress.js";
import { COMPLEX_ROWS } from "../../../sim/monumentCompletion.js";
import { BuildingType, ResourceId } from "../../../sim/buildMenu.js";
import { MAP_SIDE } from "../../../render/cityGeometry.js";
import { GameFont } from "../../gameFont.js";

/** Text group of the monument messages. */
const TEXTS = 199;
/** Monument kinds and subkinds (game/monuments/Definitions.h). */
const Kind = Object.freeze({ pyramid: 1, monument: 2 });
const PyramidStyle = Object.freeze({ bent: 1, mudbrick: 2, stepped: 3, pyramid: 4 });
const Subkind = Object.freeze({
  sphinx: 1, obelisk: 2, sunTemple: 3, mausoleum: 4, lighthouse: 5, library: 6, caesareum: 7,
  smallTomb: 10, mediumTomb: 11, largeTomb: 12, grandTomb: 13, abuSimbel: 14,
});
/** Pyramid style message bases (LocalMonumentLine): bent 15, mudbrick 5, stepped 10, pyramid 0, other styles 20. */
const PYRAMID_BASE = Object.freeze({ [PyramidStyle.bent]: 15, [PyramidStyle.mudbrick]: 5, [PyramidStyle.stepped]: 10, [PyramidStyle.pyramid]: 0 });
const PYRAMID_DEFAULT_BASE = 20;
/** Message bases of the other monuments (LocalMonumentLine); the mausoleum and every other subkind use 51. */
const MONUMENT_BASE = Object.freeze({
  [Subkind.sphinx]: 39, [Subkind.obelisk]: 43, [Subkind.sunTemple]: 47, [Subkind.lighthouse]: 67, [Subkind.library]: 59,
  [Subkind.caesareum]: 63, [Subkind.smallTomb]: 75, [Subkind.mediumTomb]: 79, [Subkind.largeTomb]: 83,
  [Subkind.grandTomb]: 87, [Subkind.abuSimbel]: 71,
});
const MAUSOLEUM_BASE = 51;
/** Building type of each monument subkind whose progress has its own getter; others use the mausoleum's. */
const SUBKIND_TYPE = Object.freeze({
  [Subkind.sunTemple]: BuildingType.SunTemple, [Subkind.lighthouse]: BuildingType.Lighthouse,
  [Subkind.library]: BuildingType.AlexandriaLibrary, [Subkind.caesareum]: BuildingType.Caesareum,
  [Subkind.smallTomb]: BuildingType.SmallRoyalTomb, [Subkind.mediumTomb]: BuildingType.MediumRoyalTomb,
  [Subkind.largeTomb]: BuildingType.LargeRoyalTomb, [Subkind.grandTomb]: BuildingType.GrandRoyalTomb,
  [Subkind.abuSimbel]: BuildingType.AbuSimbel,
});
/** Stone an unstarted monument needs, in hundredths (small obelisk, large obelisk, sun temple and mausoleum). */
const NEEDED = Object.freeze({ smallObelisk: 10000, largeObelisk: 20000, sunTemple: 22000, mausoleum: 24000 });
/** Obelisk building type of the small obelisk goal (ScenarioMonumentSlotObeliskType 207 + size). */
const SMALL_OBELISK_TYPE = BuildingType.SmallObelisk;
/** Detail entry of a monument under construction, the percent word and the completed wait in months. */
const DETAIL_ENTRY = 13;
const PERCENT_WORD = 2;
const COMPLETED_WAIT_MONTHS = 12;
/** Sphinx stages of a finished sphinx (the stage times 100 over 16 is its percent). */
const SPHINX_STAGES = 16;
/** Monument row buttons (pageButtons[14][5 + i]: 38..598 by 278 + 42 * i .. 320 + 42 * i) and the text insets. */
const MONUMENT_ROW = Object.freeze({ x: 38, y: 278, width: 560, height: 42, step: 42, textX: 8, firstLineY: 8, secondLineY: 24 });
const MONUMENT_SLOTS = 3;
/** Inner panel of the monument rows (at 38, 282, 35 by 8 blocks). */
const INNER = Object.freeze({ x: 38, y: 282, width: 35, height: 8 });
/** Background of the page (AdvisorDrawProvisionPanel): the inner panel, the portrait and the title lines. */
const BACKGROUND = Object.freeze({ innerX: 32, innerY: 53, innerWidth: 36, innerHeight: 14, portraitTag: 397, portrait: 12,
  portraitX: 10, portraitY: 10, titleX: 60, titleY: 12, kindsY: 30, noneX: 84, noneY: 140 });
/** Fonts of the page: the title, the small note (fonts[0]) and the rows and body (FontHeading). */
const Font = Object.freeze({ Title: "Title", Small: "Black", Heading: "White" });

/** Text groups of the provision rows: the resource names, and the monument text group (units and "complete"). */
const RESOURCE_NAMES = 23;
/** Provision row layout (MonumentProvisionDrawLive): the picture, the missing amount and the stock columns. */
const PROVISION = Object.freeze({ iconX: 40, amountX: 60, stockX: 300, top: 66, step: 42, buttonTop: 58, buttonLeft: 38, buttonWidth: 560, buttonHeight: 42 });
/** Image tag of the resource pictures. */
const RESOURCES_TAG = 713;
/** Number of provision row buttons (the native page has five) and of all row rectangles of the page (the monuments page buttons). */
const PROVISION_BUTTONS = 5;
const PAGE_BUTTONS = 8;
/** Last resource listed and the resources whose row is skipped (resourceSkip of MonumentProvisionLive.c, resources 1 to 30). */
const LAST_PROVISION_RESOURCE = 30;
const SKIPPED = new Set([2, 3, 4, 5, 6, 7, 9, 11, 12, 14, 16, 21, 22, 27, 29]);
/** First resource of the special units and which of them count by default (table of the 24..35 resources). */
const SPECIAL_FIRST = 24;
const SPECIAL_LAST = 35;
const SPECIAL_BY_DEFAULT = Object.freeze([0, 0, 0, 1, 1, 1, 0, 1, 1, 1, 1, 0]);
/** Resources with a one by one unit besides the special ones. */
const ONE_BY_ONE = new Set([10, 28]);
/** Entry offset of the name of a goods counted by single pieces, and the monument texts of "complete", units and plural. */
const SINGLE_NAME_OFFSET = 54;
const Entry = Object.freeze({ Units: 1, Complete: 2, OnePiece: 57, Pieces: 58 });

/**
 * Whether a resource uses its own unit (Special in MonumentProvisionLive.c).
 * @param {number} resource resource id
 * @returns {boolean} true for the special resources
 */
function isSpecial(resource) {
  return resource >= SPECIAL_FIRST && resource <= SPECIAL_LAST && !SPECIAL_BY_DEFAULT[resource - SPECIAL_FIRST];
}

/**
 * Whether the amounts of a resource are counted in single pieces (SingleUnits in MonumentProvisionLive.c).
 * @param {number} resource resource id
 * @returns {boolean} true when counted in pieces
 */
function isSingleUnit(resource) {
  return isSpecial(resource) || ONE_BY_ONE.has(resource);
}

/**
 * Draws the provision rows of the monuments page (the first part of MonumentProvisionDrawLive): the resources the
 * monuments still need, with the missing amount and the stock. Each of the first five rows is a button that opens the
 * burial goods window. As in the native, rows past the fifth still draw: their border uses the rectangle of a monument row
 * (the sixth to eighth page buttons) and lights with that row's focus; past the eighth the native reads beyond its table,
 * so no border is drawn.
 * @param {object} context the port context with the texts and images
 * @param {object} data the page data `{ state, burialActions }`
 * @param {Array<HTMLElement[]>} monumentFrames collects, by monument button, the borders its focus lights
 * @returns {Promise<object[]>} the nodes of the rows
 */
async function provisionRows(context, data, monumentFrames) {
  const state = data.state;
  const nodes = [];
  if (state?.scenarioMetadata && countProvisionKinds(state, 0) !== 0) {
    let row = 0;
    for (let resource = 1; resource <= LAST_PROVISION_RESOURCE; resource += 1) {
      if (SKIPPED.has(resource) || burialRequired(state, resource) <= 0) continue;
      const top = PROVISION.top + PROVISION.step * row;
      let amount = burialRequired(state, resource) - burialDelivered(state, resource);
      if (!isSingleUnit(resource)) amount = Math.imul(amount, 100);
      nodes.push(await sprite(context, RESOURCES_TAG, resource, PROVISION.iconX, top));
      const box = row < PROVISION_BUTTONS
        ? { x: PROVISION.buttonLeft, y: PROVISION.buttonTop + PROVISION.step * row, width: PROVISION.buttonWidth, height: PROVISION.buttonHeight }
        : { x: MONUMENT_ROW.x, y: MONUMENT_ROW.y + MONUMENT_ROW.step * (row - PROVISION_BUTTONS), width: MONUMENT_ROW.width, height: MONUMENT_ROW.height };
      const frame = row < PAGE_BUTTONS ? border(box.x, box.y, box.width, box.height) : null;
      let nameEntry = resource;
      if (isSpecial(resource) || (ONE_BY_ONE.has(resource) && amount > 1)) nameEntry = resource + SINGLE_NAME_OFFSET;
      const runs = amount !== 0 ? [{ number: amount }] : [{ text: runText(context, TEXTS, Entry.Complete) }];
      const texts = await penLine(context, PROVISION.amountX, top, [...runs, { text: runText(context, RESOURCE_NAMES, nameEntry) }], "White");
      let stock = state.city.resourcesStored?.[resource] ?? 0;
      if (isSingleUnit(resource)) stock = Math.trunc(stock / 100);
      const unit = isSpecial(resource) ? (stock === 1 ? Entry.OnePiece : Entry.Pieces) : Entry.Units;
      texts.push(...await penLine(context, PROVISION.stockX, top, [{ number: stock }, { text: runText(context, TEXTS, unit) }], "White"));
      if (row < PROVISION_BUTTONS) {
        // The row's button holds its border and texts.
        const index = row;
        const area = el("button", { type: "button", class: "plain", "aria-label": gameText(context, RESOURCE_NAMES, resource), onclick: () => data.burialActions?.open?.(index) });
        area.addEventListener("pointerenter", () => frame.classList.add("focused"));
        area.addEventListener("pointerleave", () => frame.classList.remove("focused"));
        nodes.push(hold(place(area, box.x, box.y, box.width, box.height), frame, ...texts));
      } else if (frame) {
        // A later row's border lies in a monument row; that row's button holds it.
        nodes.push(...texts);
        (monumentFrames[row - PROVISION_BUTTONS] ??= []).push(frame);
      } else {
        nodes.push(...texts);
      }
      row += 1;
    }
  }
  return nodes;
}

/**
 * Message base of a pyramid style (LocalMonumentLine).
 * @param {number} style pyramid style subkind (1 bent, 2 mudbrick, 3 stepped, 4 pyramid)
 * @returns {number} the base of the pyramid's message entries
 */
export function pyramidBase(style) {
  return PYRAMID_BASE[style] ?? PYRAMID_DEFAULT_BASE;
}

/**
 * Whether the completed wait shows (CompletedWait): the reserved flag is clear and twelve months have passed.
 * @param {object} city the player record
 * @returns {boolean} true when the completed wait message shows
 */
function completedWait(city) {
  return (city.reservedWaitFlag ?? 0) === 0 && (city.reservedWaitMonths ?? 0) >= COMPLETED_WAIT_MONTHS;
}

/**
 * Progress of a started non-pyramid monument by its subkind (the progress switch of LocalMonumentLine).
 * @param {object} state city state with city and buildings
 * @param {number} subkind monument subkind
 * @param {number} building id of the monument's building record
 * @returns {number} the percent
 */
function monumentProgress(state, subkind, building) {
  if (subkind === Subkind.sphinx) return Math.trunc(Math.imul(state.city?.sphinxStage ?? 0, 100) / SPHINX_STAGES);
  if (subkind === Subkind.obelisk) return state.buildings?.[building]?.pyramidWorkPhase ?? 0;
  const row = COMPLEX_ROWS[SUBKIND_TYPE[subkind]] ?? COMPLEX_ROWS[BuildingType.Mausoleum];
  return row.progress(state.buildings, building, state);
}

/**
 * Lines of one monument goal (LocalMonumentLine): the message and detail entries of group 199, the percent (100 when
 * none shows), the stone needed and provided in hundredths for an unstarted obelisk, sun temple or mausoleum, and
 * whether the row draws the focus highlight (an unfinished monument other than the mausoleum).
 * @param {object} state city state with city, buildings and goalDefinitionIds
 * @param {number} slot monument slot 0..2
 * @param {{kind: number, subkind: number}} definition the slot's goal definition
 * @returns {{message: number, detail: number, percent: number, provided: number, needed: number, highlight: boolean}}
 */
export function monumentLine(state, slot, definition) {
  const city = state.city ?? {};
  const line = { message: 0, detail: 0, percent: 100, provided: 0, needed: 0, highlight: false };
  const started = city.monumentDefinitionIds?.[slot] ?? 0;
  const building = city.monumentBuildingIds?.[slot] ?? 0;
  if (definition.kind === Kind.pyramid) {
    const base = pyramidBase(definition.subkind);
    if (!started) return { ...line, message: base + 14, detail: base + 15 };
    const percent = pyramidBuildProgressReport(state, building).percent;
    if (percent < 100) return { ...line, percent, message: base + 16, detail: DETAIL_ENTRY, highlight: true };
    return { ...line, message: base + (completedWait(city) ? 17 : 18) };
  }
  const subkind = definition.subkind;
  const base = MONUMENT_BASE[subkind] ?? MAUSOLEUM_BASE;
  if (!started) {
    const stored = city.resourcesStored ?? [];
    let needed = 0;
    let provided = 0;
    if (subkind === Subkind.obelisk) {
      const goal = monumentDefinitionOf(state.goalDefinitionIds?.[slot] ?? 0);
      const type = goal.kind === Kind.monument && goal.subkind === Subkind.obelisk ? SMALL_OBELISK_TYPE + (goal.size !== 0 ? 1 : 0) : 0;
      needed = type === SMALL_OBELISK_TYPE ? NEEDED.smallObelisk : NEEDED.largeObelisk;
      provided = stored[ResourceId.Granite] ?? 0;
    } else if (subkind === Subkind.sunTemple) {
      needed = NEEDED.sunTemple;
      provided = stored[ResourceId.Sandstone] ?? 0;
    } else if (base === MAUSOLEUM_BASE) {
      needed = NEEDED.mausoleum;
      provided = stored[ResourceId.Sandstone] ?? 0;
    }
    return { ...line, message: base, detail: base + 1, needed, provided };
  }
  const progress = monumentProgress(state, subkind, building);
  if (progress < 100) return { ...line, percent: progress, message: base + 2, detail: DETAIL_ENTRY, highlight: base !== MAUSOLEUM_BASE };
  if (base === MAUSOLEUM_BASE) return { ...line, message: base + (completedWait(city) ? 3 : 4) };
  return { ...line, message: base + 3 };
}

/**
 * Progress of the monument of a slot for the row click (MonumentAdvisorGoto): null for a record that is no monument.
 * @param {object} state city state with city and buildings
 * @param {number} building id of the slot's monument building record
 * @returns {number|null} the percent
 */
function gotoProgress(state, building) {
  const record = state.buildings?.[building];
  const type = record?.buildingType;
  if (type === BuildingType.Pyramid) return pyramidBuildProgressReport(state, building).percent;
  if (type === BuildingType.SmallObelisk || type === BuildingType.LargeObelisk) return record.pyramidWorkPhase ?? 0;
  if (type === BuildingType.Sphinx) return (state.city?.sphinxStage ?? 0) >= SPHINX_STAGES ? 100 : 0;
  const row = COMPLEX_ROWS[type];
  return row ? row.progress(state.buildings, building, state) : null;
}

/**
 * Centres the city on the unfinished monument of a slot and closes the advisors (MonumentAdvisorGoto); a finished
 * monument or an empty slot does nothing.
 * @param {object} state city state with city and buildings
 * @param {number} slot monument slot (the row button parameter)
 * @param {(tile: {x: number, y: number}) => void} goTo focuses the city view on a tile and closes the advisors
 * @returns {void}
 */
export function monumentGoto(state, slot, goTo) {
  const building = state.city?.monumentBuildingIds?.[slot] ?? 0;
  const progress = gotoProgress(state, building);
  if (progress === null || progress >= 100) return;
  const offset = state.buildings[building].gridOffset ?? 0;
  goTo({ x: offset % MAP_SIDE, y: Math.floor(offset / MAP_SIDE) });
}

/**
 * Draws the monuments page: the background (AdvisorDrawProvisionPanel), the provision rows and the monument rows
 * (MonumentProvisionDrawLive). `data.monumentGoto` handles a click on a monument row.
 * @param {object} context the port context with the texts
 * @param {object} data the page data `{ state, burialActions, monumentGoto }`
 * @returns {Promise<object[]>} the page nodes
 */
export async function monumentsPage(context, data) {
  const state = data.state ?? {};
  const B = BACKGROUND;
  // The title is the stored text: the text beside it starts where the title's width ends, its end spaces counted.
  const title = runText(context, TEXTS, 0);
  const nodes = [
    panel(0, 0, 40, 27),
    innerPanel(B.innerX, B.innerY, B.innerWidth, B.innerHeight),
    await sprite(context, B.portraitTag, B.portrait, B.portraitX, B.portraitY),
    text(B.titleX, B.titleY, title, Font.Title),
  ];
  if (state.scenarioMetadata && countProvisionKinds(state, 0) !== 0) {
    const width = await context.fonts.penAdvance(title, GameFont[Font.Title]);
    nodes.push(text(B.titleX + width, B.kindsY, gameText(context, TEXTS, 3), Font.Small));
  } else {
    nodes.push(text(B.noneX, B.noneY, gameText(context, TEXTS, 12), Font.Heading));
  }
  const frames = [];
  nodes.push(...await provisionRows(context, data, frames), innerPanel(INNER.x, INNER.y, INNER.width, INNER.height));
  const R = MONUMENT_ROW;
  let row = 0;
  /** Texts of each monument row, held by the row button drawn on them. */
  const rowNodes = [];
  for (let slot = 0; slot < MONUMENT_SLOTS; slot += 1) {
    const definition = state.goalDefinitionIds?.[slot] ?? 0;
    if (definition <= 0) continue;
    const line = monumentLine(state, slot, monumentDefinitionOf(definition));
    const x = R.x + R.textX;
    const top = R.y + R.step * row;
    const frame = line.highlight ? border(R.x, top, R.width, R.height, true) : null;
    if (frame) frame.style.visibility = "hidden";
    const drawn = (rowNodes[row] ??= []);
    // Each run is the stored text: the spaces at its ends move the pen of the runs after it.
    const first = [{ text: runText(context, TEXTS, line.message) }];
    if (line.percent < 100) first.push({ number: line.percent, suffix: "%" }, { text: runText(context, TEXTS, PERCENT_WORD) });
    if (line.needed !== 0) first.push({ number: Math.trunc(line.needed / 100) });
    drawn.push(...await penLine(context, x, top + R.firstLineY, first, Font.Heading));
    const second = [];
    if (line.detail !== 0) second.push({ text: runText(context, TEXTS, line.detail) });
    if (line.needed !== 0) {
      second.push({ number: Math.trunc(line.provided / 100) }, { text: runText(context, TEXTS, line.provided === 100 ? Entry.OnePiece : Entry.Pieces) });
    }
    if (second.length) drawn.push(...await penLine(context, x, top + R.secondLineY, second, Font.Heading));
    if (frame) (frames[row] ??= []).push(frame);
    row += 1;
  }
  /* The three row buttons always exist; button i goes to the monument of slot i, whichever row shows it.
     Each button holds the borders and texts drawn in its row. */
  for (let button = 0; button < MONUMENT_SLOTS; button += 1) {
    const top = R.y + R.step * button;
    const area = el("button", { type: "button", class: "plain", onclick: () => data.monumentGoto?.(button) });
    for (const frame of frames[button] ?? []) {
      const highlight = frame.classList.contains("focused");
      area.addEventListener("pointerenter", () => { if (highlight) frame.style.visibility = "visible"; else frame.classList.add("focused"); });
      area.addEventListener("pointerleave", () => { if (highlight) frame.style.visibility = "hidden"; else frame.classList.remove("focused"); });
    }
    nodes.push(hold(place(area, R.x, top, R.width, R.height), ...(frames[button] ?? []), ...(rowNodes[button] ?? [])));
  }
  return nodes;
}
