/**
 * Mission status line under the top bar (CityDrawMissionStatus in game/ui/CityMissionStatus.c): the note of a royal tomb
 * tool or of a running countdown, the months left of a survival mission in outlined red, or the months left before a
 * deadline in red, then the lines of the debug keys: "Allow All" and the picked god effect. The happiness and prosperity
 * numbers of the native function have a switch that nothing in the program sets, so they never show.
 */
import { el, place } from "../dom.js";
import { GameFont } from "../gameFont.js";
import { BuildingType } from "../../sim/buildMenu.js";
import { cheatSession } from "../../sim/cheatSession.js";

/** Text group of the lines and its entries. */
const STATUS_GROUP = 6;
const StatusEntry = Object.freeze({ Survival: 2, Deadline: 3, Countdown: 5, RoyalTomb: 6 });
/** Text colours (RGB565). */
const Colour = Object.freeze({ Black: 0, Red: 63488, Note: 65338 });
/** Extra years of a survival mission by difficulty (easy, normal); the harder ones add none. */
const SURVIVAL_YEARS = Object.freeze([7, 2]);
/** Text group with the god names of the debug lines, and the name of each god effect. */
const GOD_GROUP = 157;
const EFFECT_NAMES = Object.freeze(["", "Major Good", "Minor Good", "Major Bad", "Minor Bad"]);
/** Colour of the debug lines. */
const DEBUG_COLOUR = 65535;
/** Tools of the royal tombs. */
const ROYAL_TOMBS = new Set([BuildingType.SmallRoyalTomb, BuildingType.MediumRoyalTomb, BuildingType.LargeRoyalTomb, BuildingType.GrandRoyalTomb]);
/** Pixels the game font draws above the native text y (see TOP_TEXT_Y in cityChrome.js). */
const TEXT_DROP = 3;
/** Id of the filter of the tinted band, and the bits of red and blue the band keeps of the five. */
const TINT_FILTER_ID = "mission-status-filter";
const TINT_BITS = 3;
const CHANNEL_LEVELS = 32;

/**
 * Months left before a year begins.
 * @param {number} finalYear the year the limit ends in
 * @param {number} year current year
 * @param {number} month current month, 0 to 11
 * @returns {number} the months left
 */
export function monthsLeft(finalYear, year, month) {
  const years = year + 1 < finalYear ? finalYear - year - 1 : 0;
  return years * 12 + 12 - month;
}

/**
 * Chooses the line to draw.
 * @param {object} state city state with scenario, city, year and month
 * @param {number} tool selected construction tool
 * @returns {{entry: number, months?: number}|null} the text entry and its months, or null for no line
 */
export function missionStatus(state, tool) {
  if (ROYAL_TOMBS.has(tool)) return { entry: StatusEntry.RoyalTomb };
  if (state.city?.countdownActive) return { entry: StatusEntry.Countdown };
  const scenario = state.scenario;
  if (!scenario || scenario.kingdomFixed) return null;
  if (scenario.survival?.enabled) {
    const final = scenario.deadlineYear + (SURVIVAL_YEARS[state.city?.difficulty] ?? 0);
    return { entry: StatusEntry.Survival, months: monthsLeft(final, state.year, state.month) };
  }
  if (scenario.deadline?.enabled) return { entry: StatusEntry.Deadline, months: monthsLeft(scenario.deadlineYear, state.year, state.month) };
  return null;
}

/**
 * Adds the filter of the tinted band once: the band keeps the two low bits of red and blue and all of green
 * (GraphicsAndRect on the RGB565 surface).
 * @returns {void}
 */
function ensureTintFilter() {
  if (document.getElementById(TINT_FILTER_ID)) return;
  const table = Array.from({ length: CHANNEL_LEVELS }, (_, level) => (((level & TINT_BITS) << 3) / 255).toFixed(5)).join(" ");
  const holder = document.createElementNS("http://www.w3.org/2000/svg", "svg");
  holder.setAttribute("width", "0");
  holder.setAttribute("height", "0");
  holder.style.position = "absolute";
  holder.innerHTML = `<filter id="${TINT_FILTER_ID}" color-interpolation-filters="sRGB"><feComponentTransfer>`
    + `<feFuncR type="discrete" tableValues="${table}"/><feFuncB type="discrete" tableValues="${table}"/></feComponentTransfer></filter>`;
  document.body.append(holder);
}

