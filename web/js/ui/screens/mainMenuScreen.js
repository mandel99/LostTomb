/**
 * Main menu. Original owner: game/ui/MainMenu.c, MainMenuAction.c, FrontMenu*.c.
 */
export const mainMenuScreen = {
  name: "main-menu",

  /** Connects each menu button to its action. */
  mount(root, context) {
    const actions = {
      "campaign": () => alert("Kampaň: zatím neimplementováno"),
      "custom-map": () => alert("Vlastní mapa: zatím neimplementováno"),
      "load-game": () => alert("Nahrát hru: zatím neimplementováno"),
      "options": () => alert("Nastavení: zatím neimplementováno"),
      "change-folder": () => context.screens.show("folder"),
    };
    for (const button of root.querySelectorAll("[data-action]")) {
      button.onclick = actions[button.dataset.action];
    }
  },
};
