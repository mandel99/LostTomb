/**
 * Load / save / delete dialog for a family's saved games (Save/<family>/*.sav).
 * Original owners: game/ui/LoadSaveActions.c (EnterDialog, LoadSaveSelectRow),
 * FileDialogConfirm.c (FileDialogConfirm), LoadSaveDialog.c.
 */
import { el, render, button } from "../dom.js";
import { ListView } from "../listView.js";
import { askPopup, Popup, CommonText } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { listSavedGames, familyFolder } from "../../core/profiles.js";

const SAVE_EXTENSION = ".sav";

/** Dialog titles and messages (group 43). */
const Text = Object.freeze({
  SaveTitle: [43, 0],
  LoadTitle: [43, 1],
  FileMissing: [43, 2],
  Proceed: [43, 5],
  DeleteTitle: [43, 6],
});

const TITLES = { save: Text.SaveTitle, load: Text.LoadTitle, delete: Text.DeleteTitle };

/** Strips a typed ".sav" so the extension is always added exactly once. */
function baseName(name) {
  return name.trim().replace(/\.sav$/i, "");
}

export const fileDialogScreen = {
  name: "file-dialog",

  /**
   * `params.mode` is "load", "save" or "delete"; `params.returnTo` is the screen to go back to;
   * `params.save(path)` writes the current game for save mode.
   */
  async mount(root, context, { mode = "load", returnTo = "main-menu", save } = {}) {
    const { texts, gameFolder, playerName } = context;
    await setMenuBackground(root, context, MenuImage.FamilyMenu);
    const names = await listSavedGames(gameFolder, playerName);
    const input = el("input", { type: "text", autocomplete: "off", value: context.lastSaveName ?? "" });
    const message = el("p", { class: "status", role: "status" });
    const back = () => context.screens.show(returnTo);
    context.screens.setBack(back);

    /** Confirms the typed name like FileDialogConfirm. */
    const confirm = async () => {
      const name = baseName(input.value);
      if (!name) return;
      const path = `${familyFolder(playerName)}/${name}${SAVE_EXTENSION}`;
      const exists = await gameFolder.has(path);
      if (mode !== "save" && !exists) {
        message.textContent = texts.get(...Text.FileMissing);
        input.value = context.lastSaveName ?? "";
        return;
      }
      if (mode === "load") {
        context.music.stop();
        context.lastSaveName = name;
        context.screens.show("city", { savePath: path });
        return;
      }
      if (mode === "delete") {
        await gameFolder.deleteFile(path);
        context.screens.show("file-dialog", { mode, returnTo, save });
        return;
      }
      if (exists && !(await askPopup(texts, Popup.FileExists))) return;
      await save(path);
      context.lastSaveName = name;
      back();
    };

    const list = new ListView({
      onSelect: (name) => (input.value = name),
      onActivate: (name) => ((input.value = name), confirm()),
    });
    list.setItems(names);

    render(
      root,
      el(
        "form",
        { class: "panel file-dialog", onsubmit: (event) => (event.preventDefault(), confirm()) },
        el("h1", {}, texts.get(...TITLES[mode])),
        list.element,
        input,
        message,
        el(
          "div",
          { class: "button-row" },
          el("button", { type: "submit" }, texts.get(...Text.Proceed)),
          button(texts.get(...CommonText.Cancel), back),
        ),
      ),
    );
    input.focus();
    input.setSelectionRange(input.value.length, input.value.length);
  },
};
