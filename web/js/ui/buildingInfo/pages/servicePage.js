/**
 * Service building info page (InfoServicesDraw* in BuildingInfoServicesLive.c, through Start, Service and
 * ServiceState): the title, the service state line, the workers block, and the description of the schools.
 */
import { BuildingType, ResourceId } from "../../../sim/buildMenu.js";
import { border, hitArea, penLine, runText } from "../../advisors/advisorPage.js";
import { openFestivalWindow } from "../../festivalWindow.js";
import { runtimeImageUrl } from "../../runtimeImage.js";
import { changeTaxRate } from "../../../sim/finance.js";
import { setSalaryRank } from "../../../sim/ratings.js";
import { salaryPage } from "../../advisors/requestDialogs.js";
import { el, hold, place } from "../../dom.js";
import {
  BLOCK, WIDTH_BLOCKS, ImageTag, frameTitle, hasRoad, noRoadNode, workersNodes, employmentNodes, innerPanel, sprite,
  text, centred, multiline, gameText, WIDTH, HINT_GROUP, HINT_RIGHT_CLICK,
} from "../buildingInfoPage.js";
import { holdable } from "../../holdRepeat.js";

/**
 * Text group, title entry and help id of each service (the Start and Service calls of the native draws).
 */
export const SERVICE_SPECS = Object.freeze(new Map([
  [BuildingType.Bandstand, { help: 72, group: 71 }],
  [BuildingType.Zoo, { help: 479, group: 308 }],
  [BuildingType.Courthouse, { help: 76, group: 176 }],
  [BuildingType.TaxCollector, { help: 80, group: 106 }],
  [BuildingType.TaxCollectorUp, { help: 80, group: 106 }],
  [BuildingType.PersonalMansion, { help: 78, group: 41 }],
  [BuildingType.FamilyMansion, { help: 78, group: 41 }],
  [BuildingType.DynastyMansion, { help: 78, group: 41 }],
  [BuildingType.VillagePalace, { help: 77, group: 41 }],
  [BuildingType.TownPalace, { help: 77, group: 41 }],
  [BuildingType.VillagePalaceUp, { help: 77, group: 41 }],
  [BuildingType.TownPalaceUp, { help: 77, group: 41 }],
  [BuildingType.CityPalace, { help: 77, group: 41 }],
  [BuildingType.NativeHut, { help: 0, group: 131 }],
  [BuildingType.NativeMeeting, { help: 0, group: 132 }],
  [BuildingType.NativeCrops, { help: 0, group: 133 }],
  [BuildingType.Booth, { help: 71, group: 72 }],
  [BuildingType.SenetHouse, { help: 74, group: 73 }],
  [BuildingType.Pavilion, { help: 73, group: 74 }],
  [BuildingType.Conservatory, { help: 75, group: 75 }],
  [BuildingType.DanceSchool, { help: 75, group: 76 }],
  [BuildingType.JugglerSchool, { help: 75, group: 77 }],
  [BuildingType.BullfightSchool, { help: 75, group: 78 }],
  [BuildingType.Apothecary, { help: 65, group: 81 }],
  [BuildingType.Mortuary, { help: 66, group: 82 }],
  [BuildingType.Physician, { help: 64, group: 83 }],
  [BuildingType.Dentist, { help: 63, group: 84 }],
  [BuildingType.ScribalSchool, { help: 68, group: 85 }],
  [BuildingType.Library, { help: 70, group: 87 }],
  [BuildingType.PoliceStation, { help: 86, group: 88 }],
  [BuildingType.Firehouse, { help: 355, group: 164 }],
  [BuildingType.Oracle, { help: 67, group: 110 }],
  [BuildingType.FestivalSquare, { help: 366, group: 188 }],
  [BuildingType.ArchitectPost, { help: 81, group: 104 }],
  [BuildingType.MissionPost, { help: 8, group: 134 }],
]));

