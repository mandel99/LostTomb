/**
 * The one Web Audio output of the game, shared by the interface sounds and the movies. Phones only let a
 * page start sound from inside a touch or key handler, so the output is created and resumed right there,
 * on the first press, and stays running afterwards; a sound started later then plays at once.
 */

let output = null;

/** Returns the shared audio output, creating it (possibly still suspended) on first use. */
export function audioOutput() {
  output ??= new AudioContext({ latencyHint: "interactive" });
  return output;
}

/** Seconds between scheduling a sound and hearing it (device and Bluetooth latency). */
export function outputDelay() {
  const audio = audioOutput();
  return audio.outputLatency || audio.baseLatency || 0;
}

/** Resumes the output; called synchronously from user input so phones allow it. */
function unlock() {
  const audio = audioOutput();
  if (audio.state !== "running") audio.resume().catch(() => null);
}

/** Unlocks the audio output on every press and key, before any other handler of the page runs. */
export function installAudioUnlock() {
  for (const type of ["pointerdown", "pointerup", "touchend", "keydown"]) {
    addEventListener(type, unlock, { capture: true, passive: true });
  }
}
