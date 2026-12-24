/**
 * The donate and gift windows of the request advisor (RequestDialogFrame in WindowsAdvisors.c, panels in
 * PanelExtensions.c: UiFinanceAmountPanel / UiFinanceAmountButtons for the donation, UiFinanceValuePanel /
 * UiFinanceGiftButtons for the gift). They are drawn over the advisor frame at the panel origin (0, 0); the input rows
 * are the generic button rectangles of the native window (donateButtons, giftButtons, donateArrows).
 * The sim actions (donate, sendGift) live in js/sim/requests.js; this module only draws and forwards clicks.
 */
import { el, hold, place } from "../dom.js";
import { panel, innerPanel, border, sprite, text, centred, centredNumber, multiline, gameText, penLine } from "./advisorPage.js";
import { runtimeImageUrl } from "../runtimeImage.js";
import { GameFont } from "../gameFont.js";
import { giftCosts } from "../../sim/requests.js";
import { SALARY_BY_RANK } from "../../sim/ratings.js";
import { holdable } from "../holdRepeat.js";

/** Text group of the windows and the shared button text group (Back). */
const TEXTS = 52;
const COMMON_TEXTS = 13;
/** Image tags: the resource icons (treasury icon at the offset below). */
const RESOURCES_TAG = 713;
const TREASURY_ICON = 21;
/** Runtime images of the donation arrows (the same pictures as the wage arrows). */
const ArrowImage = Object.freeze({ Up: 16, Down: 18 });

/** The donation amounts of the five amount boxes; the last is "all" and is clamped to the savings. */
export const DONATION_AMOUNTS = Object.freeze([0, 500, 2000, 5000, 1000000]);
/** The change of the donation by one arrow click (RequestDonationStep). */
export const DONATION_STEP = 10;
/** Number of gift sizes and name variants. */
const GIFT_SIZES = 3;

/** Donate window entries of the text group (UiFinanceAmountPanel). */
const DonateEntry = Object.freeze({ Title: 16, Amount: 17, Donate: 18, All: 19 });
/** Donate window geometry (panel origin 0, 0). */
const DONATE = Object.freeze({
  panel: { x: 64, y: 160, width: 32, height: 10 },
  icon: { x: 96, y: 176 },
  title: { x: 80, y: 176, width: 496 },
  inner: { x: 112, y: 208, width: 26, height: 4 },
  amountLabel: { x: 124, y: 221, step: 80, width: 64 },
  allLabel: { x: 444, y: 221, width: 64 },
  amountText: { x: 128, y: 248 },
  amountNumber: { x: 316, y: 248 },
  back: { x: 336, y: 283, width: 160, height: 20, labelY: 288 },
  donate: { x: 144, y: 283, width: 160, height: 20, labelY: 288 },
  amountBox: { x: 128, y: 216, step: 80, width: 64, height: 20 },
  arrows: [
    { image: ArrowImage.Down, x: 240, width: 18, step: -DONATION_STEP, label: "Lower the donation" },
    { image: ArrowImage.Up, x: 264, width: 16, step: DONATION_STEP, label: "Raise the donation" },
  ],
  arrowTop: 242,
  arrowHeight: 24,
});

/** Gift window entries of the text group (UiFinanceValuePanel, UiFinanceGiftButtons). */
const GiftEntry = Object.freeze({
  Title: 69, SentLabel: 50, GiftLabel: 63, GiftName: 51, GiftNameStep: 4, ChoiceLabel: 66, CannotAfford: 70,
});
/** Entry of the amount words (singular; the plural is the next entry) of the gifts sent this year (text group 8). */
const AMOUNT_GROUP = 8;
const AMOUNT_ENTRY = 4;
/** Gift window geometry (panel origin 0, 0). */
const GIFT = Object.freeze({
  panel: { x: 96, y: 144, width: 30, height: 15 },
  icon: { x: 128, y: 160 },
  title: { x: 128, y: 160, width: 432 },
  inner: { x: 112, y: 208, width: 28, height: 5 },
  sentLine: { x: 144, y: 304 },
  rowTop: 218,
  rowStep: 20,
  rowLabel: { x: 128 },
  rowName: { x: 224 },
  cannotAfford: { x: 160, y: 224, width: 352 },
  choiceBox: { x: 128, y: 336, width: 240, height: 20, labelY: 341 },
  back: { x: 400, y: 336, width: 160, height: 20, labelY: 341 },
  select: { x: 208, y: 213, width: 320, height: 20, step: 20 },
});
/** Suffix of a gift cost (moneySuffix). */
const MONEY_SUFFIX = "Db";