/** Entry of the working service state (Service and ServiceState: 3 when workers are present). */
const WORKING_ENTRY = 3;
const NO_WORKERS_ENTRY = 2;
/** Window y of the service state line and of the mission post text (ServiceState y+56, MissionPost y+106). */
const STATE_Y = 56;
const MISSION_Y = 106;
/** Firehouse description bottom (Description bottom 113). */
const DESCRIPTION_BOTTOM = 113;
const DESCRIPTION_ENTRY = 1;
/** Text width of the info page lines in pixels (Multiline: window width minus 4 blocks). */
const TEXT_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
/** Text group and entry of the "no road" line, and the employee inner panel of a venue (VenueWorkers y 138). */
const VENUE_WORKERS_Y = 138;
const WORKERS_Y = 136;
/** Window y of the second staffing line of the walker states (LocalWalkerState y+72). */
const STAFFING_Y = 72;
/** Text group of the amount words, the show-days entry and the plain venue stock entry (InfoTextDrawAmount). */
const AMOUNT_GROUP = 8;
const SHOW_DAYS_ENTRY = 44;
const VENUE_STOCK_ENTRY = 10;
/** Resource goods text group (stock lines name the resource). */
const GOODS_GROUP = 23;
/** Percent steps of the staffing text (Staffing): the entry offset by the worker share. */
const STAFFING_STEPS = Object.freeze([[100, 0], [75, 1], [50, 2], [25, 3]]);
const STAFFING_NONE = 4;
/** Tax arrows of the palace and tax collector windows (infoTaxArrows at the window offset 226, -37). */
const TAX_ARROWS = Object.freeze([
  { image: 18, x: 406, width: 18, step: -1, label: "Lower the tax rate" },
  { image: 16, x: 430, width: 16, step: 1, label: "Raise the tax rate" },
]);
const TAX_ARROW_TOP = 33;
const TAX_ARROW_HEIGHT = 24;

/**
 * Worker share of the building in percent (the details.workerPercentage of the window: workers * 100 / laborers).
 * @param {{numWorkers: number}} building building record fields
 * @param {number} laborers laborers the building employs
 * @returns {number} percent, 0 when the building employs nobody
 */
export function workerPercentage(building, laborers) {
  return laborers === 0 ? 0 : Math.trunc(((building.numWorkers ?? 0) * 100) / laborers);
}

/**
 * Staffing text entry (Staffing): the base entry plus 0 to 4 by the worker share.
 * @param {object} view window view
 * @param {number} base first entry
 * @returns {number} the entry
 */
function staffing(view, base) {
  const percent = workerPercentage(view.building, view.laborers ?? 0);
  const step = STAFFING_STEPS.find(([from]) => percent >= from);
  return base + (step ? step[1] : STAFFING_NONE);
}

/** One black multiline text of the page at window y (Multiline: x 32, window width minus 4 blocks). */
function line(context, group, entry, y) {
  return multiline(32, y, TEXT_WIDTH, [gameText(context, group, entry)]);
}

/** The "no road" line or the given line at y (the roadAccess check of the service draws). */
function roadOr(context, view, y, group, entry) {
  return hasRoad(view.building) ? line(context, group, entry, y) : noRoadNode(context, y);
}

/** Description at the bottom of the window (Description: entry 1 at height - bottom). */
function description(context, view, group, bottom) {
  return line(context, group, DESCRIPTION_ENTRY, view.heightBlocks * BLOCK - bottom);
}

/** Venue workers block: the inner panel of `blocks` blocks and the employment at y 138 (VenueWorkers). */
async function venueWorkers(context, view, blocks) {
  return [
    innerPanel(16, WORKERS_Y, WIDTH_BLOCKS - 2, blocks),
    ...await employmentNodes(context, VENUE_WORKERS_Y, view.building, view.laborers ?? 0, view.cityPopulation ?? 0, view.allocated ?? false),
  ];
}

/**
 * Show days line (ShowDays): the "no show" text, or the days text with the days left times two (green).
 * @param {object} context game context
 * @param {number} group text group
 * @param {number} noShow entry shown without a show
 * @param {number} daysText entry in front of the days
 * @param {number} days show days counter of the building
 * @param {number} dy window y of the line
 * @returns {Promise<object[]>} nodes
 */
async function showDays(context, group, noShow, daysText, days, dy) {
  if (!days) return [text(32, dy, [gameText(context, group, noShow)], "Green")];
  return penLine(context, 32, dy, [
    { text: runText(context, group, daysText) },
    { amount: { value: days * 2, word: (plural) => runText(context, AMOUNT_GROUP, SHOW_DAYS_ENTRY + (plural ? 1 : 0)) } },
  ], "Green");
}

