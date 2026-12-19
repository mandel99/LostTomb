/**
 * Front (title) menu. Original owners: game/ui/FrontMenuAction.c (FrontMenuDispatchAction),
 * FrontMenuRender.c, FrontMenuInput.c.
 */
import { el, render, button } from "../dom.js";
import { askPopup, Popup } from "../popups.js";
import { MenuImage, setMenuBackground } from "../menuImages.js";

/** Music of the logo, front and family menus (FrontMenuUpdateMusic). */
export const MENU_MUSIC = "AUDIO/Music/setup.mp3";

/** Text group of the front-menu labels. */
const FRONT_TEXT = 30;

/** Asks "Leave the Kingdom?" and, on yes, closes the game session (back to the folder screen). */
export async function confirmQuit(context) {
  if (!(await askPopup(context.texts, Popup.QuitGame))) return;
  context.music.stop();
  context.screens.show("folder");
}

export const frontMenuScreen = {
  name: "front-menu",

  /** Builds the front-menu buttons in the original order and binds Escape to quit. */
  async mount(root, context) {
    const { texts } = context;
    await setMenuBackground(root, context, MenuImage.FrontMenu);
    context.music.play(MENU_MUSIC);

    const label = (index) => texts.get(FRONT_TEXT, index);
    render(
      root,
      el(
        "nav",
        { class: "panel menu bare" },
        // Action 0: family registry; a pending "continue campaign" is cleared.
        button(label(0), () => {
          context.continueCampaignPending = false;
          context.screens.show("player-selection");
        }),
        // Action 1: support web site (opened in a new tab instead of minimising the game).
        context.supportWebsite ? button(label(2), () => open(context.supportWebsite, "_blank", "noopener")) : null,
        // Action 2: custom maps; map selection returns to this menu afterwards.
        button(label(3), () => context.screens.show("map-selection", { list: "custom", returnTo: "front-menu" })),
        // Action 3: greatest families (high scores).
        button(label(5), () => context.screens.show("high-scores")),
        // Action 4: quit, same as Escape.
        button(label(4), () => confirmQuit(context)),
      ),
    );

    this.keyHandler = (event) => {
      if (event.key === "Escape" && !document.querySelector("dialog[open]")) confirmQuit(context);
    };
    addEventListener("keydown", this.keyHandler);
  },

  /** Removes the Escape handler. */
  unmount() {
    removeEventListener("keydown", this.keyHandler);
  },
};
