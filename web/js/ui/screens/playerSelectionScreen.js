/**
 * Family registry: choose, create or delete a family.
 * Original owners: game/ui/PlayerSelection.c, PlayerProfileActions.c (PlayerProfileOpenSelection,
 * PlayerProfileLoadClicked, PlayerProfileOpenMenu, PlayerSelectionConfirmDelete).
 */
import { el, render, button } from "../dom.js";
import { ListView } from "../listView.js";
import { askPopup, tellPopup, Popup } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { listProfiles, loadProfile, deleteFamily } from "../../core/profiles.js";
import { MENU_MUSIC } from "./frontMenuScreen.js";

/** Texts of the family registry (group 292). */
const Text = Object.freeze({
  Create: [292, 0],
  Delete: [292, 1],
  Proceed: [292, 2],
  Title: [292, 3],
  Return: [292, 4],
});

/** Loads the chosen family's profile into the context (PlayerProfileLoadClicked). */
async function selectFamily(context, name) {
  context.playerName = name;
  context.profile = await loadProfile(context.gameFolder, name);
}

/** Opens the family menu, or tells the player that a name is required (PlayerProfileOpenMenu). */
async function proceed(context) {
  if (!context.playerName) {
    await tellPopup(context.texts, Popup.NameRequired);
    return;
  }
  context.screens.show("main-menu");
}

export const playerSelectionScreen = {
  name: "player-selection",

  /** Reloads the profile list; with no families it starts a new one right away. */
  async mount(root, context) {
    const { texts, gameFolder } = context;
    await setMenuBackground(root, context, MenuImage.PlayerSelection);
    context.music.play(MENU_MUSIC);

    const names = await listProfiles(gameFolder);
    if (names.length === 0) {
      context.screens.show("name-input");
      return;
    }

    const previous = context.playerName;
    context.playerName = "";
    context.profile = null;

    const list = new ListView({
      label: texts.get(...Text.Title),
      onSelect: (name) => selectFamily(context, name),
      onActivate: async (name) => {
        await selectFamily(context, name);
        proceed(context);
      },
    });
    list.setItems(names);
    const previousIndex = names.indexOf(previous);
    if (previousIndex >= 0) await list.select(previousIndex);

    /** Deletes the selected family after confirmation, then reloads the list. */
    const deleteSelected = async () => {
      if (!list.selected) return;
      if (await askPopup(texts, Popup.DeleteFamily)) await deleteFamily(gameFolder, list.selected);
      context.playerName = "";
      context.screens.show("player-selection");
    };

    render(
      root,
      el(
        "div",
        { class: "panel family-registry" },
        el("h1", {}, texts.get(...Text.Title)),
        list.element,
        el(
          "div",
          { class: "button-row" },
          button(texts.get(...Text.Create), () => context.screens.show("name-input")),
          button(texts.get(...Text.Delete), deleteSelected),
          button(texts.get(...Text.Proceed), () => proceed(context)),
        ),
        button(texts.get(...Text.Return), () => context.screens.show("front-menu")),
      ),
    );
    list.element.focus();

    // A right click returns to the front menu, as in the original dispatcher.
    root.oncontextmenu = (event) => {
      event.preventDefault();
      context.screens.show("front-menu");
    };
  },

  /** Removes the right-click handler. */
  unmount() {
    document.querySelector('[data-screen="player-selection"]').oncontextmenu = null;
  },
};
