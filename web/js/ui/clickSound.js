/**
 * The click sound of the interface. The original plays interface effect 0 (audio\wavs\button.wav) on
 * every press of the left mouse button, in any window, when sound effects are on, at the effects volume
 * (MouseUpdate and SoundEffectRequest in game/runtime). A touch counts as a left press.
 */
import { SoundEffects } from "../assets/media.js";

/** Interface effect 0 (SoundEffectInitialization.c). */
const BUTTON_SOUND = "audio/wavs/button.wav";

/** Left mouse button number of pointer events. */
const LEFT_BUTTON = 0;

/** Starts playing the click sound on every left press of the page. */
export function installClickSound(context) {
  if (context.effects) return;
  context.effects = new SoundEffects(context.gameFolder);
  void context.effects.prepare(BUTTON_SOUND);
  addEventListener("pointerdown", (event) => {
    if (event.button !== LEFT_BUTTON) return;
    const { soundEffectsEnabled = 1, soundEffectsVolume = 100 } = context.settings ?? {};
    if (!soundEffectsEnabled) return;
    void context.effects.play(BUTTON_SOUND, soundEffectsVolume / 100);
  }, { capture: true });
}
