/**
 * Load / save / delete dialog for a family's saved games (Save/<family>/*.sav).
 * Original owners: game/ui/FileMenuDrawLive.c (UiFileListDrawLive), LoadSaveActions.c
 * (LoadSaveSelectRow), FileDialogConfirm.c (FileDialogConfirm) and LoadSaveDialog.c (the scrollbar).
 *
 * Everything is placed at the original's coordinates in the 640 x 480 area.
 */
import { el, render, place } from "../dom.js";
import { openModal } from "../dialogs.js";
import { screenPicture } from "../screenPicture.js";
import { askPopup, Popup } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { whenPainted } from "../paintGate.js";
import { imageButton } from "../uiTextures.js";
import { listScrollbar } from "../scrollbar.js";
import { listSavedGames, familyFolder } from "../../core/profiles.js";
import { applyTextInputRules } from "../textInputRules.js";

/** Longest saved-game name and the width in game pixels that takes no more characters (native text field 2). */
const MAX_NAME_LENGTH = 32;
const NAME_WIDTH = 280;

const SAVE_EXTENSION = ".sav";

/** Dialog titles and messages (group 43). */
const Text = Object.freeze({
  SaveTitle: [43, 0],
  LoadTitle: [43, 1],
  FileMissing: [43, 2],
  Proceed: [43, 5],
  DeleteTitle: [43, 6],
  /** Name in the field until a game was saved or loaded. */
  DefaultName: [9, 6],
});
const TITLES = { save: Text.SaveTitle, load: Text.LoadTitle, delete: Text.DeleteTitle };

/** The cancel and accept image buttons of the dialog (tag 365); the scroll arrows come with the scrollbar. */
const Buttons = Object.freeze({
  Cancel: { x: 344, y: 335, tag: 365, offset: 4 },
  Accept: { x: 392, y: 335, tag: 365, offset: 0 },
});
/** Visible rows, first row y, row height and the text position (UiFileListDrawLive). */
const VISIBLE_ROWS = 12;
const ROW_X = 160;
const FIRST_ROW_Y = 130;
const ROW_HEIGHT = 16;
/** Click area of a saved game row: its top below the row's box, and its width (savedGameRowRects). */
const ROW_AREA = { y: 1, width: 288 };
/** The "file missing" title stays for 100 drawn frames (FileDialogConfirm sets the error to 100). */
const NOTICE_FRAMES = 100;
/** Bitmap text is drawn this many pixels below the position given to the elements here. */
const TEXT_DROP = 3;

/**
 * Strips a typed extension so it is always added exactly once.
 * @param {string} name typed name
 * @param {string} extension extension of the listed files
 * @returns {string} the name without it
 */
function baseName(name, extension) {
  const trimmed = name.trim();
  return trimmed.toLowerCase().endsWith(extension) ? trimmed.slice(0, -extension.length) : trimmed;
}

/**
 * The saved games of the family, the files the dialog shows by default.
 * @param {object} context game context
 * @returns {{folder: string, extension: string, titles: Object, titleX: number, list: () => Promise<string[]>, name: () => string,
 *   remember: (name: string) => void}} folder, extension, dialog titles and their left edge, the names, and the name last used
 */
function savedGameFiles(context) {
  const { texts, gameFolder, playerName } = context;
  return {
    folder: familyFolder(playerName), extension: SAVE_EXTENSION, titles: TITLES, titleX: 160,
    list: () => listSavedGames(gameFolder, playerName),
    name: () => context.lastSaveName ?? texts.get(...Text.DefaultName),
    remember: (name) => { context.lastSaveName = name; },
  };
}