/**
 * Creates the status line of the city screen.
 * @param {object} context game context with the texts and fonts
 * @returns {{node: HTMLElement, show: (status: object|null) => Promise<void>}} the layer and its update function
 */
export function createMissionStatus(context) {
  const node = el("div", { class: "city-mission-status" });
  let shown = "";
  /** One text of the line at its native position. */
  const label = (x, y, words, colour) => place(el("span", { class: "city-status-text", "data-font": "Small", "data-colour": String(colour) }, words), x, y - TEXT_DROP);
  /** The band behind a months line. */
  const band = (x, y, width, height) => {
    ensureTintFilter();
    return place(el("div", { class: "city-status-band" }), x, y, width, height);
  };
  /**
   * The lines of the debug keys (CityDrawMissionStatus after the months): each text starts at the pen of the one before.
   * @returns {Promise<HTMLElement[]>} the texts
   */
  const debugLines = async () => {
    const { allowAll, debugEffect, debugGod, debugUnused } = cheatSession;
    const lines = [];
    let pen = 0;
    const write = async (x, y, words, before = 0) => {
      lines.push(label(x + before, y, words.trim(), DEBUG_COLOUR));
      pen += before + await context.fonts.penAdvance(words, GameFont.Small);
    };
    if (allowAll) await write(10, 61, "Allow All ");
    if (debugEffect !== 0) {
      pen = 0;
      await write(0, 121, context.texts.get(GOD_GROUP, debugGod));
      await write(pen + 1, 121, EFFECT_NAMES[debugEffect]);
      await write(pen, 101, "Event");
      const blank = await context.fonts.spaceWidth(GameFont.Small);
      await write(pen + 2, 121, `${debugUnused}Level`, blank);
    }
    return lines;
  };
  /** Draws a status, or only the debug lines for null; an unchanged status keeps its nodes. */
  const show = async (status, front = status !== null) => {
    const { allowAll, debugEffect, debugGod, debugUnused } = cheatSession;
    const debug = front && (allowAll || debugEffect !== 0) ? `/${allowAll}/${debugEffect}/${debugGod}/${debugUnused}` : "";
    const key = (status ? `${status.entry}/${status.months}` : "") + debug;
    if (key === shown) return;
    shown = key;
    if (debug !== "") {
      const lines = await debugLines();
      if (shown !== key) return undefined;
      await draw(status, key);
      if (shown === key) node.append(...lines);
      return undefined;
    }
    return draw(status, key);
  };
  /** Draws the texts of a status; `key` is the shown state it belongs to. */
  const draw = async (status, key) => {
    if (!status) return node.replaceChildren();
    const words = context.texts.get(STATUS_GROUP, status.entry);
    if (status.months === undefined) return node.replaceChildren(label(8, 47, words, Colour.Black), label(7, 46, words, Colour.Note));
    // The number follows the words at the pen, after its blank prefix glyph.
    const pen = await context.fonts.penAdvance(context.texts.getUntrimmed?.(STATUS_GROUP, status.entry) ?? words, GameFont.Small)
      + await context.fonts.spaceWidth(GameFont.Small);
    if (shown !== key) return undefined;
    const line = (x, y, colour) => [label(x, y, words, colour), label(x + pen, y, String(status.months), colour)];
    if (status.entry === StatusEntry.Deadline) return node.replaceChildren(band(1, 42, 200, 18), ...line(2, 46, Colour.Red));
    return node.replaceChildren(band(1, 40, 230, 20), ...line(7, 45, Colour.Black), ...line(7, 47, Colour.Black),
      ...line(8, 45, Colour.Black), ...line(8, 47, Colour.Black), ...line(7, 46, Colour.Red));
  };
  return { node, show };
}
