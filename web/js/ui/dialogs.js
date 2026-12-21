/**
 * Modal windows drawn over the current screen at the original's coordinates in the 640 x 480 area.
 * Original owners: game/ui/MessageBox.c (MessageBoxDraw) and WindowsStartupHostDrawFamilyMessage
 * with PopupMessage.c (the popup window with image buttons).
 *
 * Each window is a native <dialog>: right-click and the phone back gesture close it with the
 * cancel answer (ScreenManager closes an open dialog first).
 */
import { el, place } from "./dom.js";
import { imageButton } from "./uiTextures.js";
import { GameFont } from "./gameFont.js";
import { whenPainted } from "./paintGate.js";

/** Popup window: panel place and size, text widths and its two image buttons (tag 365). */
const POPUP_X = 80;
const POPUP_Y = 80;
const POPUP_WIDTH = 480;
const POPUP_WRAP_WIDTH = 420;
const PopupButton = Object.freeze({
  Accept: { x: POPUP_X + 256, y: POPUP_Y + 100, tag: 365, offset: 0 },
  Cancel: { x: POPUP_X + 192, y: POPUP_Y + 100, tag: 365, offset: 4 },
});
/** Message box: the middle of the area, the button height and the label drop (MessageBoxDraw). */
const MIDDLE_X = 320;
const MIDDLE_Y = 240;
const BOX_BUTTON_HEIGHT = 25;
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/**
 * Opens a modal window whose content `build(close)` returns; resolves with the value passed to
 * `close`, or with `cancelValue` when the window is closed by right-click or back.
 */
function openModal(build, cancelValue, className = "") {
  return new Promise((resolve) => {
    const dialog = el("dialog", { class: `native-modal ${className}`.trim() });
    let answer = cancelValue;
    const close = (value) => {
      answer = value;
      dialog.close();
    };
    dialog.append(el("div", { class: "native-frame" }, build(close)));
    // Escape asks to leave the game (screenManager.js) instead of closing the window.
    dialog.addEventListener("cancel", (event) => event.preventDefault());
    dialog.addEventListener("contextmenu", (event) => {
      event.preventDefault();
      dialog.close();
    });
    dialog.addEventListener("close", () => {
      dialog.remove();
      resolve(answer);
    });
    // Drawn hidden first, then shown in one piece.
    dialog.classList.add("preparing");
    document.body.append(dialog);
    dialog.showModal();
    whenPainted(dialog).then(() => dialog.classList.remove("preparing"));
  });
}

/**
 * Opens a window whose content `draw(redraw, close)` returns and redraws after every change, like the
 * option windows that the original draws each frame. Resolves when it closes; right-click and back run
 * `onCancel` first. `className` is added to the dialog (city windows use it for their scale).
 */
export function nativeWindow(draw, onCancel, className = "") {
  let frame;
  return openModal((close) => {
    frame = el("div", { class: "native-window" });
    // A redraw is built in a hidden layer over the current one and replaces it once drawn.
    const redraw = () => {
      const layer = el("div", { class: "native-layer preparing" }, [draw(redraw, () => close(true))].flat(Infinity).filter(Boolean));
      frame.append(layer);
      whenPainted(layer).then(() => {
        if (!layer.isConnected) return;
        while (frame.firstChild !== layer) frame.firstChild.remove();
        layer.classList.remove("preparing");
      });
    };
    redraw();
    return frame;
  }, false, className).then((closedByButton) => {
    if (!closedByButton) onCancel?.();
  });
}

/**
 * Popup window (window 63): panel of 30 x 10 blocks at (80, 80), the title centred 20 pixels down,
 * the body centred 60 pixels down when it is narrower than 420 pixels, else wrapped from x 110, and the
 * accept button, with the cancel button left of it when `ask` is true. Resolves true for accept.
 */
export async function popupWindow(context, title, body, { ask = true } = {}) {
  const fits = (await context.fonts.centringWidth(body, GameFont.Black)) < POPUP_WRAP_WIDTH;
  const accept = await imageButton(context, PopupButton.Accept, title, null);
  const cancel = ask ? await imageButton(context, PopupButton.Cancel, title, null) : null;
  return openModal((close) => {
    accept.addEventListener("click", () => close(true));
    cancel?.addEventListener("click", () => close(false));
    return [
      place(el("div", { class: "panel" }), POPUP_X, POPUP_Y, 30 * 16, 10 * 16),
      place(el("h1", {}, title), POPUP_X, POPUP_Y + 20 - 2 * TEXT_DROP, POPUP_WIDTH),
      fits
        ? place(el("span", { class: "centred" }, body), POPUP_X, POPUP_Y + 60 - TEXT_DROP, POPUP_WIDTH)
        : place(el("p", { class: "wrapped", "data-wrap": POPUP_WRAP_WIDTH }, body), POPUP_X + 30, POPUP_Y + 60 - TEXT_DROP, POPUP_WRAP_WIDTH),
      place(accept, PopupButton.Accept.x, PopupButton.Accept.y),
      cancel ? place(cancel, PopupButton.Cancel.x, PopupButton.Cancel.y) : null,
    ];
  }, false);
}

/**
 * Message box (window 84) sized to its text like MessageBoxDraw: the panel spans the wider of title
 * and body plus 20 pixels, with the title on an inner panel and one framed button per answer.
 * `buttons` are `{ label, value }`; resolves with the chosen value, or the last one when cancelled.
 */
export async function messageBox(context, title, body, buttons) {
  const [titleWidth, bodyWidth] = await Promise.all([
    context.fonts.centringWidth(title, GameFont.Title),
    context.fonts.centringWidth(body, GameFont.Black),
  ]);
  const span = Math.max(titleWidth, bodyWidth) + 20;
  const left = MIDDLE_X - Math.trunc(span / 2);
  const top = MIDDLE_Y - 50;
  const blocks = Math.trunc((span + 15) / 16);
  const buttonWidth = Math.trunc(span / 3);
  const firstButtonX = MIDDLE_X - Math.trunc(buttonWidth / 2) * buttons.length;
  return openModal(
    (close) => [
      // MessageBoxDraw draws the panel blocks + 1 wide, so the inner panel keeps 8 pixels free on both sides.
      place(el("div", { class: "panel" }), left, top, (blocks + 1) * 16, 7 * 16),
      place(el("div", { class: "inner-panel" }), left + 8, top + 5, blocks * 16, 2 * 16),
      place(el("h2", {}, title), left + 16, top + 10 - TEXT_DROP, span),
      place(el("span", { class: "centred" }, body), left + 5, top + 48 - TEXT_DROP, span - 10),
      buttons.map(({ label, value }, index) =>
        place(
          el("button", { type: "button", class: "box-button", onclick: () => close(value) }, label),
          firstButtonX + index * buttonWidth,
          MIDDLE_Y + 20,
          buttonWidth,
          BOX_BUTTON_HEIGHT,
        ),
      ),
    ],
    buttons.at(-1).value,
  );
}
