/**
 * Phone mode: touch devices play fullscreen and in landscape. It starts once the game folder is chosen, so the
 * folder screen keeps the orientation of the device. Fullscreen and the landscape lock (which only works in
 * fullscreen) are asked for at once and, where the browser wants a fresh gesture, on the next tap; after the
 * player leaves fullscreen the next tap asks again. Where the lock is not available (iOS Safari) and the device is held
 * upright, a full-screen "rotate" notice replaces the game view. Desktop browsers are not affected.
 */

/** Media query of devices whose main pointer is a finger. */
const TOUCH_QUERY = "(pointer: coarse)";
/** Media query of an upright (portrait) window. */
const PORTRAIT_QUERY = "(orientation: portrait)";
/** Message of the rotate notice (not a game text). */
const ROTATE_TEXT = "Rotate your device to landscape";
const TAP_TEXT = "Tap to play fullscreen";

/** Whether the main pointer is a finger (a phone or tablet). */
export function isTouchDevice() {
  return matchMedia(TOUCH_QUERY).matches;
}

/** Whether the window is taller than wide on a touch device, so the landscape notice replaces the game. */
export function needsRotation() {
  return isTouchDevice() && matchMedia(PORTRAIT_QUERY).matches;
}

/**
 * Enters fullscreen and locks the landscape orientation; every refusal (no gesture, unsupported browser) is
 * ignored because the notice and the next tap cover it.
 * @returns {Promise<void>} resolves when the attempt is over
 */
export async function enterLandscapeFullscreen() {
  const root = document.documentElement;
  try {
    if (!document.fullscreenElement && root.requestFullscreen) await root.requestFullscreen({ navigationUI: "hide" });
  } catch {
    // Fullscreen refused: the next tap tries again.
  }
  try {
    await screen.orientation?.lock?.("landscape");
  } catch {
    // The lock is unsupported or not allowed here; the rotate notice handles an upright device.
  }
}

/** Builds the notice drawn over everything while the device is upright. */
function createNotice() {
  const notice = document.createElement("div");
  notice.className = "rotate-notice";
  notice.setAttribute("role", "alert");
  const icon = document.createElement("div");
  icon.className = "rotate-icon";
  icon.setAttribute("aria-hidden", "true");
  const text = document.createElement("div");
  text.textContent = ROTATE_TEXT;
  const hint = document.createElement("div");
  hint.className = "rotate-hint";
  hint.textContent = TAP_TEXT;
  notice.append(icon, text, hint);
  return notice;
}

/** Starts phone mode on a touch device (called when the game folder is chosen); does nothing elsewhere. Safe to call more than once. */
export function installPhoneMode() {
  if (installPhoneMode.active || !isTouchDevice()) return;
  installPhoneMode.active = true;
  const notice = createNotice();
  document.body.append(notice);
  const update = () => document.documentElement.classList.toggle("needs-landscape", needsRotation());
  matchMedia(PORTRAIT_QUERY).addEventListener("change", update);
  addEventListener("resize", update);
  update();
  // The choice of the folder may still count as the gesture that fullscreen needs.
  void enterLandscapeFullscreen();

  // Every tap while the page is not fullscreen asks again (the first one, and the first one after leaving).
  const arm = () => {
    if (!document.fullscreenElement) void enterLandscapeFullscreen();
  };
  addEventListener("pointerup", arm, { capture: true });
  document.addEventListener("fullscreenchange", () => {
    if (document.fullscreenElement) void screen.orientation?.lock?.("landscape").catch(() => null);
    update();
  });
}
