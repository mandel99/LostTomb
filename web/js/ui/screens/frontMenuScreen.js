/**
 * Front (title) menu. Original owners: game/ui/FrontMenuAction.c (FrontMenuDispatchAction),
 * FrontMenuRender.c, FrontMenuInput.c.
 */
import { el, render, button, place } from "../dom.js";
import { askPopup, Popup } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";

/** Music of the logo, front and family menus (FrontMenuUpdateMusic). */
export const MENU_MUSIC = "AUDIO/Music/setup.mp3";

/** Text group of the front-menu labels. */
const FRONT_TEXT = 30;

/**
 * The second label: the original opens its support site with a text from the game files; the port
 * links to its own repository instead, with its own label.
 */
const PROJECT_WEBSITE = "https://github.com/mandel99/LostTomb";
const PROJECT_LABEL = "Visit LostTomb on GitHub";

/** Large labels 256 x 25 pixels at (192, 100), one every 40 pixels (frontMenuRects). */
const FIRST_LABEL_Y = 100;
const LABEL_STEP = 40;

/** Asks "Leave the Kingdom?" and, on yes, closes the game session (back to the folder screen). */
export async function confirmQuit(context) {
  if (!(await askPopup(context.texts, Popup.QuitGame))) return;
  context.music.stop();
  context.screens.show("folder");
}

export const frontMenuScreen = {
  name: "front-menu",

  /** Builds the front-menu buttons in the original order and makes the back action ask to quit. */
  async mount(root, context) {
    const { texts } = context;
    await setMenuBackground(root, context, MenuImage.FrontMenu);
    context.music.play(MENU_MUSIC);

    const label = (index) => texts.get(FRONT_TEXT, index);
    // Five labels in their fixed order (frontMenuLabels): play, project site, custom maps, high scores, quit.
    const actions = [
      [0, () => {
        context.continueCampaignPending = false;
        context.screens.show("player-selection");
      }],
      [PROJECT_LABEL, () => open(PROJECT_WEBSITE, "_blank", "noopener")],
      [3, () => context.screens.show("map-selection", { list: "custom", returnTo: "front-menu" })],
      [5, () => context.screens.show("high-scores")],
      [4, () => confirmQuit(context)],
    ];
    render(
      root,
      el(
        "nav",
        { class: "native-frame front-menu" },
        actions.map(([text, action], index) =>
          place(button(el("span", {}, typeof text === "string" ? text : label(text)), action, { className: "label" }), 192, FIRST_LABEL_Y + index * LABEL_STEP, 256, 25),
        ),
      ),
    );

    // Escape (and every other back action) asks to leave the game.
    context.screens.setBack(() => confirmQuit(context));
  },
};
