/**
 * Info panels of the player's ships (native UnitPanelDrawTransport, UnitPanelDrawWarship and ShipOrders in
 * game/ui/UnitPanelLive.c): the hull and crew lines of a warship, the hull and the company aboard a transport, and the
 * five order buttons with the title and description of the order. An order leaves the panel for the command window of the
 * ship or for the city.
 */
import { TransportShipAction, WarshipAction } from "../../../sim/warships.js";
import { WarshipOrder, hullPercent, isDockedAtBuilding, isRepairing } from "../../../sim/warshipOrders.js";
import { TransportOrder, giveTransportOrder, giveWarshipOrder, isTransportRepairing, shipKey } from "../../../sim/military/unitCommandOrders.js";
import { UnitWindow } from "../../../sim/military/shipCommands.js";
import { SOLDIER_TYPES } from "../../../sim/military/soldiers.js";
import { frameTitle, gameText, sprite, text } from "../buildingInfoPage.js";
import { penLine, runText } from "../../advisors/advisorPage.js";
import { ORDER_BUTTON_COUNT, orderPanelNodes } from "../orderPanel.js";
import { SHIP_PANEL_GROUP, SHIP_TEXT, crewEntry, hullEntry } from "../walkerInfo.js";

/** Labels at x 100, values at x 300, the member count at x 294 and the experience icon at x 275. */
const LABEL_LEFT = 100;
const VALUE_LEFT = 300;
const COUNT_LEFT = 294;
const ICON_LEFT = 275;
/** Lines of the warship panel. */
const HULL_TOP = 60;
const CREW_TOP = 80;
/** Lines of the transport panel: hull, company name, members, damage, experience and morale. */
const TRANSPORT_LINE = Object.freeze({ hull: 40, company: 60, count: 76, damage: 92, experience: 108, morale: 124 });

/** Title entries of the panels (text group 184). */
const TRANSPORT_TITLE = 0;
const WARSHIP_TITLE = 1;
/** Order titles by button; the description is the entry after the title. A transport with a legion aboard lands it. */
const WARSHIP_ORDER_TITLES = Object.freeze([9, 11, 13, 15, 17]);
const TRANSPORT_ORDER_TITLES = Object.freeze([19, 21, 23, 15, 17]);
const LAND_TITLE = 25;
/** Image groups of the order buttons (native warshipButtonBase and transportButtonBase). */
const WARSHIP_BUTTONS = 37;
const TRANSPORT_BUTTONS = 38;
/** Offset of the return button while the warship lies at its wharf. */
const WARSHIP_DOCKED_OFFSET = 5;
/** Pictures of the transport buttons, the landing picture and the return button at the wharf. */
const TRANSPORT_OFFSETS = Object.freeze([0, 1, 2, 4, 5]);
const TRANSPORT_LAND_OFFSET = 3;
const TRANSPORT_DOCKED_OFFSET = 6;
/** Help texts of the panels. */
const TRANSPORT_HELP = 367;
const WARSHIP_HELP = 365;
/** A ship in repair takes no order up to this hull percentage. */
const REPAIR_MAX_PERCENT = 15;
const FULL_PERCENT = 100;
/** Hull entries of the transport panel by the lowest percentage above each limit (UnitPanelDrawTransport). */
const TRANSPORT_HULL_LIMITS = Object.freeze([[1, 8], [31, 7], [51, 6], [71, 5], [91, 4]]);
const TRANSPORT_HULL_FULL = 3;
/** Company lines: entries of group 184 (the kinds and the word after the name) and of the company group 138. */
const CompanyKind = Object.freeze({ archer: 31, charioteer: 32, infantry: 33, tail: 34 });
const COMPANY_GROUP = 138;
const CompanyEntry = Object.freeze({
  count: 23, damage: 24, experience: 25, morale: 36, prefix: 73, cursed: 59, moraleBase: 37, experienceBase: 60,
});
/** Damage entries by the percentage below each limit, and the entry of a heavier damage. */
const DAMAGE_LIMITS = Object.freeze([[1, 26], [21, 27], [41, 28], [56, 29], [71, 30], [91, 31]]);
const DAMAGE_HEAVIEST = 32;
/** Experience icons (native experienceIconBase). */
const EXPERIENCE_ICONS = 271;