/**
 * Venue stock line (VenueStock): the resource image, the label and the stored amount of the venue.
 * @param {object} context game context
 * @param {number} resource resource id
 * @param {number} iconX window x of the icon
 * @param {number} textX window x of the label
 * @param {number} group label text group
 * @param {number} entry label entry
 * @param {number} amount stored amount
 * @returns {Promise<object[]>} nodes
 */
async function venueStock(context, resource, iconX, textX, group, entry, amount) {
  return [
    await sprite(context, ImageTag.Resources, resource, iconX, 36),
    ...await penLine(context, textX, 40, [
      { text: runText(context, group, entry) },
      { amount: { value: amount < 1 ? 0 : amount, word: (plural) => runText(context, AMOUNT_GROUP, VENUE_STOCK_ENTRY + (plural ? 1 : 0)) } },
    ], "Black"),
  ];
}

/**
 * Stock line of a school or the mortuary (Stock): the resource image, the stored number and the resource name.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} resource resource id
 * @returns {Promise<object[]>} nodes
 */
async function stockLine(context, view, resource) {
  return [
    await sprite(context, ImageTag.Resources, resource, 20, 30),
    ...await penLine(context, 40, 35, [{ number: view.building.storedAmount ?? 0 }, { text: runText(context, GOODS_GROUP, resource) }], "Black"),
  ];
}

/**
 * Money kept line (MoneyKept): a label and the building's money as an amount.
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} group label text group
 * @param {number} entry label entry
 * @param {number} dx window x of the label
 * @param {number} dy window y of the line
 * @returns {Promise<object[]>} nodes
 */
async function moneyKept(context, view, group, entry, dx, dy) {
  return penLine(context, dx, dy, [
    { text: runText(context, group, entry) },
    { amount: { value: view.building.moneyValue | 0, word: (plural) => runText(context, AMOUNT_GROUP, plural ? 1 : 0) } },
  ], "Black");
}

/** Money icon of the palaces, mansions and tax collectors (MoneyIcon: resource image 21 at 16, 36). */
function moneyIcon(context) {
  return sprite(context, ImageTag.Resources, 21, 16, 36);
}

/**
 * Tax rate line and the two tax arrows of the palaces and tax collectors (MoneyAndTax).
 * @param {object} context game context
 * @param {object} view window view
 * @param {number} group text group of the money label
 * @param {number} dx window x of the money label
 * @returns {Promise<object[]>} nodes
 */
async function moneyAndTax(context, view, group, dx) {
  const nodes = await moneyKept(context, view, group, 2, dx, 43);
  nodes.push(...await penLine(context, 260, 43, [
    { text: runText(context, 60, 1) }, { text: `@${view.state.city.taxRate ?? 0}%` },
  ], "Black"));
  for (const arrow of TAX_ARROWS) {
    const picture = el("img", { alt: "", src: await runtimeImageUrl(context, arrow.image) });
    const button = el("button", {
      type: "button", class: "image-button", "aria-label": arrow.label,
      onclick: () => { changeTaxRate(view.state, arrow.step); void view.redraw?.(); },
    }, picture);
    button.style.justifyContent = "flex-start";
    nodes.push(place(holdable(button), arrow.x, TAX_ARROW_TOP, arrow.width, TAX_ARROW_HEIGHT));
  }
  return nodes;
}

/** Walker state of the firehouse, architect post, police station and courthouse (LocalWalkerState). */
function walkerState(context, view, group) {
  const building = view.building;
  if (!hasRoad(building)) return [noRoadNode(context, STATE_Y)];
  if ((building.numWorkers ?? 0) === 0) return [line(context, group, 9, STATE_Y)];
  return [line(context, group, building.walkerId ? 2 : 3, STATE_Y), line(context, group, staffing(view, 4), STAFFING_Y)];
}

/** Pavilion state entry (InfoServicesDrawPavilion): by the workers and the shows running. */
function pavilionEntry(building) {
  const juggling = building.jugglerShowDays ? 1 : 0;
  const music = building.musicianShowDays ? 1 : 0;
  const dancing = building.templeUpgrade ? 1 : 0;
  const shows = juggling + music + dancing;
  if ((building.numWorkers ?? 0) < 1) return 10;
  if (shows === 0) return 2;
  if (shows === 3) return 3;
  if (dancing && music) return 4;
  if (dancing && juggling) return 5;
  if (music && juggling) return 6;
  if (juggling) return 7;
  return music ? 8 : 9;
}

