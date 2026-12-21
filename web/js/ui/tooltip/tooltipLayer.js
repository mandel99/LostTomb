/**
 * The tooltip panel on screen. One element in the top layer (above the modal windows) is rebuilt when the shown
 * text changes and only moved while the pointer moves. Sizes and places come from panelLayout.js.
 */
import { el } from "../dom.js";
import { whenPainted } from "../paintGate.js";
import { GameFont } from "../gameFont.js";
import { richTextLines } from "../richText.js";
import {
  TooltipColour, SENATE_LABELS, SENATE_PERCENT_ROWS, SENATE_TEXT_GROUP, layoutComposedPanel, layoutPlainPanel,
  layoutSenatePanel, layoutSmallPanel, rgb565Css,
} from "./panelLayout.js";
import { TooltipKind } from "./hoverRules.js";

/** Bitmap text is drawn this many pixels below the position given to the elements (as in the sidebar and dialogs). */
const TEXT_DROP = 3;
/** Height of a line of rich text. */
const LINE_HEIGHT = 16;
/** Pixels the senate face text sits left and above its shadow. */
const FACE_SHIFT = 1;

/**
 * Creates the tooltip layer.
 * @param {object} context the shared context (texts and fonts)
 * @returns {{show: Function, hide: Function, visible: Function}} the layer
 */
export function createTooltipLayer(context) {
  const panel = el("div", { class: "game-tooltip", hidden: true, "aria-hidden": "true" });
  panel.setAttribute("popover", "manual");
  document.body.append(panel);
  /** Identity of the content shown, so unchanged text is not rebuilt. */
  let shownKey = null;
  /** Text measurer of the small font, once loaded. */
  let measure = null;
  let measuring = null;
  let buildToken = 0;
  let isShown = false;

  /** Loads the line measure of the tooltip font once. */
  const ensureMeasure = () => {
    if (measure || measuring || !context.fonts) return;
    measuring = context.fonts.measurer(GameFont.Small).then((value) => { measure = value; });
  };

  /** A line of text at a place inside the panel, in the given colour. */
  const textNode = (text, x, y, colour, scale) => {
    const node = el("div", { class: "tip-line" }, el("span", { "data-font": "Small", "data-colour": String(colour) }, text));
    node.style.left = `${x * scale}px`;
    node.style.top = `${y * scale}px`;
    return node;
  };

  /** The frame of a laid-out box. */
  const frameNode = (box, scale) => {
    const frame = el("div", { class: "tip-frame" });
    frame.style.width = `${box.width * scale}px`;
    frame.style.height = `${box.height * scale}px`;
    frame.style.background = rgb565Css(TooltipColour.Fill);
    frame.style.border = `${scale}px solid ${rgb565Css(TooltipColour.Frame)}`;
    return frame;
  };

  /**
   * Fills the panel with the frame and the lines of a laid-out box. Each line is one picture drawn like the original's
   * rich text (shadow, then the face one pixel up and left).
   */
  const build = async (box, lines, scale, shadow) => {
    const children = [frameNode(box, scale)];
    const pictures = await Promise.all(lines.map((line) => (line.text ? context.fonts.richLine(line.text, GameFont.Small, shadow, TooltipColour.SenateFace) : null)));
    lines.forEach((line, index) => {
      const picture = pictures[index];
      if (!picture) return;
      const image = el("img", { class: "tip-text", alt: "", draggable: "false", src: picture.url });
      image.style.left = `${(box.text.x - box.x + line.indent - picture.originX) * scale}px`;
      image.style.top = `${(box.text.y - box.y + index * LINE_HEIGHT - picture.originY) * scale}px`;
      image.style.width = `${picture.width * scale}px`;
      image.style.height = `${picture.height * scale}px`;
      children.push(image);
    });
    return children;
  };

  /** Builds the senate rows: label and value, each over its shadow. */
  const buildSenate = async (box, values, scale) => {
    const children = [frameNode(box, scale)];
    box.rows.forEach((row, index) => {
      const label = context.texts.get(SENATE_TEXT_GROUP, SENATE_LABELS[index]);
      const value = `${values[index]}${SENATE_PERCENT_ROWS[index] ? "%" : " "}`;
      const top = row.y - box.y - TEXT_DROP;
      for (const [text, x, shift, colour] of [
        [label, row.labelX - box.x, 0, TooltipColour.Text], [label, row.labelX - box.x, -FACE_SHIFT, TooltipColour.SenateFace],
        [value, row.valueX - box.x, 0, TooltipColour.Text], [value, row.valueX - box.x, -FACE_SHIFT, TooltipColour.SenateFace],
      ]) children.push(textNode(text, x + shift, top + shift, colour, scale));
    });
    return children;
  };

  return {
    /**
     * Shows a panel.
     * @param {object} spec kind (TooltipKind), text (kinds Text and Composed) or values (senate), pointer
     *   position { mouseX, mouseY } in game pixels, window layout inputs, `scale` (screen pixels per game pixel) and
     *   `left` / `top` (screen position of the game pixel origin)
     * @returns {void}
     */
    show(spec) {
      ensureMeasure();
      if (!measure) return;
      const { scale } = spec;
      const breakLines = (text) => (width) => richTextLines(text, width, measure);
      let box;
      let key;
      let make;
      if (spec.kind === TooltipKind.Luxury || spec.kind === TooltipKind.WalkerGoods) {
        box = layoutSmallPanel(spec);
        key = `small:${spec.text}:${box.width}:${scale}`;
        make = async () => [frameNode(box, scale), textNode(spec.text, box.text.x - box.x, box.text.y - box.y - TEXT_DROP, TooltipColour.Text, scale)];
      } else if (spec.kind === TooltipKind.Senate) {
        box = layoutSenatePanel(spec);
        key = `senate:${spec.values.join(",")}`;
        make = () => buildSenate(box, spec.values, scale);
      } else {
        const composed = spec.kind === TooltipKind.Composed;
        box = (composed ? layoutComposedPanel : layoutPlainPanel)({ ...spec, breakLines: breakLines(spec.text) });
        key = `${spec.kind}:${spec.text}:${box.width}:${scale}`;
        make = () => build(box, box.lines, scale, composed ? TooltipColour.ComposedText : TooltipColour.Text);
      }
      panel.style.left = `${spec.left + box.x * scale}px`;
      panel.style.top = `${spec.top + box.y * scale}px`;
      panel.style.setProperty("--px", String(scale));
      if (key === shownKey) return;
      shownKey = key;
      const token = ++buildToken;
      // The panel appears once all its pictures are drawn, in one piece.
      make().then(async (children) => {
        if (token !== buildToken) return;
        panel.replaceChildren(...children);
        await whenPainted(panel);
        if (token !== buildToken || isShown) return;
        isShown = true;
        panel.hidden = false;
        if (panel.showPopover) panel.showPopover();
      });
    },
    /** Hides the panel. */
    hide() {
      if (!isShown) return;
      isShown = false;
      shownKey = null;
      buildToken++;
      if (panel.hidePopover) panel.hidePopover();
      panel.hidden = true;
      panel.replaceChildren();
    },
    /** True while a panel is shown. */
    visible: () => isShown,
  };
}
