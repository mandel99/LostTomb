/**
 * Buttons that go on acting while the left button is held (SquareButtonsHandleMouse for the arrow buttons of the
 * windows, and the hold trigger of ImageButtonsHandleMouse for the scroll arrows of the texts).
 *
 * A button marked with `data-hold` acts on the press itself, not on its release. While the button stays held the
 * button under the pointer is looked up every frame, as in the original, so a page that is drawn again under the
 * pointer goes on repeating.
 */

/** Kinds of held buttons, the values of `data-hold`. */
export const HoldKind = Object.freeze({ Square: "square", Image: "image" });

/** Milliseconds between two steps of a held arrow button. */
const REPEAT_MS = 30;
/** Frames an arrow button remembers its repeat count after the pointer left it. */
const COUNTDOWN_FRAMES = 3;
/** Steps before a held arrow button repeats, and the step from which it acts every time. */
const FIRST_REPEAT = 8;
const FULL_REPEAT = 48;
/** The steps of a held arrow button that act (infoRepeatSchedule). */
const REPEAT_SCHEDULE = Object.freeze([
  144, 145, 92, 0, 6, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1,
  0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0,
]);

/** Repeat state of the arrow buttons (the countdown and repeat fields of SquareButtonRecord), by button key. */
export class SquareRepeat {
  #records = new Map();
  #lastTick = -Infinity;

  /**
   * Advances one frame with the left button held.
   * @param {number} now clock in milliseconds
   * @param {string|null} key the button under the pointer, or null
   * @param {boolean} pressed whether the left button went down in this frame
   * @returns {boolean} whether the button acts in this frame
   */
  frame(now, key, pressed) {
    const tick = now - this.#lastTick >= REPEAT_MS;
    if (tick) this.#lastTick = now;
    for (const [id, record] of this.#records) {
      record.countdown -= 1;
      if (record.countdown <= 0) this.#records.delete(id);
    }
    if (key === null) return false;
    const record = this.#records.get(key) ?? { countdown: 0, repeat: 0 };
    this.#records.set(key, record);
    record.countdown = COUNTDOWN_FRAMES;
    if (pressed) {
      record.repeat = 0;
      return true;
    }
    if (!tick) return false;
    record.repeat += 1;
    if (record.repeat >= FULL_REPEAT) {
      record.repeat = FULL_REPEAT - 1;
      return true;
    }
    return record.repeat >= FIRST_REPEAT && REPEAT_SCHEDULE[record.repeat] !== 0;
  }
}

/** Whether the page listeners are installed. */
let installed = false;

/**
 * Installs the page listeners that press and repeat the marked buttons.
 * @returns {void}
 */
function install() {
  if (installed || typeof addEventListener !== "function") return;
  installed = true;
  let square = null;
  let pointer = null;

  /** The marked button at the pointer, or null. */
  const buttonAtPointer = () => document.elementFromPoint(pointer.x, pointer.y)?.closest?.("[data-hold]") ?? null;
  /** Runs one frame of the held press. */
  const step = (now, pressed) => {
    const button = buttonAtPointer();
    const isSquare = button?.dataset.hold === HoldKind.Square;
    const box = isSquare ? button.getBoundingClientRect() : null;
    const acts = square.frame(now, box ? `${Math.round(box.left)},${Math.round(box.top)}` : null, pressed);
    if (isSquare ? acts : button) button.click();
  };
  /** Repeats while the press is held. */
  const loop = () => {
    if (!pointer) return;
    step(performance.now(), false);
    requestAnimationFrame(loop);
  };
  /** Ends the held press. */
  const end = () => { pointer = null; };

  addEventListener("pointerdown", (event) => {
    if (event.button !== 0 || !event.isPrimary) return;
    const idle = pointer === null;
    pointer = { x: event.clientX, y: event.clientY };
    square = new SquareRepeat();
    step(performance.now(), true);
    if (idle) requestAnimationFrame(loop);
  });
  addEventListener("pointermove", (event) => {
    if (!pointer) return;
    if ((event.buttons & 1) === 0) return void end();
    pointer = { x: event.clientX, y: event.clientY };
  });
  for (const type of ["pointerup", "pointercancel", "blur"]) addEventListener(type, end);
  // The press has already acted: the click of its release does nothing. A key press clicks with no detail.
  addEventListener("click", (event) => {
    if (!event.isTrusted || event.detail === 0 || !event.target.closest?.("[data-hold]")) return;
    event.stopImmediatePropagation();
    event.preventDefault();
  }, { capture: true });
}

/**
 * Marks a button as one that acts on the press and repeats while it is held.
 * @param {HTMLElement} button the button with its click action
 * @param {string} [kind] HoldKind value
 * @returns {HTMLElement} the button
 */
export function holdable(button, kind = HoldKind.Square) {
  install();
  button.setAttribute("data-hold", kind);
  return button;
}
