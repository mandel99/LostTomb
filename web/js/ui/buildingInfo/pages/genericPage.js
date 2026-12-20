/**
 * Fallback info page for buildings without a dedicated page (the title of the type and the right-click hint).
 */
import { frameTitle, rightClickHint } from "../buildingInfoPage.js";

/**
 * Generic page: the building name from the type text (InfoTitle of group 0) and the right-click hint.
 * @param {object} context game context
 * @param {object} view window view (type, heightBlocks)
 * @returns {Promise<object[]>} nodes
 */
export async function genericPage(context, view) {
  view.helpId = null;
  return [...frameTitle(context, view.heightBlocks, 0, view.type), rightClickHint(context, view.heightBlocks)];
}