/**
 * Brings the three gift costs of the player record up to date from the savings (RequestGiftCosts).
 * @param {object} city player record of the city state
 * @returns {number[]} the three gift costs
 */
export function updateGiftCosts(city) {
  const costs = giftCosts(city.personalSavings ?? 0);
  costs.forEach((cost, index) => { city.giftCost[index] = cost; });
  return costs;
}

/**
 * Button on a native input rectangle, holding the rectangle's border and texts; it lights the border while the
 * pointer is over it.
 * @param {{x: number, y: number, width: number, height: number}} box rectangle in window pixels
 * @param {string} label accessible name
 * @param {Function} onclick handler run on click
 * @param {HTMLElement} [frame] border element that is drawn focused while hovered
 * @param {...HTMLElement} contents texts drawn in the rectangle
 * @returns {HTMLElement} the placed button
 */
function hitArea(box, label, onclick, frame, ...contents) {
  const node = el("button", { type: "button", class: "plain", "aria-label": label, onclick });
  if (frame) {
    node.addEventListener("pointerenter", () => frame.classList.add("focused"));
    node.addEventListener("pointerleave", () => frame.classList.remove("focused"));
  }
  return hold(place(node, box.x, box.y, box.width, box.height), frame, ...contents);
}

/**
 * The donate window (UiFinanceAmountPanel and UiFinanceAmountButtons): the amounts 0, 500, 2000, 5000 and all, the
 * chosen donation with its two arrows, and the Donate and Back buttons.
 * @param {object} context render context with the texts and images
 * @param {{state: object, requestActions: object}} data advisor data
 * @returns {Promise<HTMLElement[]>} the nodes of the window
 */
export async function donatePage(context, data) {
  const city = data.state?.city ?? {};
  const actions = data.requestActions ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(DONATE.panel.x, DONATE.panel.y, DONATE.panel.width, DONATE.panel.height),
    await sprite(context, RESOURCES_TAG, TREASURY_ICON, DONATE.icon.x, DONATE.icon.y),
    centred(DONATE.title.x, DONATE.title.y, DONATE.title.width, t(DonateEntry.Title), "Title"),
    innerPanel(DONATE.inner.x, DONATE.inner.y, DONATE.inner.width, DONATE.inner.height),
  ];
  nodes.push(text(DONATE.amountText.x, DONATE.amountText.y, t(DonateEntry.Amount), "White"));
  nodes.push(text(DONATE.amountNumber.x, DONATE.amountNumber.y, `@${city.donationAmount ?? 0} `, "White"));
  // Each amount is a button holding its border and label; the last one is "all".
  DONATION_AMOUNTS.forEach((amount, index) => {
    const box = { x: DONATE.amountBox.x + DONATE.amountBox.step * index, y: DONATE.amountBox.y, width: DONATE.amountBox.width, height: DONATE.amountBox.height };
    const label = index < 4
      ? centredNumber(DONATE.amountLabel.x + DONATE.amountLabel.step * index, DONATE.amountLabel.y, DONATE.amountLabel.width, amount, "White")
      : centred(DONATE.allLabel.x, DONATE.allLabel.y, DONATE.allLabel.width, t(DonateEntry.All), "White");
    nodes.push(hitArea(box, String(amount), () => actions.setDonationAmount?.(index), border(box.x, box.y, box.width, box.height), label));
  });
  const backFrame = border(DONATE.back.x, DONATE.back.y, DONATE.back.width, DONATE.back.height);
  const donateFrame = border(DONATE.donate.x, DONATE.donate.y, DONATE.donate.width, DONATE.donate.height);
  nodes.push(hitArea(DONATE.back, gameText(context, COMMON_TEXTS, 4), () => actions.closeDialog?.(), backFrame,
    centred(DONATE.back.x, DONATE.back.labelY, DONATE.back.width, gameText(context, COMMON_TEXTS, 4), "Black")));
  nodes.push(hitArea(DONATE.donate, t(DonateEntry.Donate), () => actions.donate?.(), donateFrame,
    centred(DONATE.donate.x, DONATE.donate.labelY, DONATE.donate.width, t(DonateEntry.Donate), "Black")));
  for (const arrow of DONATE.arrows) {
    const picture = el("img", { alt: "", src: await runtimeImageUrl(context, arrow.image) });
    const node = el("button", { type: "button", class: "image-button", "aria-label": arrow.label, onclick: () => actions.stepDonation?.(arrow.step) }, picture);
    node.style.justifyContent = "flex-start";
    nodes.push(place(holdable(node), arrow.x, DONATE.arrowTop, arrow.width, DONATE.arrowHeight));
  }
  return nodes;
}

