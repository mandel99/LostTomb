/**
 * Game popup messages: text group 5 holds each message's title at `id` and its body at `id + 1`.
 * Original owners: game/ui/PopupMessage.c and WindowsStartupHostDrawFamilyMessage (the popup window
 * of the family registry) and game/ui/MessageBox.c (the Yes/No box of the menus and file dialog).
 */
import { messageBox, popupWindow } from "./dialogs.js";

/** Text group of popup messages. */
const POPUP_GROUP = 5;

/** Shared button and hint texts. */
export const CommonText = Object.freeze({
  No: [18, 0],
  Yes: [18, 1],
  Cancel: [18, 2],
  Ok: [18, 3],
  ClickToContinue: [13, 1],
});

/** Popup ids used by the menus (title id; the body is the next entry). */
export const Popup = Object.freeze({
  QuitGame: 0,
  DeleteFamily: 90,
  DuplicateFamily: 92,
  NameRequired: 94,
  FileExists: 110,
  NoMissionsWon: 141,
});

/** Title and body of a popup message. */
function popupTexts(texts, id) {
  return [texts.get(POPUP_GROUP, id), texts.get(POPUP_GROUP, id + 1)];
}

/** Asks with the Yes/No message box (MessageBox type 4); resolves true for Yes. */
export function askPopup(context, id) {
  return askYesNo(context, ...popupTexts(context.texts, id));
}

/** The front menu's quit question: FrontMenuConfirmExit takes the title from 5:1 and the body from 5:0. */
export function askQuit(context) {
  const [body, title] = popupTexts(context.texts, Popup.QuitGame);
  return askYesNo(context, title, body);
}

/** Whether the quit question is open, so a second Escape does not open another one. */
let quitAsked = false;

/**
 * Asks "Leave the Kingdom?" and, on yes, closes the game session: every window closes, sound stops and
 * the folder screen returns (the web page cannot close itself like the original's WM_CLOSE).
 */
export async function confirmQuit(context) {
  if (quitAsked) return;
  // On the browser's back the question is about leaving the page, and yes leaves it.
  const viaHistory = context.screens.historyBack;
  quitAsked = true;
  const leave = await askQuit(context).finally(() => (quitAsked = false));
  if (!leave) return;
  for (const dialog of document.querySelectorAll("dialog[open]")) dialog.close();
  context.music?.stop();
  context.speech?.stop();
  if (viaHistory) context.screens.leave();
  else context.screens.show("folder");
}

/** Yes/No message box with a title and body. */
function askYesNo(context, title, body) {
  const { texts } = context;
  return messageBox(context, title, body, [
    { label: texts.get(...CommonText.Yes), value: true },
    { label: texts.get(...CommonText.No), value: false },
  ]);
}

/**
 * Shows the popup window (window 63) of a popup message. With `ask` it has the accept and cancel buttons and
 * resolves true for accept; otherwise it has the accept button, or with `buttons` 0 only the "click to continue" line.
 * @param {object} context game context
 * @param {number} id popup id: its title entry in the popup group
 * @param {{ask?: boolean, buttons?: number}} [options] question popup, or the number of buttons
 * @returns {Promise<boolean>} true for accept
 */
export function familyPopup(context, id, { ask = false, buttons = ask ? 2 : 1 } = {}) {
  return popupWindow(context, ...popupTexts(context.texts, id), { buttons });
}