/**
 * Index of the selected order button for an action (native FallbackOrder for a warship).
 * @param {number} action warship action state
 * @returns {number} the WarshipOrder value shown as selected
 */
export function selectedOrder(action) {
  if (action === WarshipAction.holdingPosition) return WarshipOrder.hold;
  if (action === WarshipAction.patrolling) return WarshipOrder.patrol;
  if (action === WarshipAction.hunting) return WarshipOrder.hunt;
  if (action === WarshipAction.returningToDock) return WarshipOrder.repair;
  return WarshipOrder.dock;
}

/**
 * Index of the selected order button for an action of a transport (native FallbackOrder for a transport).
 * @param {number} action transport action state
 * @returns {number} the TransportOrder value shown as selected
 */
export function selectedTransportOrder(action) {
  if (action === TransportShipAction.holdingPosition) return TransportOrder.hold;
  if (action === TransportShipAction.evading) return TransportOrder.evade;
  if (action === TransportShipAction.sailingToLegion || action === TransportShipAction.sailingToLanding) return TransportOrder.carry;
  if (action === TransportShipAction.sailingToDock) return TransportOrder.repair;
  return TransportOrder.dock;
}

/**
 * Title entry of the warship's current order (the title without a button under the pointer).
 * @param {number} action warship action state
 * @returns {number} the text entry of the order title in the panel group
 */
export function orderTitleEntry(action) {
  return WARSHIP_ORDER_TITLES[selectedOrder(action)];
}

/**
 * Title entry of a transport's current order (the title without a button under the pointer).
 * @param {number} action transport action state
 * @returns {number} the text entry of the order title in the panel group
 */
export function transportTitleEntry(action) {
  if (action === TransportShipAction.sailingToLanding) return LAND_TITLE;
  return TRANSPORT_ORDER_TITLES[selectedTransportOrder(action)];
}

/**
 * Button whose border is lit (the selection of ShipOrders): the button under the pointer, or the current order when the
 * pointer is elsewhere or over a repair or return button that has no effect. A wrecked ship in repair always lights the
 * second button.
 * @param {{focus: number, current: number, repairing: boolean, percent: number, docked: boolean}} ship button under the
 *   pointer (1 to 5, 0 for none), button of the current order, repair state, hull percentage and whether it is at its wharf
 * @returns {number} the button index
 */
export function litOrder({ focus, current, repairing, percent, docked }) {
  if (repairing && percent <= REPAIR_MAX_PERCENT) return 1;
  if (focus === 0) return current;
  const index = focus - 1;
  if (index === WarshipOrder.repair && (repairing || percent === FULL_PERCENT)) return current;
  if (index === WarshipOrder.dock && docked) return current;
  return index;
}

/**
 * Whether an order button is drawn grey (the grey areas of ShipOrders).
 * @param {number} index button index
 * @param {{repairing: boolean, percent: number, docked: boolean}} ship repair state, hull percentage, at its wharf
 * @returns {boolean} true for a button without effect
 */
export function orderGreyed(index, { repairing, percent, docked }) {
  if (repairing && percent <= REPAIR_MAX_PERCENT) return true;
  if (index === WarshipOrder.repair) return repairing || percent === FULL_PERCENT;
  return index === WarshipOrder.dock && docked;
}

/**
 * Hull text entry of the transport panel.
 * @param {number} percent hull percentage
 * @returns {number} the text entry in the panel group
 */
export function transportHullEntry(percent) {
  for (const [limit, entry] of TRANSPORT_HULL_LIMITS) if (percent < limit) return entry;
  return TRANSPORT_HULL_FULL;
}

