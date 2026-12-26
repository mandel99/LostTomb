/**
 * Switches between screens. Each screen owns one <section data-screen="name">;
 * sections not present in index.html are created on first use.
 * A screen module exports `{ name, className?, mount(root, context, params), unmount?() }`.
 *
 * Step back: a screen registers its back action with `setBack` while it is shown. The original
 * takes the right mouse button for it; here the right button and the phone's back gesture (browser
 * history) run it. An open popup is cancelled first. Escape asks to leave the game in every window,
 * like the original's window procedure (WindowProcedureKeyboard), and F6 switches full screen.
 *
 * A new screen is built hidden over the old one and replaces it only once its pictures are drawn, so
 * no half-drawn window ever shows.
 */
import { whenPainted } from "./paintGate.js";
import { confirmQuit } from "./popups.js";

/** A screen still busy after this long (a movie, a timed transition) is shown while it works. */
const REVEAL_AFTER_MS = 400;
/** Screen shown in place of one that fails to open. */
const HOME_SCREEN = "main-menu";
// A screen with `revealWhenMounted: true` is shown only once its mount has finished (all its pictures decoded).

/** Switches the page between full screen and a window (the original's F6). */
function toggleFullscreen() {
  if (document.fullscreenElement) document.exitFullscreen().catch(() => null);
  else document.documentElement.requestFullscreen?.().catch(() => null);
}

export class ScreenManager {
  #screens = new Map();
  #current = null;
  #context;
  #back = null;
  /** Number of the last request to show a screen; an older one that ends later reveals nothing. */
  #request = 0;
  /** True while a back action runs because of the browser's back (gesture or button). */
  #historyBack = false;

  /** `context` is passed to every screen (game folder, texts, sprites, profile...). */
  constructor(context) {
    this.#context = context;
    addEventListener("contextmenu", (event) => {
      if (event.target.closest?.("input, textarea")) return;
      // A window, a menu or the city map that answered the right click itself has cancelled the event.
      if (event.defaultPrevented) return;
      event.preventDefault();
      // A long press on a touch screen also opens the context menu; only the mouse's right button steps back.
      if (event.pointerType && event.pointerType !== "mouse") return;
      this.back();
    });
    addEventListener("keydown", (event) => {
      // Alt+X is the native second Escape (WM_SYSKEYDOWN posts it).
      if (event.key === "Escape" || (event.altKey && !event.ctrlKey && event.code === "KeyX")) {
        event.preventDefault();
        // The texts come with the game folder; the folder and loading screens have nothing to leave.
        if (this.#context.texts) confirmQuit(this.#context);
      } else if (event.key === "F6") {
        event.preventDefault();
        toggleFullscreen();
      }
    });
    this.#guardHistory();
  }

  /**
   * Keeps the browser's back inside the game. The page holds one history entry of its own; browsers skip
   * entries added without user input, so it is added again on the next press or key after each use.
   * Backing past it runs the current back action, or asks to leave the game where there is none; leaving
   * the page in another way makes the browser ask first once the game is loaded.
   */
  #guardHistory() {
    const arm = () => {
      if (!history.state?.game) history.pushState({ game: true }, "");
    };
    for (const type of ["pointerdown", "keydown"]) addEventListener(type, arm, { capture: true, passive: true });
    addEventListener("popstate", () => {
      if (!this.#context.texts) return history.back();
      this.#historyBack = true;
      try {
        if (document.querySelector("dialog[open]") || this.#back) this.back();
        else confirmQuit(this.#context);
      } finally {
        this.#historyBack = false;
      }
    });
    addEventListener("beforeunload", (event) => {
      if (!this.#context.texts || this.leaving) return;
      event.preventDefault();
      event.returnValue = "";
    });
  }

  /** True when the back action now running came from the browser's back; read it before any await. */
  get historyBack() {
    return this.#historyBack;
  }

  /** Leaves the page the way the player came, after the game has asked (the quit question on back). */
  leave() {
    this.leaving = true;
    history.back();
  }

  /** Sets the action that steps back from the current screen (null: none). */
  setBack(action) {
    this.#back = action;
  }

  /** Steps back: cancels an open popup, or runs the current screen's back action. */
  back() {
    // The dialog in front is the last one opened (a question over the saved-game dialog).
    const dialog = [...document.querySelectorAll("dialog[open]")].at(-1);
    if (dialog) {
      dialog.close("");
      return;
    }
    this.#back?.();
  }

  /** Name of the visible screen. */
  get current() {
    return this.#current?.name ?? null;
  }

  /** Registers screen modules. */
  register(...screens) {
    for (const screen of screens) this.#screens.set(screen.name, screen);
  }

  /**
   * Hides the current screen and shows the named one with optional parameters. A screen that fails to open, such as a city
   * whose saved game is damaged, leads to the main menu: the screen before it is closed by then. (The original reads such a
   * file without a check and runs on whatever it holds.)
   */
  async show(name, params = {}) {
    try {
      await this.#open(name, params);
    } catch (error) {
      if (name === HOME_SCREEN || !this.#context.texts || !this.#screens.has(HOME_SCREEN)) throw error;
      console.error(`The screen ${name} did not open`, error);
      // Another screen may have been asked for while this one was still loading.
      if (this.#current === this.#screens.get(name)) await this.show(HOME_SCREEN);
    }
  }

  /** Closes the current screen, builds the named one and reveals it once it is drawn. */
  async #open(name, params) {
    const next = this.#screens.get(name);
    if (!next) throw new Error(`Unknown screen: ${name}`);
    this.#current?.unmount?.();
    this.#current = next;
    const request = ++this.#request;
    this.#back = null;
    const root = this.#sectionOf(next);
    // The old screen stays visible until the new one is drawn.
    root.classList.add("preparing");
    root.hidden = false;
    const mounting = next.mount(root, this.#context, params);
    if (next.revealWhenMounted) await mounting;
    else await Promise.race([mounting, new Promise((resolve) => setTimeout(resolve, REVEAL_AFTER_MS))]);
    await whenPainted(root);
    if (this.#request === request) {
      for (const section of document.querySelectorAll("[data-screen]")) if (section !== root) section.hidden = true;
      root.classList.remove("preparing");
    }
    await mounting;
  }

  /** Finds or creates the <section> element of a screen. */
  #sectionOf(screen) {
    let section = document.querySelector(`[data-screen="${screen.name}"]`);
    if (!section) {
      section = document.createElement("section");
      section.dataset.screen = screen.name;
      section.className = `screen ${screen.className ?? "menu-screen"}`;
      section.hidden = true;
      document.body.append(section);
    }
    return section;
  }
}
