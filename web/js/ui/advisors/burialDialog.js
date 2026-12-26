/**
 * The burial provisions window (window of the monuments overseer): MonumentsOverseerBurialGoodsDrawBackground and
 * DrawForeground of game/ui/ObjectivePanelLive.c, the buttons and arrows of BurialDialogFrame in WindowsAdvisors.c.
 * It is drawn over the advisor frame at the panel origin (0, 0): the open provision's picture and title, the chosen
 * amount, the "all" row, the two arrows, Send and Back. The sim actions live in js/sim/burialGoods.js; this module
 * only draws and forwards clicks.
 */
import { el, hold, place } from "../dom.js";
import { panel, innerPanel, border, sprite, text, centred, gameText, runText, penLine } from "./advisorPage.js";
import { runtimeImageUrl } from "../runtimeImage.js";
import { burialDisplayAmount } from "../../sim/burialGoods.js";
import { holdable } from "../holdRepeat.js";

/** Text group of the monument texts and the shared button text group (Back). */
const TEXTS = 199;
const COMMON_TEXTS = 13;
/** Image tag of the resource pictures. */
const RESOURCES_TAG = 713;
/** Entries of the monument text group used by the window. */
const Entry = Object.freeze({ Title: 10, Amount: 4, All: 5, More: 8, Less: 9, Send: 6 });
/** Entry of the shared text group of the Back button. */
const BACK_ENTRY = 4;
/** Runtime images of the arrows (the same pictures as the wage arrows). */
const ArrowImage = Object.freeze({ Up: 16, Down: 18 });
/** Window geometry (panel origin 0, 0). */
const DIALOG = Object.freeze({
  panel: { x: 96, y: 144, width: 30, height: 15 },
  icon: { x: 128, y: 160 },
  title: { x: 128, y: 160, width: 432 },
  inner: { x: 112, y: 208, width: 28, height: 5 },
  amountLabel: { x: 128, y: 213 },
  all: { x: 328, y: 213, width: 200, height: 20, labelX: 338, labelY: 213 },
  more: { x: 304, y: 233, width: 16, height: 24, labelX: 338, labelY: 238 },
  less: { x: 304, y: 257, width: 18, height: 24, labelX: 338, labelY: 263 },
  send: { x: 128, y: 336, width: 240, height: 20, labelY: 341 },
  back: { x: 400, y: 336, width: 160, height: 20, labelY: 341 },
});

/**
 * Button on a native input rectangle, holding its border and texts; the border takes the focused look and the
 * labels the focus font while the pointer is over it.
 * @param {{x: number, y: number, width: number, height: number}} box rectangle in window pixels
 * @param {string} label accessible name
 * @param {Function} onclick handler run on click
 * @param {{frame?: HTMLElement, labels?: HTMLElement[], contents?: HTMLElement[]}} [focus] border drawn focused,
 *   labels drawn in the focus font and the other texts of the rectangle
 * @returns {HTMLElement} the placed button
 */
function hitArea(box, label, onclick, { frame, labels = [], contents = [] } = {}) {
  const node = el("button", { type: "button", class: "plain", "aria-label": label, onclick });
  node.addEventListener("pointerenter", () => {
    frame?.classList.add("focused");
    labels.forEach((item) => item.setAttribute("data-font", "Red"));
  });
  node.addEventListener("pointerleave", () => {
    frame?.classList.remove("focused");
    labels.forEach((item) => item.setAttribute("data-font", "White"));
  });
  return hold(place(node, box.x, box.y, box.width, box.height), frame, ...labels, ...contents);
}

/**
 * Draws the burial provisions window.
 * @param {object} context render context with the texts, fonts and images
 * @param {{state: object, burialActions: object}} data advisor data
 * @returns {Promise<HTMLElement[]>} the nodes of the window
 */
export async function burialPage(context, data) {
  const city = data.state?.city ?? {};
  const actions = data.burialActions ?? {};
  const resource = city.burialGoodsResource ?? 0;
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(DIALOG.panel.x, DIALOG.panel.y, DIALOG.panel.width, DIALOG.panel.height),
    await sprite(context, RESOURCES_TAG, resource, DIALOG.icon.x, DIALOG.icon.y),
    centred(DIALOG.title.x, DIALOG.title.y, DIALOG.title.width, t(Entry.Title), "Title"),
    innerPanel(DIALOG.inner.x, DIALOG.inner.y, DIALOG.inner.width, DIALOG.inner.height),
  ];
  nodes.push(...await penLine(context, DIALOG.amountLabel.x, DIALOG.amountLabel.y, [
    { text: runText(context, TEXTS, Entry.Amount) }, { number: burialDisplayAmount(resource, city.burialGoodsAmount ?? 0) },
  ], "White"));
  const allLabel = text(DIALOG.all.labelX, DIALOG.all.labelY, t(Entry.All), "White");
  const moreLabel = text(DIALOG.more.labelX, DIALOG.more.labelY, t(Entry.More), "White");
  const lessLabel = text(DIALOG.less.labelX, DIALOG.less.labelY, t(Entry.Less), "White");
  // The arrow labels lie beside their arrow buttons and only change font with them.
  nodes.push(moreLabel, lessLabel);
  const sendFrame = border(DIALOG.send.x, DIALOG.send.y, DIALOG.send.width, DIALOG.send.height);
  const backFrame = border(DIALOG.back.x, DIALOG.back.y, DIALOG.back.width, DIALOG.back.height);
  nodes.push(hitArea(DIALOG.all, t(Entry.All), () => actions.selectAll?.(), { labels: [allLabel] }));
  nodes.push(hitArea(DIALOG.send, t(Entry.Send), () => actions.send?.(), { frame: sendFrame,
    contents: [centred(DIALOG.send.x, DIALOG.send.labelY, DIALOG.send.width, t(Entry.Send), "Black")] }));
  nodes.push(hitArea(DIALOG.back, gameText(context, COMMON_TEXTS, BACK_ENTRY), () => actions.back?.(), { frame: backFrame,
    contents: [centred(DIALOG.back.x, DIALOG.back.labelY, DIALOG.back.width, gameText(context, COMMON_TEXTS, BACK_ENTRY), "Black")] }));
  const arrows = [
    { box: DIALOG.more, image: ArrowImage.Up, label: "More", action: () => actions.increase?.(), labels: [moreLabel] },
    { box: DIALOG.less, image: ArrowImage.Down, label: "Less", action: () => actions.decrease?.(), labels: [lessLabel] },
  ];
  for (const arrow of arrows) {
    const picture = el("img", { alt: "", src: await runtimeImageUrl(context, arrow.image) });
    const node = el("button", { type: "button", class: "image-button", "aria-label": arrow.label, onclick: arrow.action }, picture);
    node.style.justifyContent = "flex-start";
    node.addEventListener("pointerenter", () => arrow.labels.forEach((item) => item.setAttribute("data-font", "Red")));
    node.addEventListener("pointerleave", () => arrow.labels.forEach((item) => item.setAttribute("data-font", "White")));
    nodes.push(place(holdable(node), arrow.box.x, arrow.box.y, arrow.box.width, arrow.box.height));
  }
  return nodes;
}