/**
 * Leaves the panel for the window an order gives (the command window of the ship or the city).
 * @param {object} context game context with shipCommand(command) of the city screen
 * @param {object} view window view with close
 * @param {{window: number|null, id: number, active: boolean}|null} command window of the order, null when it was refused
 * @returns {void}
 */
export function leaveForShipCommand(context, view, command) {
  if (!command) return;
  view.close?.();
  context.shipCommand?.(command);
}

/**
 * The order buttons of a ship.
 * @param {object} context game context
 * @param {object} view window view (state, walker, close)
 * @param {boolean} warship true for a warship, false for a transport
 * @returns {Promise<object[]>} nodes
 */
function shipOrderNodes(context, view, warship) {
  const { state, walker } = view;
  const action = walker.actionState;
  const docked = isDockedAtBuilding(state, walker);
  const status = {
    current: warship ? selectedOrder(action) : selectedTransportOrder(action),
    repairing: warship ? isRepairing(walker) : isTransportRepairing(walker),
    percent: hullPercent(walker), docked,
  };
  view.onKey = (key) => leaveForShipCommand(context, view, shipKey(state, warship ? UnitWindow.warship : UnitWindow.transport, walker.id, key));
  const pictures = (warship ? [0, 1, 2, 3, 4] : TRANSPORT_OFFSETS).map((offset) => ({ offset }));
  if (warship && docked) pictures[WarshipOrder.dock].offset = WARSHIP_DOCKED_OFFSET;
  if (!warship && docked) pictures[TransportOrder.dock].offset = TRANSPORT_DOCKED_OFFSET;
  if (!warship && walker.hasLegionAboard) pictures[TransportOrder.carry].offset = TRANSPORT_LAND_OFFSET;
  const titles = warship ? WARSHIP_ORDER_TITLES : TRANSPORT_ORDER_TITLES;
  /** Title entry for the button under the pointer. */
  const titleOf = (focus) => {
    if (focus === 0) return warship ? orderTitleEntry(action) : transportTitleEntry(action);
    return !warship && focus - 1 === TransportOrder.carry && walker.hasLegionAboard ? LAND_TITLE : titles[focus - 1];
  };
  return orderPanelNodes(context, {
    imageGroup: warship ? WARSHIP_BUTTONS : TRANSPORT_BUTTONS, pictures, textGroup: SHIP_PANEL_GROUP,
    selected: (focus) => {
      const lit = litOrder({ focus, ...status });
      return Array.from({ length: ORDER_BUTTON_COUNT }, (_, index) => index === lit);
    },
    texts: (focus) => ({ title: titleOf(focus), help: titleOf(focus) + 1 }),
    greyed: (index) => orderGreyed(index, status),
    press: (index) => leaveForShipCommand(context, view, (warship ? giveWarshipOrder : giveTransportOrder)(state, walker.id, index)),
  });
}

/**
 * Warship info page. A view without a walker keeps only the frame.
 * @param {object} context game context with texts
 * @param {object} view window view (walker, state, heightBlocks, close)
 * @returns {Promise<object[]>} nodes
 */
export async function warshipPage(context, view) {
  view.helpId = WARSHIP_HELP;
  const nodes = frameTitle(context, view.heightBlocks, SHIP_PANEL_GROUP, WARSHIP_TITLE);
  const walker = view.walker;
  if (!walker) return nodes;
  nodes.push(text(LABEL_LEFT, HULL_TOP, gameText(context, SHIP_PANEL_GROUP, SHIP_TEXT.hullLabel)));
  nodes.push(text(VALUE_LEFT, HULL_TOP, gameText(context, SHIP_PANEL_GROUP, hullEntry(walker.hitPoints, walker.maximumHitPoints))));
  nodes.push(text(LABEL_LEFT, CREW_TOP, gameText(context, SHIP_PANEL_GROUP, SHIP_TEXT.crewLabel)));
  nodes.push(text(VALUE_LEFT, CREW_TOP, gameText(context, SHIP_PANEL_GROUP, crewEntry(walker.movementPhase))));
  nodes.push(...await shipOrderNodes(context, view, true));
  return nodes;
}

