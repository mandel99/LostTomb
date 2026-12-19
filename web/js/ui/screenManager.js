/**
 * Switches between HTML screens (<section data-screen="...">).
 * A screen module exports `{ name, mount(root, context), unmount?() }`.
 */
export class ScreenManager {
  #screens = new Map();
  #current = null;
  #context;

  /** `context` is passed to every screen (game folder, state, event bus...). */
  constructor(context) {
    this.#context = context;
  }

  /** Registers a screen module under its name. */
  register(screen) {
    this.#screens.set(screen.name, screen);
  }

  /** Hides the current screen and shows the named one. */
  show(name) {
    const next = this.#screens.get(name);
    if (!next) throw new Error(`Unknown screen: ${name}`);
    if (this.#current) {
      this.#current.unmount?.();
      this.#sectionOf(this.#current.name).hidden = true;
    }
    const root = this.#sectionOf(name);
    root.hidden = false;
    next.mount(root, this.#context);
    this.#current = next;
  }

  /** Finds the <section> element of a screen. */
  #sectionOf(name) {
    return document.querySelector(`[data-screen="${name}"]`);
  }
}