/** Bandstand state entry, or -1 for none (InfoServicesDrawBandstand). */
function bandstandEntry(building) {
  if ((building.numWorkers ?? 0) < 1) return 6;
  if (building.activeShowCount === 0) return 2;
  if (building.activeShowCount === 2) return 3;
  if (building.musicianShowDays) return 4;
  return building.jugglerShowDays ? 5 : -1;
}

/** Booth state entry, or -1 for none (InfoServicesDrawBooth). */
function boothEntry(building) {
  if ((building.numWorkers ?? 0) < 1) return 4;
  if (building.activeShowCount === 0) return 2;
  return building.jugglerShowDays ? 3 : -1;
}

/**
 * The entertainment venues (InfoServicesDrawBandstand, Booth, SenetHouse, Zoo and Pavilion).
 * @param {object} context game context
 * @param {object} view window view
 * @param {{group: number}} spec service spec
 * @returns {Promise<object[]|null>} nodes, or null when the type is not a venue
 */
async function venuePage(context, view, spec) {
  const { building, type } = view;
  const group = spec.group;
  const nodes = frameTitle(context, view.heightBlocks, group, 0);
  const pick = (entry) => (entry >= 0 ? [roadOr(context, view, STATE_Y, group, entry)] : [hasRoad(building) ? null : noRoadNode(context, STATE_Y)].filter(Boolean));
  switch (type) {
    case BuildingType.Bandstand:
      nodes.push(...pick(bandstandEntry(building)), ...await venueWorkers(context, view, 7));
      nodes.push(...await showDays(context, group, 9, 10, building.jugglerShowDays, 182));
      nodes.push(...await showDays(context, group, 7, 8, building.musicianShowDays, 202));
      return nodes;
    case BuildingType.Booth:
      nodes.push(...pick(boothEntry(building)), ...await venueWorkers(context, view, 6));
      nodes.push(...await showDays(context, group, 5, 6, building.jugglerShowDays, 182));
      return nodes;
    case BuildingType.SenetHouse:
      nodes.push(...await venueStock(context, ResourceId.Beer, 32, 60, group, 7, building.storedAmount ?? 0));
      if (!hasRoad(building)) nodes.push(noRoadNode(context, STATE_Y));
      else if ((building.numWorkers ?? 0) < 1) nodes.push(line(context, group, 4, STATE_Y));
      nodes.push(...await venueWorkers(context, view, 6));
      return nodes;
    case BuildingType.Zoo: {
      nodes.push(...await venueStock(context, ResourceId.GameMeat, 32, 60, group, 6, building.storedAmount ?? 0));
      nodes.push(...await venueStock(context, ResourceId.Straw, 255, 280, group, 7, building.secondaryInputStock ?? 0));
      const entry = (building.numWorkers ?? 0) < 1 ? 4 : (building.storedAmount ?? 0) < 1 ? 2 : (building.secondaryInputStock ?? 0) < 1 ? 3 : 1;
      nodes.push(roadOr(context, view, STAFFING_Y, group, entry), ...await venueWorkers(context, view, 6));
      return nodes;
    }
    case BuildingType.Pavilion:
      nodes.push(roadOr(context, view, STATE_Y, group, pavilionEntry(building)), ...await venueWorkers(context, view, 6));
      nodes.push(...await showDays(context, group, 11, 12, building.jugglerShowDays, 182));
      nodes.push(...await showDays(context, group, 13, 14, building.musicianShowDays, 197));
      nodes.push(...await showDays(context, group, 15, 16, building.templeUpgrade, 212));
      return nodes;
    default:
      return null;
  }
}

/** Click rectangle of the salary row of the mansion page (the salary button record of the info window program data). */
const SALARY_BUTTON = Object.freeze({ x: 40, y: 61, width: 325, height: 25 });

/** Palace types drawn by InfoServicesDrawPalace (catalog entries 84, 85 and 187 to 189). */
const PALACES = new Set([BuildingType.VillagePalace, BuildingType.TownPalace, BuildingType.VillagePalaceUp,
  BuildingType.TownPalaceUp, BuildingType.CityPalace]);
