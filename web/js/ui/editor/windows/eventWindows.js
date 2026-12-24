/**
 * Event windows of the editor: the list of the scenario events and the window of one event (native EventListDraw,
 * EventEditWindowDraw and EventButtons.c).
 */
import { EDITOR_EVENT_LIST_CLASS } from "../../tickWindows.js";
import { el, place } from "../../dom.js";
import { centred, gameText, panel, penLine, sprite, text } from "../../advisors/advisorPage.js";
import {
  EDITOR_TEXTS, NumericWidth, advanceOf, askNumber, chooseItem, editorWindow, frame, scenarioOf, screenPoint, textButton, yearRun,
} from "./shared.js";
import { EventFlag, EventType } from "../../../sim/events.js";
import { EVENT_ROWS, createEvent, eraseEvent, eventSummary, scrollEvents, selectRow } from "../../../sim/editor/scenario/eventList.js";
import * as model from "../../../sim/editor/scenario/eventModel.js";

/** Text groups besides the editor's own. */
const ATTACK_TARGETS = 36;
const MONTHS = 25;
const EVENT_TYPES = 156;
const GODS = 157;
const REASONS = 299;
/** First entry of the reasons and their number. */
const REASON_BASE = 7;
const REASON_COUNT = 7;
const MONTH_COUNT = 12;
/** Rows of the type list, and the item count from which the item list has two columns. */
const TYPE_ROWS = 15;
const TWO_COLUMN_ITEMS = 16;
/** Number an unset link starts from, which only gives the typed one its sign. */
const UNSET_LINK = 999;

/** Images of the list: the scroll arrows and the dot on the scroll bar. */
const SCROLL_ARROWS = Object.freeze({ tag: 365, up: 8, down: 12 });
const SCROLL_DOT = Object.freeze({ tag: 284, offset: 39 });
/** Scroll bar: its click area and the travel of the dot. */
const SCROLL_BAR = Object.freeze({ x: 508, y: 80, width: 32, height: 220, travel: 196 });

/**
 * Event list: create, delete, scroll, and open an event.
 * @param {object} context render context
 * @param {(id: string) => Promise<void>} open opens another editor window
 * @returns {Promise<void>} resolves when it closes
 */
export function openEventList(context, open) {
  const scenario = scenarioOf(context);
  const table = scenario.events;
  const lookup = (group, entry) => gameText(context, group, entry);
  return editorWindow(async (view) => {
    const { act } = view;
    const extra = table.count - EVENT_ROWS;
    const percent = extra < 1 ? 100 : Math.min(100, Math.trunc((table.listScroll * 100) / extra));
    const arrow = async (offset, y, down) => {
      const label = down ? "Scroll down" : "Scroll up";
      const area = el("button", { type: "button", class: "image-button", "aria-label": label, onclick: act(() => scrollEvents(table, down)) },
        await sprite(context, SCROLL_ARROWS.tag, offset, 0, 0));
      return place(area, 508, y, 34, 34);
    };
    const bar = place(el("div", { class: "editor-scroll-bar" }), SCROLL_BAR.x, SCROLL_BAR.y, SCROLL_BAR.width, SCROLL_BAR.height);
    bar.addEventListener("pointerdown", (event) => {
      if (extra < 1 || event.button !== 0) return;
      const rect = bar.getBoundingClientRect();
      const part = Math.trunc(((event.clientY - rect.top) * 100) / rect.height);
      table.listScroll = Math.trunc((extra * Math.max(0, Math.min(100, part))) / 100);
      void view.redraw();
    });
    const rows = Array.from({ length: EVENT_ROWS }, (_, row) => row + table.listScroll).filter((index) => index < table.count).map((index) => {
      const event = table.events[index];
      const y = 46 + 24 * (index - table.listScroll);
      const line = `${String(event.id).padStart(2)} ${lookup(EVENT_TYPES, event.type)} ${eventSummary(table, event, lookup)}`;
      const pick = async () => { if (selectRow(table, index - table.listScroll)) await open("WindowEditorEvent"); };
      return [frame(32, y, 468, 20, line, act(pick)), text(36, y + 4, line, table.selectedEvent === event.id ? "Black" : "Green")];
    });
    return [
      panel(0, 0, 40, 27), rows,
      textButton(100, 358, 150, 20, lookup(EDITOR_TEXTS, 96), 4, act(() => createEvent(scenario))),
      textButton(260, 358, 150, 20, lookup(EDITOR_TEXTS, 97), 4, act(() => eraseEvent(table, table.selectedEvent))),
      await arrow(SCROLL_ARROWS.up, 46, false), await arrow(SCROLL_ARROWS.down, 300, true), bar,
      extra > 0 || table.listScroll !== 0
        ? await sprite(context, SCROLL_DOT.tag, SCROLL_DOT.offset, 516, 80 + Math.trunc((SCROLL_BAR.travel * percent) / 100)) : null,
    ];
  }, { covers: true, className: EDITOR_EVENT_LIST_CLASS });
}

