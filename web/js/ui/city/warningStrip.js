/**
 * City warnings under the top bar (native WarningDrawLive, game/ui/WarningDrawLive.c): up to five label strips, 25
 * pixels apart, each growing from its middle until its caps and its text show. Any window over the city clears them.
 * The warnings themselves are posted by the simulation (sim/cityWarnings.js); the hint strip above them belongs to the
 * city chrome. Label drawing: LabelDrawAnimated in game/ui/LabelText.c.
 */
import { el } from "../dom.js";
import { tagImageUrl } from "../uiTextures.js";
import { GameFont } from "../gameFont.js";
import { cityWarningSlots } from "../../sim/cityWarnings.js";

/** The slots are centred this far left of the screen centre (CityWarningClearAll: half of the 180 pixels it takes off). */
const CENTRE_OFFSET = 90;
/** Top of the first slot and the distance of the next ones. */
const FIRST_TOP = 30;
const ROW_STEP = 25;
/** The strips move down by these while the game is paused and while the mission hint shows. */
const PAUSED_SHIFT = 70;
const HINT_SHIFT = 25;
/** A warning goes away after this long, in milliseconds. */
const LIFETIME_MS = 15000;
/** Animation: added on every drawn frame, first value that draws, value the width counts from, value the text shows above. */
const ANIMATION_STEP = 4;
const ANIMATION_FIRST = 20;
const ANIMATION_BLOCKS_OFFSET = 18;
const ANIMATION_TEXT = 40;
/** Label blocks and height, and its style (small label type 1). */
const BLOCK = 16;
const LABEL_HEIGHT = 20;
const LABEL_STYLE = 1;
/** Box widths by text width (CityWarningPost): a text up to the first number of pixels takes the second one. */
const BOX_WIDTHS = Object.freeze([[100, 200], [200, 300], [300, 400]]);
const WIDEST_BOX = 460;
/** Caps of a box narrower than the widest one: image tag, picture, top, and lefts from the box and from its right end. */
const CAP = Object.freeze({ group: 403, picture: 15, top: 2, left: 1, fromRight: 31 });
/** Text top inside the label: 4 pixels down (WarningDrawLive) less the 3-pixel glyph offset. */
const TEXT_TOP = 1;

/**
 * Box width of a warning for the width of its text (CityWarningPost).
 * @param {number} textWidth measured text width in pixels
 * @returns {number} the box width in pixels
 */
export function warningBoxWidth(textWidth) {
  return BOX_WIDTHS.find(([limit]) => textWidth <= limit)?.[1] ?? WIDEST_BOX;
}

/**
 * Blocks a warning label draws at an animation value and their shift from the box left (LabelDrawAnimated).
 * @param {number} animation animation value of the slot
 * @param {number} boxWidth box width in pixels
 * @returns {{blocks: number, shift: number}|null} the visible part, or null while nothing is drawn
 */
export function warningLabelPart(animation, boxWidth) {
  if (animation < ANIMATION_FIRST) return null;
  const full = Math.trunc(boxWidth / BLOCK) + 1;
  const blocks = Math.min(animation - ANIMATION_BLOCKS_OFFSET, full);
  return { blocks, shift: ((full - blocks) * BLOCK) / 2 };
}

/**
 * Creates the warning strips of a city screen.
 * @param {object} context game context with the texts, fonts and images
 * @param {HTMLElement} root city screen the strips are added to
 * @returns {Promise<{draw: Function}>} `draw(state, frame)` draws one frame
 */
export async function createWarningStrips(context, root) {
  const capUrl = await tagImageUrl(context, CAP.group, CAP.picture);
  const px = (value) => `calc(${value} * var(--px) * 1px)`;
  /** Nodes of the shown slots by slot index. */
  const shown = new Map();

  /** Removes the nodes of a slot. */
  const remove = (index) => {
    shown.get(index)?.nodes.forEach((node) => node.remove());
    shown.delete(index);
  };

  /** Creates the nodes of a slot: the label strip, and the box over it that holds the caps and the text. */
  const create = (index, record) => {
    const text = context.texts.get(record.textGroup, record.textIndex) ?? "";
    const label = el("div", { class: "city-hint small-label", "data-label-style": LABEL_STYLE, hidden: true });
    label.style.height = px(LABEL_HEIGHT);
    const caption = el("span", { class: "centred", "data-font": "White" }, text);
    const box = el("div", { class: "city-hint", role: "status", hidden: true });
    box.style.height = px(LABEL_HEIGHT);
    const entry = { record, warningId: record.warningId, time: record.time, nodes: [label, box], label, box, boxWidth: 0 };
    shown.set(index, entry);
    const finish = (textWidth) => {
      entry.boxWidth = warningBoxWidth(textWidth);
      box.style.width = caption.style.width = px(entry.boxWidth);
      // The width the original centres the text in (BitmapTextDrawCenteredNative).
      caption.style.setProperty("--w", entry.boxWidth);
      box.style.left = `calc(50% - ${CENTRE_OFFSET + entry.boxWidth / 2 - 1} * var(--px) * 1px)`;
      caption.style.left = "0";
      caption.style.top = px(TEXT_TOP);
      const caps = entry.boxWidth < WIDEST_BOX && capUrl ? [CAP.left, entry.boxWidth - CAP.fromRight].map((x) => {
        const cap = el("img", { alt: "", draggable: "false", class: "sprite hint-cap", src: capUrl });
        cap.style.left = px(x);
        cap.style.top = px(CAP.top);
        void cap.decode().catch(() => null).then(() => {
          cap.style.setProperty("--w", cap.naturalWidth);
          cap.style.setProperty("--h", cap.naturalHeight);
        });
        return cap;
      }) : [];
      box.append(...caps, caption);
      root.append(label, box);
    };
    if (context.fonts) void context.fonts.centringWidth(text, GameFont.Black).then(finish);
    else finish(WIDEST_BOX);
    return entry;
  };

  /**
   * Draws one frame of the warnings.
   * @param {object} state city state with the warning slots
   * @param {{city: boolean, paused: boolean, hint: boolean, now: number}} frame whether the city window is in front,
   *   whether the game is paused and the mission hint shows, and the clock in milliseconds
   * @returns {void}
   */
  const draw = (state, { city, paused, hint, now }) => {
    if (!state.cityWarnings) return;
    const offset = (paused ? PAUSED_SHIFT : 0) + (hint ? HINT_SHIFT : 0);
    cityWarningSlots(state).forEach((record, index) => {
      // Another window clears all slots (CityWarningClearAll).
      if (!city) {
        record.inUse = 0;
        record.slotState = 0;
      }
      let entry = shown.get(index);
      if (!record.inUse) return void (entry && remove(index));
      if (entry && (entry.warningId !== record.warningId || entry.time !== record.time)) {
        remove(index);
        entry = undefined;
      }
      entry ??= create(index, record);
      if (entry.boxWidth === 0) return;
      const part = warningLabelPart(record.slotState, entry.boxWidth);
      const top = px(FIRST_TOP + ROW_STEP * index + offset);
      entry.label.hidden = part === null;
      if (part) {
        entry.label.style.top = top;
        entry.label.style.left = `calc(50% - ${CENTRE_OFFSET + entry.boxWidth / 2 - 1 - part.shift} * var(--px) * 1px)`;
        entry.label.style.width = px(part.blocks * BLOCK);
      }
      entry.box.style.top = top;
      entry.box.hidden = record.slotState <= ANIMATION_TEXT;
      record.slotState += ANIMATION_STEP;
      if (now > record.time + LIFETIME_MS) record.inUse = 0;
    });
  };
  return { draw };
}