/** Oracle: title at y 12, the right-click hint 24 above the bottom and the description at 143 (InfoServicesDrawOracle). */
const ORACLE_TITLE_Y = 12;
const ORACLE_HINT_BOTTOM = 24;
const ORACLE_DESCRIPTION_BOTTOM = 143;
/** Festival texts: the festival group 58, the festival messages 295 and the month names 160. */
const FESTIVAL_GROUP = 58;
const FESTIVAL_MESSAGES = 295;
const MONTH_NAMES = 160;
/** Click rectangle of the hold-festival line; its border starts one pixel higher. */
const FESTIVAL_BUTTON = Object.freeze({ x: 82, y: 154, width: 300, height: 20 });
/** Month entries of the amount words (group 8, entries 4 and 5). */
const MONTHS_ENTRY = 4;

/**
 * Oracle page (InfoServicesDrawOracle): the title, the right-click hint and the description.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {object[]} nodes
 */
function oraclePage(context, view) {
  const bottom = view.heightBlocks * BLOCK;
  return [
    ...frameTitle(context, view.heightBlocks, 110, 0, ORACLE_TITLE_Y),
    centred(0, bottom - ORACLE_HINT_BOTTOM, WIDTH, [gameText(context, HINT_GROUP, HINT_RIGHT_CLICK)]),
    description(context, view, 110, ORACLE_DESCRIPTION_BOTTOM),
  ];
}

/**
 * Festival status of an unplanned festival (UnplannedFestival): the "no festival" or waiting line centred at y 154,
 * and the message entry by the months since the last festival.
 * @param {object} context game context
 * @param {object} city player record
 * @param {object[]} nodes page nodes, given the status line
 * @returns {number} festival message entry
 */
function unplannedFestival(context, city, nodes) {
  const m = city.monthsSinceFestival ?? 0;
  if ((city.festivalWaitA ?? 0) === 0 || (city.festivalWaitB ?? 0) === 0) {
    nodes.push(centred(82, 154, 300, [gameText(context, FESTIVAL_GROUP, 16)], "White"));
    return m < 2 ? 0 : m < 7 ? 1 : m < 13 ? 2 : m < 19 ? 3 : m < 25 ? 4 : m < 31 ? 5 : 6;
  }
  nodes.push(centred(82, 154, 300, [gameText(context, FESTIVAL_GROUP, 52)], "White"));
  return m < 2 ? 7 : m < 7 ? 8 : 9;
}

/**
 * Festival status of a planned festival (PlannedFestival): the preparing or planned line at (102, 154) with "next
 * month" or the month name, and the message entry by the size and the months left.
 * @param {object} context game context
 * @param {object} state city state (city, month)
 * @param {number} size festival size
 * @param {object[]} nodes page nodes, given the status line
 * @returns {Promise<number>} festival message entry
 */
async function plannedFestival(context, state, size, nodes) {
  const city = state.city;
  const orderedMonths = size === 1 ? 2 : size === 2 ? 3 : 4;
  const oneMonthText = size === 1 ? 10 : size === 2 ? 20 : 31;
  const months = city.festivalMonthsLeft ?? 0;
  const until = months === 1 ? runText(context, FESTIVAL_GROUP, 54)
    : runText(context, MONTH_NAMES, (((months + (state.month ?? 0)) | 0) % 12));
  nodes.push(...await penLine(context, 102, 154, [
    { text: runText(context, FESTIVAL_GROUP, months > orderedMonths ? 53 : 34) }, { text: until },
  ], "White"));
  return (oneMonthText - 1 + months) | 0;
}