/**
 * The gift window (UiFinanceValuePanel and UiFinanceGiftButtons): the gifts the savings can pay with their names
 * and costs, the chosen gift's label with the Send button and Back.
 * @param {object} context render context with the texts and images
 * @param {{state: object, requestActions: object}} data advisor data
 * @returns {Promise<HTMLElement[]>} the nodes of the window
 */
export async function giftPage(context, data) {
  const city = data.state?.city ?? {};
  const actions = data.requestActions ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const savings = city.personalSavings ?? 0;
  const costs = updateGiftCosts(city);
  const nodes = [
    panel(GIFT.panel.x, GIFT.panel.y, GIFT.panel.width, GIFT.panel.height),
    await sprite(context, RESOURCES_TAG, TREASURY_ICON, GIFT.icon.x, GIFT.icon.y),
    centred(GIFT.title.x, GIFT.title.y, GIFT.title.width, t(GiftEntry.Title), "Title"),
    innerPanel(GIFT.inner.x, GIFT.inner.y, GIFT.inner.width, GIFT.inner.height),
  ];
  const sentLabel = t(GiftEntry.SentLabel);
  nodes.push(text(GIFT.sentLine.x, GIFT.sentLine.y, sentLabel, "Black"));
  const sentPen = await context.fonts.penAdvance(sentLabel, GameFont.Black);
  nodes.push(...await penLine(context, GIFT.sentLine.x + sentPen, GIFT.sentLine.y, [
    { amount: { value: city.giftSent ?? 0, word: (plural) => gameText(context, AMOUNT_GROUP, AMOUNT_ENTRY + (plural ? 1 : 0)) } },
  ], "Black"));
  for (let index = 0; index < GIFT_SIZES; index += 1) {
    const top = GIFT.rowTop + GIFT.rowStep * index;
    if (costs[index] > savings) {
      if (index === 0) nodes.push(multiline(GIFT.cannotAfford.x, GIFT.cannotAfford.y, GIFT.cannotAfford.width, t(GiftEntry.CannotAfford), "White"));
      continue;
    }
    nodes.push(text(GIFT.rowLabel.x, top, t(GiftEntry.GiftLabel + index), "White"));
    const nameEntry = (city.giftNameIndex[index] ?? 0) + GiftEntry.GiftName + GiftEntry.GiftNameStep * index;
    const name = el("span", { class: "advisor-text", "data-font": "White" }, `${t(nameEntry)}`);
    const nameNode = place(name, GIFT.rowName.x, top - 3);
    const namePen = await context.fonts.penAdvance(t(nameEntry), GameFont.White);
    const cost = place(el("span", { class: "advisor-text", "data-font": "White" }, `@${costs[index]}${MONEY_SUFFIX}`), GIFT.rowName.x + namePen, top - 3);
    const hover = (on) => [nameNode, cost].forEach((node) => node.setAttribute("data-font", on ? "Red" : "White"));
    const area = hitArea({ x: GIFT.select.x, y: GIFT.select.y + GIFT.select.step * index, width: GIFT.select.width, height: GIFT.select.height },
      t(nameEntry), () => actions.selectGift?.(index), null, nameNode, cost);
    area.addEventListener("pointerenter", () => hover(true));
    area.addEventListener("pointerleave", () => hover(false));
    nodes.push(area);
  }
  if (costs[0] <= savings) {
    const frame = border(GIFT.choiceBox.x, GIFT.choiceBox.y, GIFT.choiceBox.width, GIFT.choiceBox.height);
    nodes.push(hitArea(GIFT.choiceBox, t(GiftEntry.ChoiceLabel + (city.giftChoice ?? 0)), () => actions.sendGift?.(city.giftChoice ?? 0), frame,
      centred(GIFT.choiceBox.x, GIFT.choiceBox.labelY, GIFT.choiceBox.width, t(GiftEntry.ChoiceLabel + (city.giftChoice ?? 0)), "Black")));
  }
  const backFrame = border(GIFT.back.x, GIFT.back.y, GIFT.back.width, GIFT.back.height);
  nodes.push(hitArea(GIFT.back, gameText(context, COMMON_TEXTS, 4), () => actions.closeDialog?.(), backFrame,
    centred(GIFT.back.x, GIFT.back.labelY, GIFT.back.width, gameText(context, COMMON_TEXTS, 4), "Black")));
  return nodes;
}

