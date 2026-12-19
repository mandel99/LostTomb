/**
 * Game popup messages. Original owner: game/ui/PopupMessage.c — a popup shows text group 5:
 * entry `id` as the title and `id + 1` as the body; without buttons "Click to continue" is shown.
 */
import { confirmDialog, messageDialog } from "./dialogs.js";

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

/** Yes/No labels from the game texts. */
export function yesNoLabels(texts) {
  return { yes: texts.get(...CommonText.Yes), no: texts.get(...CommonText.No) };
}

/** Shows a popup with Yes/No buttons; resolves true for Yes. */
export function askPopup(texts, id) {
  return confirmDialog(texts.get(POPUP_GROUP, id), texts.get(POPUP_GROUP, id + 1), yesNoLabels(texts));
}

/** Shows a button-less popup (closed by click, like the original "Click to continue"). */
export function tellPopup(texts, id) {
  return messageDialog(texts.get(POPUP_GROUP, id), texts.get(POPUP_GROUP, id + 1), texts.get(...CommonText.Ok));
}