/**
 * Festival square page (InfoServicesDrawFestivalSquare): the description, the months since the last festival, the
 * festival status and its message in the inner panel.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
async function festivalSquarePage(context, view) {
  const city = view.state.city ?? {};
  const nodes = frameTitle(context, view.heightBlocks, 188, 0);
  nodes.push(line(context, 188, 1, 55), innerPanel(40, 118, WIDTH_BLOCKS - 5, 6));
  nodes.push(...await penLine(context, 112, 130, [
    { amount: { value: city.monthsSinceFestival ?? 0, word: (plural) => runText(context, AMOUNT_GROUP, MONTHS_ENTRY + (plural ? 1 : 0)) } },
    { text: runText(context, FESTIVAL_GROUP, 15) },
  ], "White"));
  const size = city.festivalSize ?? 0;
  const entry = size === 0 ? unplannedFestival(context, city, nodes) : await plannedFestival(context, view.state, size, nodes);
  nodes.push(multiline(56, 175, 380, [gameText(context, FESTIVAL_MESSAGES, entry)], "White"));
  if (size === 0) {
    const frame = border(FESTIVAL_BUTTON.x, FESTIVAL_BUTTON.y - 1, FESTIVAL_BUTTON.width, FESTIVAL_BUTTON.height, false);
    nodes.push(frame, hitArea(FESTIVAL_BUTTON.x, FESTIVAL_BUTTON.y, FESTIVAL_BUTTON.width, FESTIVAL_BUTTON.height,
      () => void openFestivalWindow(context, view.state, () => view.redraw?.(), true), city.festivalSquarePlaced ? frame : null));
  }
  return nodes;
}

/**
 * The money buildings: mansions, palaces, tax collectors and the courthouse.
 * @param {object} context game context
 * @param {object} view window view
 * @param {{group: number}} spec service spec
 * @returns {Promise<object[]|null>} nodes, or null when the type is not one of them
 */
async function moneyPage(context, view, spec) {
  const { building, type, heightBlocks } = view;
  const city = view.state.city;
  const group = spec.group;
  const isMansion = type === BuildingType.PersonalMansion || type === BuildingType.FamilyMansion || type === BuildingType.DynastyMansion;
  const isPalace = PALACES.has(type);
  if (isMansion) {
    const nodes = frameTitle(context, heightBlocks, group, type);
    nodes.push(await moneyIcon(context), ...await moneyKept(context, view, 106, 2, 48, 47), description(context, view, 103, 143));
    const salaryLine = await penLine(context, 44, 65, [
      { text: runText(context, 103, (city.rankClamped ?? 0) + 3) }, { number: city.salary ?? 0 }, { text: runText(context, 103, 2) },
    ], "Black");
    /* The salary row opens the salary window over the page (RequestOpenSalary from the info window, WindowSalaryFromInfo).
       Its button holds the salary line; the border, wider than the button, stays drawn under it. */
    const open = el("button", { type: "button", class: "plain", "aria-label": gameText(context, 103, (city.rankClamped ?? 0) + 3), onclick: () => { view.salaryOpen = true; view.redraw?.(); } });
    /* The dynasty mansion keeps the button but draws neither its border nor its line. */
    const placed = place(open, SALARY_BUTTON.x, SALARY_BUTTON.y, SALARY_BUTTON.width, SALARY_BUTTON.height);
    if (type === BuildingType.DynastyMansion) nodes.push(placed);
    else nodes.push(border(40, 61, 400, 25, false), hold(placed, ...salaryLine));
    if (view.salaryOpen) {
      const close = () => { view.salaryOpen = false; view.redraw?.(); };
      nodes.push(...await salaryPage(context, { state: view.state, requestActions: {
        setSalary: (rank) => { if (setSalaryRank(city, rank)) close(); }, closeDialog: close } }));
    }
    return nodes;
  }
  if (isPalace) {
    const nodes = frameTitle(context, heightBlocks, group, type);
    nodes.push(await moneyIcon(context), ...await moneyAndTax(context, view, 105, 32));
    if (!hasRoad(building)) nodes.push(noRoadNode(context, STATE_Y));
    nodes.push(...await workersNodes(context, view));
    return nodes;
  }
  if (type === BuildingType.TaxCollector || type === BuildingType.TaxCollectorUp) {
    const nodes = frameTitle(context, heightBlocks, group, 0);
    nodes.push(await moneyIcon(context), ...await moneyAndTax(context, view, 106, 35));
    const palace = view.state.buildings[city.palaceBuildingId];
    const palaceShare = palace ? workerPercentage(palace, view.state.laborConfig?.laborersOf?.(palace.buildingType) ?? 0) : 0;
    if (!hasRoad(building)) nodes.push(noRoadNode(context, STATE_Y));
    else {
      const entry = !city.palacePlaced ? 11 : palaceShare === 0 ? 12 : (building.numWorkers ?? 0) === 0 ? 10 : staffing(view, 5);
      nodes.push(line(context, 106, entry, STAFFING_Y));
    }
    nodes.push(...await workersNodes(context, view));
    return nodes;
  }
  if (type === BuildingType.Courthouse) {
    const nodes = frameTitle(context, heightBlocks, group, 0);
    nodes.push(...await moneyKept(context, view, 176, 9, 32, 43));
    const y = 63;
    if (!hasRoad(building)) nodes.push(noRoadNode(context, y));
    else if ((building.numWorkers ?? 0) === 0) nodes.push(line(context, 176, 2, y));
    else nodes.push(line(context, 176, building.walkerId ? 7 : 8, y), line(context, 176, 6 - staffing(view, 0), 83));
    nodes.push(...await workersNodes(context, view), description(context, view, 176, DESCRIPTION_BOTTOM));
    return nodes;
  }
  return null;
}

