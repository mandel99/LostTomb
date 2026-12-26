/**
 * Trade windows of the empire editor: the yearly amounts of the selected city, the resource prices and the warning over
 * the map (native EditorCityTools.c, the trade price panel and UiDrawDialogHeader).
 */
import { centred, gameText, panel, sprite, text } from "../../advisors/advisorPage.js";
import { familyPopup } from "../../popups.js";
import { EDITOR_TEXTS, editNumber, editorCentred, editorWindow, frame, scenarioOf } from "./shared.js";
import {
  PRICE_RESOURCES, TradeAmount, UNTRADED_POPUP, isTraded, nextTradeAmount, normalizeTradeAmounts, resetPrices, tradeAmountOf,
  tradedResources,
} from "../../../sim/editor/scenario/trade.js";
import { ResourceId } from "../../../sim/buildMenu.js";

const RESOURCES = 23;
const RESOURCE_ICONS = 713;
/** "Right click to continue" of the trade windows and the answers group's "not available". */
const CONTINUE = Object.freeze([13, 1]);
const NOT_AVAILABLE = Object.freeze([18, 6]);
const WARNINGS = 19;

/** Cells of the amounts window: columns, column step and row steps. */
const AMOUNT_COLUMNS = 8;
/** First resource of the lower band of the price window. */
const LOWER_BAND = ResourceId.Gems;

/**
 * Yearly trade amounts of the selected city; a click steps through none, low, medium and high.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export async function openTradeAmounts(context) {
  const { objects } = scenarioOf(context).empire;
  const city = objects[context.editor.empire?.selected ?? 0];
  normalizeTradeAmounts(objects);
  await editorWindow(async ({ act }) => [
    panel(16, 32, 30, 14), editorCentred(context, 83, 16, 48, 480, "Title"),
    centred(16, 228, 480, gameText(context, ...CONTINUE)),
    ...await Promise.all(tradedResources(city).map(async (resource, i) => {
      const x = 41 + 50 * (i % AMOUNT_COLUMNS);
      const y = 62 + 60 * (1 + Math.trunc(i / AMOUNT_COLUMNS));
      const amount = tradeAmountOf(city, resource);
      return [
        await sprite(context, RESOURCE_ICONS, resource, x + 15, y - 30),
        amount !== TradeAmount.None ? editorCentred(context, 84 + amount, x, y + 6, 50) : null,
        frame(x, y, 50, 22, gameText(context, RESOURCES, resource), act(() => nextTradeAmount(city, resource))),
      ];
    })),
  ]);
}

/**
 * Buying and selling prices of all resources.
 * @param {object} context render context
 * @returns {Promise<void>} resolves when it closes
 */
export async function openTradePrices(context) {
  const scenario = scenarioOf(context);
  const { prices } = scenario;
  const edit = async (resource, side) => {
    if (isTraded(scenario, resource)) await editNumber(context, prices, resource * 2 + side, { x: 45, y: 45 });
    else await familyPopup(context, UNTRADED_POPUP);
  };
  const label = (entry, y) => text(-9, y, gameText(context, EDITOR_TEXTS, entry));
  await editorWindow(async ({ act }) => [
    panel(-19, 0, 43, 16), text(-9, 9, gameText(context, EDITOR_TEXTS, 204), "Title"),
    label(205, 84), label(206, 109), label(205, 159), label(206, 184), centred(-19, 209, 608, gameText(context, ...CONTINUE)),
    ...await Promise.all(PRICE_RESOURCES.map(async (resource) => {
      const lower = resource >= LOWER_BAND;
      const column = PRICE_RESOURCES.filter((other) => other < resource && (other >= LOWER_BAND) === lower).length;
      const x = 50 + 35 * column;
      const name = gameText(context, RESOURCES, resource);
      const box = (side) => {
        const y = (lower ? 155 : 80) + 25 * side;
        const shown = isTraded(scenario, resource) ? centred(x, y + 5, 30, `@${prices[resource * 2 + side]} `, "Small")
          : text(x, y + 5, gameText(context, ...NOT_AVAILABLE), "Small");
        return [shown, frame(x, y, 35, 20, `${name} ${side + 1}`, act(() => edit(resource, side)))];
      };
      return [await sprite(context, RESOURCE_ICONS, resource, x + 6, lower ? 128 : 50), box(0), box(1)];
    })),
    text(455, 213, gameText(context, EDITOR_TEXTS, 211)),
    frame(450, 205, 120, 35, gameText(context, EDITOR_TEXTS, 211), act(() => resetPrices(prices))),
  ]);
}

/**
 * Warning over the empire map; the map waits until a right click.
 * @param {object} context render context
 * @param {number} entry warning id
 * @returns {Promise<void>} resolves when it closes
 */
export async function openEmpireWarning(context, entry) {
  // The native text entry of a warning is two less than its id.
  await editorWindow(() => [
    panel(16, 32, 35, 4), centred(19, 48, 560, gameText(context, WARNINGS, entry - 2), "Small"), centred(16, 68, 560, gameText(context, ...CONTINUE)),
  ]);
}