/** Rows of the four links: the text entry and the top of the row. */
const LINK_ROWS = Object.freeze([{ entry: 156, y: 248 }, { entry: 152, y: 280 }, { entry: 153, y: 312 }, { entry: 155, y: 344 }]);
const ANSWERED_COMPLETED = 151;
const GIFT_TOO_LATE = 154;

/**
 * Text entry of a link.
 * @param {object} event event
 * @param {number} link link id
 * @returns {number} entry of the editor texts
 */
function linkEntry(event, link) {
  if (link === model.EventLink.Completed && model.isAnswered(event)) return ANSWERED_COMPLETED;
  if (link === model.EventLink.TooLate && event.type === EventType.giftFromPharaoh) return GIFT_TOO_LATE;
  return LINK_ROWS[link].entry;
}

/**
 * Event that a link names, when it is another event that only comes after one.
 * @param {object} table event table
 * @param {object} event event with the link
 * @param {number} id linked id
 * @returns {object|null} the linked event
 */
export function linkedEvent(table, event, id) {
  const target = id >= 0 && id < table.count ? table.events[id] : null;
  return target && target.id !== event.id && (target.flags & EventFlag.chainOnly) !== 0 ? target : null;
}

/**
 * Text entry of the event's trigger.
 * @param {number} flags event flags
 * @returns {number} entry of the editor texts
 */
function triggerEntry(flags) {
  if ((flags & EventFlag.chainOnly) !== 0) return 159;
  if ((flags & EventFlag.recurring) !== 0) return 158;
  return (flags & EventFlag.byFavour) !== 0 ? 160 : 157;
}

/**
 * Actions of the event window. The typed or chosen value stays in the editor, as the native keeps one cell for all of
 * them: it gives the next typed number its sign.
 * @param {object} context render context
 * @param {object} event edited event
 * @returns {object} the actions
 */
function eventActions(context, event) {
  const { editor } = context;
  const scenario = scenarioOf(context);
  editor.eventValue ??= 0;
  const number = async (store) => {
    const value = await askNumber(context, { at: screenPoint(200, 40), width: NumericWidth.Int16, value: editor.eventValue });
    if (value === null) return;
    editor.eventValue = value;
    store(value);
  };
  const list = async (options, store) => {
    const value = await chooseItem(context, options);
    if (value === null) return;
    editor.eventValue = value;
    store(value);
  };
  return {
    type: () => list({ at: screenPoint(225, 100), group: EVENT_TYPES, items: model.selectableTypes(scenario.mummyRevenge), rows: TYPE_ROWS },
      (type) => model.setEventType(event, type)),
    subtype: () => list({ at: screenPoint(417, 138), group: model.subtypeGroup(event), count: model.subtypeCount(event) },
      (subtype) => model.setEventSubtype(event, subtype)),
    month: () => list({ at: screenPoint(200, 40), group: MONTHS, count: MONTH_COUNT }, (month) => { event.month = month; }),
    range: (name, box) => number((value) => model.editRange(event, name, box, value)),
    months: () => number((value) => { event.monthsInitial = value; }),
    link: (link) => {
      editor.eventValue = UNSET_LINK;
      return number((value) => { event[model.LINK_FIELDS[link]] = value; });
    },
    reason: (link) => list({ at: screenPoint(150, 200), group: REASONS, count: REASON_COUNT, textBase: REASON_BASE },
      (reason) => { event.reason[link] = reason; }),
    phraseNumber: () => number((value) => { event.phraseVariant = value & 255; }),
    festivalGod: async () => {
      const god = await chooseItem(context, { at: screenPoint(200, 40), group: GODS, count: model.FESTIVAL_GODS });
      if (god !== null) event.phraseVariant = god;
    },
    item: async (itemPlace) => {
      const items = model.allowedItems(event);
      if (items.length === 1) {
        model.setEventItem(event, itemPlace, itemPlace === 0 ? items[0] : 0);
        return;
      }
      if (items.length === 0) return;
      const rows = items.length >= TWO_COLUMN_ITEMS ? Math.trunc((items.length + 1) / 2) : items.length;
      await list({ at: screenPoint(100, 100), group: model.itemGroup(event), items, rows }, (item) => model.setEventItem(event, itemPlace, item));
    },
  };
}