/**
 * Renders a service building from its spec.
 * @param {object} context game context
 * @param {object} view window view (building, type, heightBlocks, laborers, cityPopulation)
 * @param {{help:number, group:number}} spec service spec
 * @returns {Promise<object[]>} nodes
 */
export async function renderService(context, view, spec) {
  const { building, heightBlocks, type } = view;
  view.helpId = spec.help || null;
  if (type === BuildingType.Oracle) return oraclePage(context, view);
  if (type === BuildingType.FestivalSquare) return festivalSquarePage(context, view);
  const special = (await venuePage(context, view, spec)) ?? (await moneyPage(context, view, spec));
  if (special) return special;
  const nodes = frameTitle(context, heightBlocks, spec.group, 0);
  const isMission = spec.group === SERVICE_SPECS.get(BuildingType.MissionPost).group;
  if (isMission) {
    nodes.push(line(context, spec.group, DESCRIPTION_ENTRY, MISSION_Y));
    return nodes;
  }
  const native = [BuildingType.NativeHut, BuildingType.NativeMeeting, BuildingType.NativeCrops].includes(type);
  if (native) return [...nodes, description(context, view, spec.group, 143)];
  if (type === BuildingType.Conservatory || type === BuildingType.DanceSchool || type === BuildingType.JugglerSchool || spec.group === 78) {
    nodes.push(roadOr(context, view, STATE_Y, spec.group, (building.numWorkers ?? 0) < 1 ? 7 : staffing(view, 2)));
    nodes.push(...await workersNodes(context, view));
    return nodes;
  }
  if (type === BuildingType.PoliceStation || type === BuildingType.Firehouse || type === BuildingType.ArchitectPost) {
    nodes.push(...walkerState(context, view, spec.group));
    if (type === BuildingType.PoliceStation) {
      const city = view.state.city;
      nodes.push(...await penLine(context, 32, 104, [{ number: city.robberyCount ?? 0, suffix: runText(context, spec.group, 10) }], "Black"));
      nodes.push(...await penLine(context, 32, 119, [{ number: city.stolenAmountTotal ?? 0, suffix: runText(context, spec.group, 11) }], "Black"));
    }
    nodes.push(...await workersNodes(context, view));
    if (type === BuildingType.Firehouse) nodes.push(description(context, view, spec.group, DESCRIPTION_BOTTOM));
    return nodes;
  }
  if (type === BuildingType.ScribalSchool || type === BuildingType.Library) nodes.push(...await stockLine(context, view, ResourceId.Papyrus));
  if (type === BuildingType.Mortuary) nodes.push(...await stockLine(context, view, ResourceId.Linen));
  const working = type === BuildingType.Mortuary && (building.storedAmount ?? 0) < 1 ? 4 : WORKING_ENTRY;
  nodes.push(roadOr(context, view, STATE_Y, spec.group, (building.numWorkers ?? 0) < 1 ? NO_WORKERS_ENTRY : working));
  nodes.push(...await workersNodes(context, view));
  return nodes;
}

/**
 * Service page entry point for a service building type.
 * @param {object} context game context
 * @param {object} view window view
 * @returns {Promise<object[]>} nodes
 */
export async function servicePage(context, view) {
  const spec = SERVICE_SPECS.get(view.type) ?? { help: 0, group: 0 };
  return renderService(context, view, spec);
}