/** Salary window entries of the text group (UiFinanceRatesPanel): the title, the first rank row and the three explanations. */
const SalaryEntry = Object.freeze({ Title: 15, FirstRank: 4, Raised: 71, Countdown: 77, Normal: 76 });
/** Number of rank rows of the salary window and the salary of each rank (salaryRates,. */
export const SALARY_RANK_COUNT = 11;
/** Suffix of a salary amount (rateSuffix). */
const SALARY_SUFFIX = " Db";
/** Salary window geometry (panel origin 0, 0). */
const SALARY = Object.freeze({
  panel: { x: 128, y: 32, width: 24, height: 25 },
  icon: { x: 144, y: 48 },
  title: { x: 144, y: 48, width: 368 },
  inner: { x: 144, y: 80, width: 22, height: 15 },
  rowLabel: { x: 176, y: 90, step: 20 },
  explanation: { x: 152, y: 336, width: 336 },
  back: { x: 240, y: 395, width: 160, height: 20, labelX: 176, labelY: 400, labelWidth: 288 },
  select: { x: 144, y: 85, width: 288, height: 20, step: 20 },
});

/**
 * Entry of the explanation under the salary rows (UiFinanceRatesPanel): a running countdown, a rank above the
 * starting rank, or the plain text.
 * @param {{countdownValue?: number, rankClamped?: number, initialRank?: number}} city player record
 * @returns {number} entry of the window text group
 */
function salaryExplanationEntry(city) {
  if ((city.countdownValue ?? 0) > 0) return SalaryEntry.Countdown;
  return (city.rankClamped ?? 0) > (city.initialRank ?? 0) ? SalaryEntry.Raised : SalaryEntry.Normal;
}

/**
 * The salary window (UiFinanceRatesPanel and the salaryButtons rows of WindowsAdvisors.c): one row per rank with its
 * salary (the row under the pointer takes the selected font), the explanation, and the Back button.
 * @param {object} context render context with the texts and images
 * @param {{state: object, requestActions: object}} data advisor data
 * @returns {Promise<HTMLElement[]>} the nodes of the window
 */
export async function salaryPage(context, data) {
  const city = data.state?.city ?? {};
  const actions = data.requestActions ?? {};
  const t = (entry) => gameText(context, TEXTS, entry);
  const nodes = [
    panel(SALARY.panel.x, SALARY.panel.y, SALARY.panel.width, SALARY.panel.height),
    await sprite(context, RESOURCES_TAG, TREASURY_ICON, SALARY.icon.x, SALARY.icon.y),
    centred(SALARY.title.x, SALARY.title.y, SALARY.title.width, t(SalaryEntry.Title), "Title"),
    innerPanel(SALARY.inner.x, SALARY.inner.y, SALARY.inner.width, SALARY.inner.height),
  ];
  for (let rank = 0; rank < SALARY_RANK_COUNT; rank += 1) {
    const label = t(SalaryEntry.FirstRank + rank);
    const amount = `@${SALARY_BY_RANK[rank]}${SALARY_SUFFIX}`;
    const row = await penLine(context, SALARY.rowLabel.x, SALARY.rowLabel.y + SALARY.rowLabel.step * rank, [{ text: label }, { text: amount }], "White");
    const area = hitArea({ x: SALARY.select.x, y: SALARY.select.y + SALARY.select.step * rank, width: SALARY.select.width, height: SALARY.select.height },
      label, () => actions.setSalary?.(rank), null, ...row);
    area.addEventListener("pointerenter", () => row.forEach((node) => node.setAttribute("data-font", "Red")));
    area.addEventListener("pointerleave", () => row.forEach((node) => node.setAttribute("data-font", "White")));
    nodes.push(area);
  }
  nodes.push(multiline(SALARY.explanation.x, SALARY.explanation.y, SALARY.explanation.width, t(salaryExplanationEntry(city)), "Black"));
  const backFrame = border(SALARY.back.x, SALARY.back.y, SALARY.back.width, SALARY.back.height);
  nodes.push(hitArea(SALARY.back, gameText(context, COMMON_TEXTS, 4), () => actions.closeDialog?.(), backFrame,
    centred(SALARY.back.labelX, SALARY.back.labelY, SALARY.back.labelWidth, gameText(context, COMMON_TEXTS, 4), "Black")));
  return nodes;
}