/**
 * Window of the selected event.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export async function openEvent(context) {
  const table = scenarioOf(context).events;
  const { startYear } = scenarioOf(context).metadata;
  const event = table.selectedEvent >= 0 && table.selectedEvent < table.count ? table.events[table.selectedEvent] : null;
  if (!event) return;
  if (event.type === 0) {
    eraseEvent(table, table.selectedEvent);
    return;
  }
  const actions = eventActions(context, event);
  const name = (entry) => gameText(context, EDITOR_TEXTS, entry);
  await editorWindow(async ({ act }) => {
    if (model.hasFestivalGod(event) && event.phraseVariant >= model.FESTIVAL_GODS) event.phraseVariant = 0;
    const chained = (event.flags & EventFlag.chainOnly) !== 0;
    const answered = model.isAnswered(event);
    const invasion = model.isInvasion(event);
    const label = (entry, x, y) => text(x, y, name(entry));
    const box = (x, y, width, content, title, action) => [
      frame(x, y, width, 25, title, act(action)), content === null ? null : centred(x + 4, y + 7, width, content),
    ];
    const numberBox = (x, y, width, value, title, action) => box(x, y, width, `@${value} `, title, action);
    const rangeBoxes = (rangeName, entry, y, [left, right], [labelX, toX]) => {
      const { low, high } = model.rangeOf(event, rangeName);
      return [
        label(entry, labelX, y + 6), numberBox(left, y, rangeName === "route" ? 100 : 70, low, name(entry), () => actions.range(rangeName, 0)),
        label(145, toX, y + 6), numberBox(right, y, rangeName === "route" ? 100 : 70, high, name(145), () => actions.range(rangeName, 1)),
      ];
    };
    const yearBox = async (y, value, labelY, entry, boxIndex) => {
      const year = startYear + value;
      const { era } = yearRun(context, year).year;
      const yearText = year < 0 ? `${-year} ${era}` : `${era} ${year}`;
      return [
        centred(40, labelY, 100, name(entry)), frame(40, y, 100, 42, name(entry), act(() => actions.range("year", boxIndex))),
        centred(44, y + 7, 100, `+${value} `), centred(44, y + 24, 100, chained ? name(150) : yearText),
      ];
    };
    const itemText = (item) => (model.itemAllowed(event, item) ? gameText(context, model.itemGroup(event), item) : null);
    const monthsBox = async () => {
      const count = `@${event.monthsInitial} `;
      return [
        frame(170, 180, 100, 25, name(150), act(actions.months)), text(174, 187, count),
        text(174 + await advanceOf(context, count), 184, name(event.monthsInitial !== 1 ? 150 : 140)),
      ];
    };
    const linkRow = (link) => {
      if (!model.hasLink(event, link)) return null;
      const { y } = LINK_ROWS[link];
      const linked = event[model.LINK_FIELDS[link]];
      const target = linkedEvent(table, event, linked);
      const reason = gameText(context, REASONS, event.reason[link] + REASON_BASE);
      return [
        label(linkEntry(event, link), 140, y), frame(290, y - 4, 40, 25, name(linkEntry(event, link)), act(() => actions.link(link))),
        text(294, y + 3, `@${linked} `), target ? text(410, y, gameText(context, EVENT_TYPES, target.type)) : label(105, 410, y),
        box(340, y - 4, 60, reason, reason, () => actions.reason(link)),
      ];
    };
    const year = model.rangeOf(event, "year");
    const typeName = gameText(context, EVENT_TYPES, event.type);
    const subtypeName = model.subtypeCount(event) > 0 ? gameText(context, model.subtypeGroup(event), event.subtype) : "";
    return [
      panel(0, 0, 38, 25), await penLine(context, 40, 20, [{ text: name(139) }, { number: event.id }], "Title"),
      box(258, 20, 170, typeName, typeName, actions.type),
      answered ? box(166, 20, 92, name(event.senderFaction !== 0 ? 161 : 162), name(162),
        () => { event.senderFaction = event.senderFaction === 0 ? 1 : 0; }) : null,
      box(430, 20, 160, name(triggerEntry(event.flags)), name(triggerEntry(event.flags)), () => model.nextTrigger(event)),
      subtypeName ? box(188, 46, 240, subtypeName, subtypeName, actions.subtype) : null,
      (event.flags & EventFlag.byFavour) !== 0 ? null : [
        chained ? null : box(64, 60, 50, event.month < MONTH_COUNT ? gameText(context, MONTHS, event.month) : null, name(141), actions.month),
        await yearBox(125, year.low, 100, 141, 0), await yearBox(195, year.high, 173, 142, 1),
      ],
      model.usesCity(event) ? rangeBoxes("route", model.usesPoint(event) ? 144 : 143, 98, [270, 420], [160, 384]) : null,
      model.hasAmount(event) ? rangeBoxes("amount", event.type === EventType.earthquake ? 147 : 146, 142, [412, 522], [339, 488]) : null,
      invasion ? rangeBoxes("invasion", 32, 180, [412, 522], [339, 488]) : null,
      model.showsItems(event) ? [event.itemValue, event.itemMin, event.itemMax].map((item, i) => (
        box(180 + 140 * i, 72, 130, itemText(item), itemText(item) ?? name(213), () => actions.item(i)))) : null,
      event.type === EventType.request ? label(213, 290, 168) : null,
      model.hasMonths(event) ? await monthsBox() : null,
      invasion ? [
        frame(170, 212, 200, 25, gameText(context, ATTACK_TARGETS, event.attackTarget), act(() => model.nextAttackTarget(event))),
        text(174, 219, gameText(context, ATTACK_TARGETS, event.attackTarget)),
      ] : null,
      model.hasPhraseNumber(event) ? [label(163, 388, 218), numberBox(472, 212, 120, event.phraseVariant, name(163), actions.phraseNumber)] : null,
      model.hasFestivalGod(event) ? [label(212, 388, 218),
        box(472, 212, 120, gameText(context, GODS, event.phraseVariant), name(212), actions.festivalGod)] : null,
      LINK_ROWS.map((_, link) => linkRow(link)),
    ];
  }, { covers: true });
}
