/**
 * Warship info panel (native UnitPanelDrawWarship and UnitPanelDrawWarshipOrders): the title, the five order buttons
 * (hold, patrol, hunt, repair at the dock, return to dock) with the selected order's name and description, and the
 * greyed buttons the native gating disables, and the hull and crew lines (UnitPanelDrawWarship).
 */
import { WarshipAction } from "../../../sim/warships.js";
import { warshipOrderEnabled, WarshipOrder, setWarshipOrder } from "../../../sim/warshipOrders.js";
import { WIDTH_BLOCKS, BLOCK, frameTitle, multiline, gameText, sprite, text, windowImageButton } from "../buildingInfoPage.js";
import { border } from "../../advisors/advisorPage.js";
import { SHIP_PANEL_GROUP, SHIP_TEXT, crewEntry, hullEntry } from "../walkerInfo.js";

/** Hull and crew lines: labels at x 100, values at x 300, hull at y 60 and crew at y 80 (native Px and Py). */
const LABEL_LEFT = 100;
const VALUE_LEFT = 300;
const HULL_TOP = 60;
const CREW_TOP = 80;

/** Text group of the warship panel (native 184) and its title entries (warship title, the order names). */
const PANEL_GROUP = 184;
const TITLE_ENTRY = 1;
const ORDER_TITLE = Object.freeze({ holding: 9, patrolling: 11, hunting: 13, returning: 15, idle: 17 });
/** Image group of the warship order buttons (native warshipButtonBase = tag 37); offset 5 is the docked button. */
const BUTTON_GROUP = 37;
const DOCKED_OFFSET = 5;
/** Button geometry: five buttons 85 pixels apart from x 21, top 141, 84 pixels square. */
const BUTTON_COUNT = 5;
const BUTTON_STEP = 85;
const BUTTON_LEFT = 21;
const BUTTON_TOP = 141;
const BUTTON_SIZE = 84;
/** Description heading position (native Label at Px 24, Py 236) and its width. */
const HEADING_LEFT = 24;
const HEADING_TOP = 236;
const HEADING_WIDTH = (WIDTH_BLOCKS - 4) * BLOCK;
/** Help id of the warship panel (native help 365). */
const WARSHIP_HELP = 365;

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
 * Title entry of the warship's current order (the focus-0 branch of ShipOrders for a warship).
 * @param {number} action warship action state
 * @returns {number} the text entry of the order title in the panel group
 */
export function orderTitleEntry(action) {
  if (action === WarshipAction.hunting) return ORDER_TITLE.hunting;
  if (action === WarshipAction.returningToDock) return ORDER_TITLE.returning;
  if (action === WarshipAction.holdingPosition) return ORDER_TITLE.holding;
  if (action === WarshipAction.patrolling) return ORDER_TITLE.patrolling;
  return ORDER_TITLE.idle;
}

/**
 * One order button: the image of the order (docked offset for the dock button while the ship lies at the dock), a
 * selection border, and a click handler when the order is enabled.
 * @param {object} context game context
 * @param {object} view window view (state, walker, redraw)
 * @param {number} order WarshipOrder value
 * @param {number} selected the selected order
 * @returns {Promise<object[]>} nodes of the button
 */
async function orderButton(context, view, order, selected) {
  const x = BUTTON_LEFT + order * BUTTON_STEP;
  const docked = order === WarshipOrder.dock && view.state.buildings?.[view.walker.buildingId]?.boatWalkerId === view.walker.id;
  const offset = docked ? DOCKED_OFFSET : order;
  const nodes = [border(x, BUTTON_TOP, BUTTON_SIZE, BUTTON_SIZE, selected === order)];
  if (!warshipOrderEnabled(view.state, view.walker, order)) {
    nodes.push(await sprite(context, BUTTON_GROUP, offset, x, BUTTON_TOP));
    return nodes;
  }
  const onclick = () => {
    setWarshipOrder(view.state, view.walker, order);
    view.redraw?.();
  };
  nodes.push(await windowImageButton(context, { tag: BUTTON_GROUP, offset, x, y: BUTTON_TOP, width: BUTTON_SIZE, height: BUTTON_SIZE }, "", onclick));
  return nodes;
}

/**
 * Warship info page. A view without a walker keeps only the frame.
 * @param {object} context game context with texts
 * @param {object} view window view (walker, state, heightBlocks, redraw)
 * @returns {Promise<object[]>} nodes
 */
export async function warshipPage(context, view) {
  view.helpId = WARSHIP_HELP;
  const nodes = frameTitle(context, view.heightBlocks, PANEL_GROUP, TITLE_ENTRY);
  const walker = view.walker;
  if (!walker) return nodes;
  const selected = selectedOrder(walker.actionState);
  for (let order = 0; order < BUTTON_COUNT; order += 1) {
    nodes.push(...await orderButton(context, view, order, selected));
  }
  nodes.push(text(LABEL_LEFT, HULL_TOP, gameText(context, SHIP_PANEL_GROUP, SHIP_TEXT.hullLabel)));
  nodes.push(text(VALUE_LEFT, HULL_TOP, gameText(context, SHIP_PANEL_GROUP, hullEntry(walker.hitPoints, walker.maximumHitPoints))));
  nodes.push(text(LABEL_LEFT, CREW_TOP, gameText(context, SHIP_PANEL_GROUP, SHIP_TEXT.crewLabel)));
  nodes.push(text(VALUE_LEFT, CREW_TOP, gameText(context, SHIP_PANEL_GROUP, crewEntry(walker.movementPhase))));
  const title = orderTitleEntry(walker.actionState);
  nodes.push(multiline(HEADING_LEFT, HEADING_TOP, HEADING_WIDTH, [gameText(context, PANEL_GROUP, title)]));
  nodes.push(multiline(HEADING_LEFT, HEADING_TOP + BLOCK, HEADING_WIDTH, [gameText(context, PANEL_GROUP, title + 1)]));
  return nodes;
}