/** Characters a Windows file name cannot hold; a name with one would reach another folder or no file at all. */
const INVALID_NAME_CHARACTERS = /[<>:"/\\|?*\u0000-\u001f]/;

/**
 * Tells whether a typed name is one plain file name of the family folder: no path parts, no reserved characters, and
 * no dot or space at its end. The typed name is the only file the dialog may write or delete.
 * @param {string} name typed name without the extension
 * @returns {boolean} true when the name stays inside the family folder
 */
function isPlainFileName(name) {
  return !INVALID_NAME_CHARACTERS.test(name) && !/[. ]$/.test(name);
}

/** A text at a drawing position in a font. */
function textAt(text, x, y, font = "Black") {
  return place(el("span", { "data-font": font }, text), x, y - TEXT_DROP);
}

/** Runs `done` after `frames` animation frames. */
function afterFrames(frames, done) {
  const step = (left) => (left <= 0 ? done() : requestAnimationFrame(() => step(left - 1)));
  step(frames);
}

/**
 * Builds the dialog with its list of saved games.
 * @param {object} context game context with the texts, images, game folder and family name
 * @param {{mode: string, back: () => void, load: (path: string) => void, reopen: () => void, save?: (path: string) => Promise<unknown>, files?: Object}} actions
 *   mode "load", "save" or "delete"; `back` leaves the dialog, `load` starts a saved game, `save` writes the running game and
 *   `reopen` lists the games again after one was deleted; `files` describes other files than the saved games (savedGameFiles)
 * @returns {Promise<{form: HTMLElement, focus: () => void}>} the dialog and the action that puts the text cursor in its name field
 */
async function buildFileDialog(context, { mode, back, load, reopen, save, files = savedGameFiles(context) }) {
  const { texts, gameFolder } = context;
  const names = await files.list();
  const titles = files.titles;

  // The name field: a transparent text input over the typed name, so phones open their keyboard.
  const input = el("input", { type: "text", autocomplete: "off", class: "typing", "aria-label": texts.get(...titles[mode]) });
  input.value = files.name();
  const shown = el("span", { class: "typed-name", "data-font": "White" });
  const showName = () => (shown.textContent = input.value);
  input.addEventListener("input", showName);
  showName();
  const rules = applyTextInputRules(input, { maxLength: MAX_NAME_LENGTH, width: NAME_WIDTH, fonts: context.fonts });

  const title = place(el("h1", {}, texts.get(...titles[mode])), files.titleX, 50 - TEXT_DROP, 304);
  let notice = 0;
  /**
   * Shows the "file missing" title for a while (the dialog's error countdown, which starts again with every miss). The
   * native red text colour does not show: the glyphs of the title font keep their own pixels.
   */
  const showMissing = () => {
    title.textContent = texts.get(...Text.FileMissing);
    const shown = ++notice;
    afterFrames(NOTICE_FRAMES, () => {
      if (shown === notice) title.textContent = texts.get(...titles[mode]);
    });
  };

  /** Accepts the typed name like FileDialogConfirm. */
  const confirm = async () => {
    const name = baseName(input.value, files.extension);
    if (!name) return;
    if (!isPlainFileName(name)) return mode === "save" ? undefined : showMissing();
    const path = `${files.folder}/${name}${files.extension}`;
    const exists = await gameFolder.has(path);
    if (mode !== "save" && !exists) return showMissing();
    if (mode === "load") {
      context.music.stop();
      files.remember(name);
      load(path);
      return;
    }
    if (mode === "delete") {
      await gameFolder.deleteFile(path);
      files.remember(name);
      reopen();
      return;
    }
    if (exists && !(await askPopup(context, Popup.FileExists))) return;
    await save(path);
    files.remember(name);
    back();
  };

  // The saved games: green rows, white under the pointer; a click copies the name into the field.
  const rows = el(
    "div",
    { class: "file-rows" },
    names.map((name) => {
      const label = place(el("span", { "data-font": "Green" }, name), 0, -ROW_AREA.y);
      const row = el("button", { type: "button", class: "plain" }, label);
      row.addEventListener("pointerenter", () => (label.dataset.font = "White"));
      row.addEventListener("pointerleave", () => (label.dataset.font = "Green"));
      row.addEventListener("click", () => {
        input.value = name;
        showName();
        void rules.measure();
      });
      row.addEventListener("dblclick", confirm);
      return el("div", {}, place(row, 0, ROW_AREA.y, ROW_AREA.width, ROW_HEIGHT));
    }),
  );
  const scrollbar = await listScrollbar(context, { element: rows }, {
    up: { x: 464, y: 120 },
    down: { x: 464, y: 300 },
    track: { x: 467, y: 144, widthBlocks: 2, heightBlocks: 10 },
    thumb: { x: 472, y: 145 },
    travel: 130,
    drag: { left: 464, right: 496, top: 145, bottom: 300, origin: 145, range: 130 },
    rows: VISIBLE_ROWS,
    pageRows: VISIBLE_ROWS,
  });

  const form = el(
    "form",
    { class: "native-frame file-dialog", onsubmit: (event) => (event.preventDefault(), confirm()) },
    place(el("div", { class: "panel" }), 128, 40, 24 * 16, 21 * 16),
    place(el("div", { class: "inner-panel" }), 144, 80, 20 * 16, 2 * 16),
    place(el("div", { class: "inner-panel" }), 144, 120, 20 * 16, 13 * 16),
    title,
    place(rows, ROW_X, FIRST_ROW_Y - TEXT_DROP, 300, VISIBLE_ROWS * ROW_HEIGHT),
    scrollbar,
    place(shown, ROW_X, 90 - TEXT_DROP),
    place(input, 144, 80, 20 * 16, 2 * 16),
    textAt(texts.get(...Text.Proceed), 224, 342),
    place(await imageButton(context, Buttons.Cancel, texts.get(...titles[mode]), back), Buttons.Cancel.x, Buttons.Cancel.y),
    place(await imageButton(context, Buttons.Accept, texts.get(...Text.Proceed), confirm), Buttons.Accept.x, Buttons.Accept.y),
  );
  const focus = () => {
    input.focus({ preventScroll: true });
    input.setSelectionRange(input.value.length, input.value.length);
  };
  return { form, focus };
}

/**
 * Opens the dialog over the running city. The native dialog is only another current window: the city stays loaded and
 * stands still under it, and leaving the dialog shows it again (LoadSaveEnterLoad, FileDialogConfirm).
 * @param {object} context game context
 * @param {HTMLElement} cityRoot section of the city screen, whose picture stays behind the dialog while another game loads
 * @param {{mode: string, save?: (path: string) => Promise<unknown>, files?: Object, open?: (path: string) => Promise<unknown>}} options
 *   dialog mode, the writer of the running game, and for other files than saved games their description and what opens one
 * @returns {Promise<void>} resolves when the dialog closes
 */
export async function openCityFileDialog(context, cityRoot, {
  mode, save, files, open = (path) => context.screens.show("city", { savePath: path }),
}) {
  const holder = el("div", {});
  let close = null;
  /** Lists the saved games again in the open dialog. */
  const fill = async () => {
    const { form, focus } = await buildFileDialog(context, {
      mode, save, files, back: () => close(true), reopen: () => void fill(),
      load: async (path) => {
        const dialog = holder.closest("dialog");
        const picture = screenPicture(cityRoot);
        dialog.classList.add("over-city");
        dialog.prepend(picture);
        await open(path);
        close(true);
      },
    });
    render(holder, form);
    if (close) focus();
    return focus;
  };
  const focus = await fill();
  const closed = openModal((done) => {
    close = done;
    return holder;
  }, false, "city-file-dialog");
  // A hidden field takes no focus: the dialog shows itself once it is painted.
  void whenPainted(holder).then(focus);
  await closed;
}

export const fileDialogScreen = {
  name: "file-dialog",

  /**
   * Shows the dialog of the family menu.
   * @param {HTMLElement} root section of the screen
   * @param {object} context game context
   * @param {{mode?: string, returnTo?: string}} [params] dialog mode and the screen to go back to
   * @returns {Promise<void>} resolves when the dialog is on the page
   */
  async mount(root, context, { mode = "load", returnTo = "main-menu" } = {}) {
    await setMenuBackground(root, context, MenuImage.FamilyMenu);
    const back = () => context.screens.show(returnTo);
    context.screens.setBack(back);
    const { form, focus } = await buildFileDialog(context, {
      mode, back,
      load: (path) => context.screens.show("city", { savePath: path }),
      reopen: () => context.screens.show("file-dialog", { mode, returnTo }),
    });
    render(root, form);
    focus();
  },
};