/**
 * Lines of the company aboard a transport.
 * @param {object} context game context
 * @param {object} legion formation record
 * @returns {Promise<object[]>} nodes
 */
async function companyAboardNodes(context, legion) {
  const company = (entry) => gameText(context, COMPANY_GROUP, entry);
  const kind = legion.walkerType === SOLDIER_TYPES.archer ? CompanyKind.archer
    : legion.walkerType === SOLDIER_TYPES.infantry ? CompanyKind.infantry : CompanyKind.charioteer;
  const damage = legion.hitPointsTotal ? Math.trunc((legion.damageTotal * FULL_PERCENT) / legion.hitPointsTotal) : 0;
  const experience = Math.trunc((legion.strength + 10) / 20);
  const labelled = (y, entry) => penLine(context, LABEL_LEFT, y, [
    { text: runText(context, COMPANY_GROUP, CompanyEntry.prefix) }, { text: runText(context, COMPANY_GROUP, entry) },
  ], "Black");
  const nodes = [
    ...await penLine(context, LABEL_LEFT, TRANSPORT_LINE.company, [
      { text: runText(context, SHIP_PANEL_GROUP, kind) },
      { text: runText(context, COMPANY_GROUP, legion.legionId) },
      { text: runText(context, SHIP_PANEL_GROUP, CompanyKind.tail) },
    ], "Black"),
    text(LABEL_LEFT, TRANSPORT_LINE.count, company(CompanyEntry.count)),
    ...await penLine(context, COUNT_LEFT, TRANSPORT_LINE.count, [{ number: legion.memberCount }], "Black"),
    text(LABEL_LEFT, TRANSPORT_LINE.damage, company(CompanyEntry.damage)),
    text(VALUE_LEFT, TRANSPORT_LINE.damage, company(DAMAGE_LIMITS.find(([limit]) => damage < limit)?.[1] ?? DAMAGE_HEAVIEST)),
    ...await labelled(TRANSPORT_LINE.experience, CompanyEntry.experience),
    await sprite(context, EXPERIENCE_ICONS, experience, ICON_LEFT, TRANSPORT_LINE.experience),
    text(VALUE_LEFT, TRANSPORT_LINE.experience, company(experience + CompanyEntry.experienceBase)),
  ];
  if (legion.cursedBySeth) nodes.push(text(LABEL_LEFT, TRANSPORT_LINE.morale, company(CompanyEntry.cursed)));
  else {
    nodes.push(...await labelled(TRANSPORT_LINE.morale, CompanyEntry.morale));
    nodes.push(text(VALUE_LEFT, TRANSPORT_LINE.morale, company(Math.trunc(legion.morale / 5) + CompanyEntry.moraleBase)));
  }
  return nodes;
}

/**
 * Transport info page.
 * @param {object} context game context with texts
 * @param {object} view window view (walker, state, heightBlocks, close)
 * @returns {Promise<object[]>} nodes
 */
export async function transportPage(context, view) {
  view.helpId = TRANSPORT_HELP;
  const { state, walker } = view;
  const nodes = frameTitle(context, view.heightBlocks, SHIP_PANEL_GROUP, TRANSPORT_TITLE);
  nodes.push(text(LABEL_LEFT, TRANSPORT_LINE.hull, gameText(context, SHIP_PANEL_GROUP, SHIP_TEXT.hullLabel)));
  nodes.push(text(VALUE_LEFT, TRANSPORT_LINE.hull, gameText(context, SHIP_PANEL_GROUP, transportHullEntry(hullPercent(walker)))));
  const legion = walker.hasLegionAboard ? state.formations?.[walker.shipFormationId] : null;
  if (legion) nodes.push(...await companyAboardNodes(context, legion));
  nodes.push(...await shipOrderNodes(context, view, false));
  return nodes;
}
