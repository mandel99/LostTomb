/**
 * New family: type a name or pick one from the list of Egyptian names.
 * Original owners: game/ui/FamilyMenuActions.c (FamilyBeginNew, FamilyOpenNameChoices,
 * FamilyChooseName), PlayerProfileActions.c (PlayerProfileAcceptNew).
 */
import { el, render, button, place } from "../dom.js";
import { familyPopup, Popup } from "../popups.js";
import { imageButton } from "../uiTextures.js";
import { applyTextInputRules } from "../textInputRules.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";
import { trimPlayerName, profileExists, createFamily, listProfiles } from "../../core/profiles.js";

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
/** Width of the name in game pixels that takes no more characters (native text field 1). */
const NAME_WIDTH = 104;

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
    if (await familyPopup(context, Popup.DuplicateFamily)) context.screens.show("name-input");
    return;
  }
  context.profile = await createFamily(gameFolder, name);
  context.playerName = name;
  // The new family stays selected in the registry (the last matching row of the reloaded list).
  const row = (await listProfiles(gameFolder)).lastIndexOf(name);
  if (row >= 0) context.familyRegistryIndex = row;
  context.screens.show("main-menu");
}

/** Accept arrow (tag 461) beside "Continue". */
const ACCEPT_ARROW = Object.freeze({ x: 464, y: 249, tag: 461, offset: 0 });
/** "OK" under the name choices (group 18). */
const OK_TEXT = [18, 3];

/**
 * The list of Egyptian names (PlayerNameChoicesDraw): an outer panel of 26 x 28 blocks at (110, 30),
 * two columns of 21 rows 20 pixels apart, the headings in the normal font and the chosen name in red.
 * Picking a name fills the field; OK closes the list.
 */
function nameChoices(texts, current, choose, close) {
  const names = [];
  for (let index = 0; index < NAME_COUNT; index++) {
    const column = index >= NAME_COUNT / 2 ? 1 : 0;
    const row = index - column * (NAME_COUNT / 2);
    const text = texts.get(NAME_GROUP, index);
    const x = 110 + (column ? 235 : 10);
    const y = 30 + 14 + row * 20 - 3;
    if (NAME_HEADINGS.has(index)) {
      names.push(place(el("span", {}, text), x, y));
      continue;
    }
    const pick = button(el("span", { "data-font": text === current ? "Red" : "Black" }, text), () => choose(text), { className: "plain" });
    names.push(place(pick, x, y));
  }
  return el(
    "div",
    { class: "name-choices" },
    place(el("div", { class: "panel" }), 110, 30, 416, 448),
    names,
    place(button(texts.get(...OK_TEXT), close), 435, 444, 75, 18),
  );
}

export const nameInputScreen = {
  name: "name-input",

  /**
   * Draws the panel like PlayerNameInputDraw: outer panel of 24 x 8 blocks at (128, 160), the title,
   * the name field on an inner panel of 20 x 2 blocks at (160, 208) with a blinking caret, the
   * name-list button and "Continue" with its arrow. A transparent text input over the field takes the
   * typing, so phones open their keyboard when the field is touched.
   */
  async mount(root, context) {
    const { texts } = context;
    await setMenuBackground(root, context, MenuImage.NameInput);

    const input = el("input", { type: "text", maxlength: MAX_NAME_LENGTH, autocomplete: "off", "aria-label": texts.get(...Text.Title), class: "typing" });
    const shown = el("span", { class: "typed-name", "data-font": "White" });
    const showName = () => (shown.textContent = input.value);
    input.addEventListener("input", showName);
    const rules = applyTextInputRules(input, { maxLength: MAX_NAME_LENGTH, width: NAME_WIDTH, fonts: context.fonts, verticalCursor: true });
    const accept = () => acceptName(context, input.value);
    const choices = el("div", { class: "name-choices-layer" });

    /** Opens or closes the list of names (FamilyOpenNameChoices / FamilyChooseName). */
    const openChoices = () => {
      const close = () => {
        render(choices);
        input.focus({ preventScroll: true });
      };
      const choose = (name) => {
        input.value = name;
        showName();
        void rules.measure();
        render(choices, nameChoices(texts, name, choose, close));
      };
      render(choices, nameChoices(texts, input.value, choose, close));
    };

    render(
      root,
      el(
        "form",
        { class: "native-frame name-input", onsubmit: (event) => (event.preventDefault(), accept()) },
        place(el("div", { class: "panel" }), 128, 160, 384, 128),
        place(el("h1", {}, texts.get(...Text.Title)), 128, 169, 384),
        place(el("div", { class: "inner-panel" }), 160, 208, 320, 32),
        place(shown, 176, 213),
        place(input, 160, 208, 320, 32),
        place(button("", openChoices), 352, 246, 25, 25),
        place(el("span", { class: "centred" }, texts.get(...Text.ChooseName)), 145, 253, 180),
        place(el("span", {}, texts.get(...Text.Continue)), 395, 252),
        place(await imageButton(context, ACCEPT_ARROW, texts.get(...Text.Continue), accept), ACCEPT_ARROW.x, ACCEPT_ARROW.y),
        choices,
      ),
    );
    input.focus({ preventScroll: true });
    // Back closes the name list first, otherwise returns to the family registry.
    context.screens.setBack(() => (choices.firstChild ? render(choices) : context.screens.show("player-selection")));
  },
};
