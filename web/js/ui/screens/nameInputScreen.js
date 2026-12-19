/**
 * New family: type a name or pick one from the list of Egyptian names.
 * Original owners: game/ui/FamilyMenuActions.c (FamilyBeginNew, FamilyOpenNameChoices,
 * FamilyChooseName), PlayerProfileActions.c (PlayerProfileAcceptNew).
 */
import { el, render, button } from "../dom.js";
import { askPopup, Popup, CommonText } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { trimPlayerName, profileExists, createFamily } from "../../core/profiles.js";

const Text = Object.freeze({
  Title: [31, 0],
  Continue: [13, 5],
  ChooseName: [13, 8],
});

/** Text group with the Egyptian name choices; entries 0 and 21 are column headings. */
const NAME_GROUP = 197;
const NAME_HEADINGS = new Set([0, 21]);
const NAME_COUNT = 42;

/** Longest family name: PlayerNameCapacity (32) minus the terminating zero. */
const MAX_NAME_LENGTH = 31;

/** Accepts the typed name: creates the family or reacts like PlayerProfileAcceptNew. */
async function acceptName(context, typed) {
  const name = trimPlayerName(typed);
  if (!name) {
    context.screens.show("player-selection");
    return;
  }
  const { gameFolder, texts } = context;
  if (await profileExists(gameFolder, name)) {
    // Duplicate family: accepting the popup begins a new family again.
    if (await askPopup(texts, Popup.DuplicateFamily)) context.screens.show("name-input");
    return;
  }
  context.profile = await createFamily(gameFolder, name);
  context.playerName = name;
  context.screens.show("main-menu");
}

/** Builds the grid of name choices (FamilyOpenNameChoices); a click fills the input. */
function nameChoices(texts, input) {
  const columns = [[], []];
  for (let index = 0; index < NAME_COUNT; index++) {
    const column = columns[index < NAME_COUNT / 2 ? 0 : 1];
    const text = texts.get(NAME_GROUP, index);
    column.push(
      NAME_HEADINGS.has(index)
        ? el("li", { class: "heading" }, text)
        : el("li", {}, button(text, () => {
            input.value = text;
            input.focus();
          })),
    );
  }
  return el("div", { class: "name-choices" }, columns.map((items) => el("ul", {}, items)));
}

export const nameInputScreen = {
  name: "name-input",

  /** Shows the name field with Continue and the optional list of names. */
  async mount(root, context) {
    const { texts } = context;
    await setMenuBackground(root, context, MenuImage.NameInput);

    const input = el("input", { type: "text", maxlength: MAX_NAME_LENGTH, autocomplete: "off", "aria-label": texts.get(...Text.Title) });
    const form = el(
      "form",
      { class: "panel name-input", onsubmit: (event) => (event.preventDefault(), acceptName(context, input.value)) },
      el("h1", {}, texts.get(...Text.Title)),
      input,
      el("button", { type: "submit" }, texts.get(...Text.Continue)),
      el("details", {}, el("summary", {}, texts.get(...Text.ChooseName)), nameChoices(texts, input)),
      button(texts.get(...CommonText.Cancel), () => context.screens.show("player-selection")),
    );
    render(root, form);
    input.focus();
    // Back (the cancel button's action) returns to the family registry.
    context.screens.setBack(() => context.screens.show("player-selection"));
  },
};
