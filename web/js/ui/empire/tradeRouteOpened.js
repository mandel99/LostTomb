/**
 * The trade route opened window (window TradeRouteOpened) that follows an accepted route payment on the world map: its
 * panel (UiTradeRoutePanelDraw in game/ui/MenuPanelsLive.c) over the map, and the two image buttons of the window
 * (TradeOpenedFrame in game/platform/WindowsAdvisors.c): the commerce overseer and the way back to the map.
 */
import { el, place } from "../dom.js";
import { nativeWindow } from "../dialogs.js";
import { imageButton } from "../uiTextures.js";
import { panel, centred, multiline, text, gameText } from "../advisors/advisorPage.js";

/** Text group of the window: the title, the route lines and the overseer note. */
const TEXTS = 142;
const Entry = Object.freeze({ title: 0, opened: 1, overseer: 2, seaNote: 3 });
/** Panel of 30 by 14 blocks at (80, 64), the centred title and the wrapped lines (at x 112, 416 pixels wide). */
const PANEL = Object.freeze({ x: 80, y: 64, width: 30, height: 14, titleY: 80, titleWidth: 480 });
const LINE = Object.freeze({ x: 112, width: 416, seaFirstY: 120, seaSecondY: 184, landY: 152, noteX: 128, noteY: 256 });
/** Image buttons (the native table of the window): the commerce overseer and the return to the world map. */
const OVERSEER_BUTTON = Object.freeze({ x: 92, y: 248, tag: 375, offset: 12 });
const BACK_BUTTON = Object.freeze({ x: 522, y: 252, tag: 403, offset: 4 });

/**
 * Shows the trade route opened window over the world map.
 * @param {object} context the port context with the texts and images
 * @param {boolean} sea true for a sea route, which adds the second line
 * @returns {Promise<"map"|"advisor">} the button chosen: back to the map, or the commerce overseer
 */
export async function tradeRouteOpenedWindow(context, sea) {
  let choice = "map";
  const label = gameText(context, TEXTS, Entry.title);
  const overseer = await imageButton(context, OVERSEER_BUTTON, label, null);
  const back = await imageButton(context, BACK_BUTTON, label, null);
  await nativeWindow((redraw, close) => {
    overseer.onclick = () => { choice = "advisor"; close(); };
    back.onclick = () => { choice = "map"; close(); };
    const lines = sea
      ? [multiline(LINE.x, LINE.seaFirstY, LINE.width, gameText(context, TEXTS, Entry.opened)),
        multiline(LINE.x, LINE.seaSecondY, LINE.width, gameText(context, TEXTS, Entry.seaNote))]
      : [multiline(LINE.x, LINE.landY, LINE.width, gameText(context, TEXTS, Entry.opened))];
    return [
      panel(PANEL.x, PANEL.y, PANEL.width, PANEL.height),
      centred(PANEL.x, PANEL.titleY, PANEL.titleWidth, label, "Title"),
      ...lines,
      text(LINE.noteX, LINE.noteY, gameText(context, TEXTS, Entry.overseer)),
      place(overseer, OVERSEER_BUTTON.x, OVERSEER_BUTTON.y),
      place(back, BACK_BUTTON.x, BACK_BUTTON.y),
    ];
  }, null);
  return choice;
}
