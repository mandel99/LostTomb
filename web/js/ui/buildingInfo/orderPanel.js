/**
 * Order buttons of the unit panels (the shared part of ShipOrders and UnitPanelDrawLegionForeground in
 * game/ui/UnitPanelLive.c): five pictures with their borders, the inner panel below them and the title and description of
 * the order under the pointer, or of the current order while the pointer is elsewhere.
 */
import { BLOCK, WIDTH_BLOCKS, gameText, multiline, text } from "./buildingInfoPage.js";
import { border, hitArea, innerPanel, sprite } from "../advisors/advisorPage.js";
import { greyArea } from "../advisors/helpPanels.js";
import { el } from "../dom.js";

/** Buttons are 85 pixels apart: the border and the click area start at (19, 139), the picture at (21, 141). */
export const ORDER_BUTTON_COUNT = 5;
const BUTTON_STEP = 85;
const BORDER_LEFT = 19;
const BORDER_TOP = 139;
const PICTURE_LEFT = 21;
const PICTURE_TOP = 141;
const BUTTON_SIZE = 84;
/** Inner panel of the order text, its title and its description. */
const INNER = Object.freeze({ left: 16, top: 230, widthBlocks: WIDTH_BLOCKS - 2, heightBlocks: 5 });
const TEXT_LEFT = 24;
const TITLE_TOP = 236;
const DESCRIPTION_TOP = 252;

/**
 * Nodes of the order buttons. The borders and texts follow the pointer without a redraw of the window.
 * @param {object} context game context
 * @param {object} panel panel description
 * @param {number} panel.imageGroup image group of the button pictures
 * @param {Array<{offset: number, mirrored?: boolean}>} panel.pictures picture of each button
 * @param {number} panel.textGroup text group of the titles and descriptions
 * @param {(focus: number) => boolean[]} panel.selected lit borders for the button under the pointer (1 to 5, 0 for none)
 * @param {(focus: number) => {title: number, help: number}} panel.texts text entries for the button under the pointer
 * @param {(index: number) => boolean} [panel.greyed] whether a button is drawn grey (it still takes the pointer)
 * @param {(index: number) => void} panel.press click on a button
 * @returns {Promise<object[]>} nodes
 */
export async function orderPanelNodes(context, panel) {
  const nodes = [];
  for (let index = 0; index < ORDER_BUTTON_COUNT; index += 1) {
    const { offset, mirrored } = panel.pictures[index];
    const picture = await sprite(context, panel.imageGroup, offset, PICTURE_LEFT + index * BUTTON_STEP, PICTURE_TOP);
    if (mirrored) picture.style.transform = "scaleX(-1)";
    nodes.push(picture);
  }
  nodes.push(innerPanel(INNER.left, INNER.top, INNER.widthBlocks, INNER.heightBlocks));
  const borders = [];
  for (let index = 0; index < ORDER_BUTTON_COUNT; index += 1) {
    const left = BORDER_LEFT + index * BUTTON_STEP;
    borders.push(border(left, BORDER_TOP, BUTTON_SIZE, BUTTON_SIZE));
    nodes.push(borders[index]);
    if (panel.greyed?.(index)) nodes.push(greyArea(left, BORDER_TOP, BUTTON_SIZE, BUTTON_SIZE));
  }
  const words = el("div", {});
  /** Lights the borders and writes the texts for the button under the pointer. */
  const show = (focus) => {
    panel.selected(focus).forEach((lit, index) => borders[index].classList.toggle("focused", lit));
    const { title, help } = panel.texts(focus);
    words.replaceChildren(
      text(TEXT_LEFT, TITLE_TOP, gameText(context, panel.textGroup, title), "White"),
      multiline(TEXT_LEFT, DESCRIPTION_TOP, (WIDTH_BLOCKS - 4) * BLOCK, [gameText(context, panel.textGroup, help)], "Green"),
    );
  };
  show(0);
  nodes.push(words);
  for (let index = 0; index < ORDER_BUTTON_COUNT; index += 1) {
    const area = hitArea(BORDER_LEFT + index * BUTTON_STEP, BORDER_TOP, BUTTON_SIZE, BUTTON_SIZE, () => panel.press(index));
    area.setAttribute("aria-label", gameText(context, panel.textGroup, panel.texts(index + 1).title));
    area.addEventListener("pointerenter", () => show(index + 1));
    area.addEventListener("pointerleave", () => show(0));
    nodes.push(area);
  }
  return nodes;
}
