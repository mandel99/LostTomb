/**
 * Family registry: choose, create or delete a family.
 * Original owners: game/ui/PlayerSelection.c, PlayerProfileActions.c (PlayerProfileOpenSelection,
 * PlayerProfileLoadClicked, PlayerProfileOpenMenu, PlayerSelectionConfirmDelete).
 */
import { el, render, button, place } from "../dom.js";
import { listScrollbar } from "../scrollbar.js";
import { ListView } from "../listView.js";
import { familyPopup, Popup } from "../popups.js";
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

/** Action buttons as [left, top, right, bottom] in game pixels: Create, Delete, Proceed, Return. */
const ACTION_RECTS = Object.freeze([
  [142, 332, 267, 357],
  [276, 332, 406, 357],
  [418, 332, 498, 357],
  [196, 362, 446, 387],
]);
/** Visible family rows (12 rows of 16 pixels from (160, 128)). */
const VISIBLE_ROWS = 12;
/** Bitmap text is drawn this many pixels above its drawing position. */
const TEXT_DROP = 3;

/** Places a button from a [left, top, right, bottom] rectangle. */
function placeRect(element, [left, top, right, bottom]) {
  return place(element, left, top, right - left, bottom - top);
}

/** Loads the chosen family's profile into the context (PlayerProfileLoadClicked). */
async function selectFamily(context, name) {
  context.playerName = name;
  context.profile = await loadProfile(context.gameFolder, name);
}

/** Opens the family menu, or tells the player that a name is required (PlayerProfileOpenMenu). */
async function proceed(context) {
  if (!context.playerName) {
    await familyPopup(context, Popup.NameRequired);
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

    // The selection is kept as a place in the list; it starts at the first family like the native
    // state does, so a single family is ready to proceed (PlayerSelectionLoadProfiles).
    const previous = context.familyRegistryIndex ?? 0;
    context.playerName = "";
    context.profile = null;

    const list = new ListView({
      label: texts.get(...Text.Title),
      visibleRows: VISIBLE_ROWS,
      onSelect: (name) => {
        context.familyRegistryIndex = names.indexOf(name);
        return selectFamily(context, name);
      },
      onActivate: async (name) => {
        await selectFamily(context, name);
        proceed(context);
      },
    });
    list.setItems(names);
    if (previous >= 0 && previous < names.length) await list.select(previous);

    /** Deletes the selected family after confirmation, then reloads the list. */
    const deleteSelected = async () => {
      if (!list.selected) return;
      if (await familyPopup(context, Popup.DeleteFamily, { ask: true })) await deleteFamily(gameFolder, list.selected);
      context.playerName = "";
      context.screens.show("player-selection");
    };

    // UiProfileScreenDrawLive: outer panel 24 x 23 blocks at (128, 40), the title centred on it 18 pixels
    // lower, the list on an inner panel of 20 x 13 blocks at (144, 120) and the scrollbar beside it.
    const [create, remove, proceedButton, back] = [
      button(texts.get(...Text.Create), () => context.screens.show("name-input")),
      button(texts.get(...Text.Delete), deleteSelected),
      button(texts.get(...Text.Proceed), () => proceed(context)),
      button(texts.get(...Text.Return), () => context.screens.show("front-menu")),
    ].map((action, index) => placeRect(action, ACTION_RECTS[index]));
    const scrollbar = await listScrollbar(context, list, {
      up: { x: 464, y: 120 },
      down: { x: 464, y: 300 },
      track: { x: 467, y: 146, widthBlocks: 2, heightBlocks: 10 },
      thumb: { x: 472, y: 145 },
      travel: 130,
      drag: { left: 464, right: 496, top: 145, bottom: 300, origin: 145, range: 130 },
      rows: VISIBLE_ROWS,
      pageRows: VISIBLE_ROWS,
    });
    render(
      root,
      el(
        "div",
        { class: "native-frame family-registry" },
        place(el("div", { class: "panel" }), 128, 40, 384, 368),
        place(el("h1", {}, texts.get(...Text.Title)), 128, 58 - TEXT_DROP, 384),
        place(list.element, 144, 120, 320, 208),
        scrollbar,
        create,
        remove,
        proceedButton,
        back,
      ),
    );
    list.element.focus({ preventScroll: true });

    // A right click returns to the front menu, as in the original dispatcher.
    context.screens.setBack(() => context.screens.show("front-menu"));
  },

};
