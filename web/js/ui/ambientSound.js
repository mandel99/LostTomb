/**
 * Ambient sound host (native WindowsSimulationAmbient.c and the locust stream): the simulation asks for a track in
 * `state.locustSound` (track path, stream and loop, null when silent; locusts.js). The host plays that track on the
 * ambient channel while the request lasts, at the city sound volume, and stops it when the request ends or the city
 * sound is off. The native update leaves the city ambience alone while a locust, hailstorm or frog event runs.
 */
import { AmbientLoop } from "../assets/media.js";

/** Settings default: the city sound is on at full volume when the settings do not say otherwise. */
const DEFAULT_CITY_VOLUME = 100;

/**
 * Track requested by the simulation for the ambient channel.
 * @param {{locustSound?: {track: string}|null}} state city state
 * @returns {string|null} the track path, or null when no track is requested
 */
export function ambientTrackFor(state) {
  return state?.locustSound?.track ?? null;
}

/**
 * Volume of the ambient channel from the settings: the city sound volume from 0 to 100, as a fraction.
 * @param {{soundCityVolume?: number}} settings settings file values
 * @returns {number} volume from 0 to 1
 */
export function ambientVolume(settings) {
  return Math.min(1, Math.max(0, (settings?.soundCityVolume ?? DEFAULT_CITY_VOLUME) / 100));
}

/** Plays the ambient tracks that the simulation requests, one channel. */
export class AmbientSound {
  #loop;
  #track = null;

  /**
   * @param {object} gameFolder game folder that reads the sound files
   */
  constructor(gameFolder) {
    this.#loop = new AmbientLoop(gameFolder);
  }

  /**
   * Brings the ambient channel in line with the simulation request and the settings. Called after each city tick.
   * @param {object} state city state with locustSound
   * @param {{soundCityEnabled?: number, soundCityVolume?: number}} settings settings file values
   * @returns {void}
   */
  sync(state, settings) {
    const track = settings?.soundCityEnabled === 0 ? null : ambientTrackFor(state);
    if (track === this.#track) return;
    this.#track = track;
    if (!track) {
      this.#loop.stop();
      return;
    }
    this.#loop.volume = ambientVolume(settings);
    void this.#loop.play(track);
  }

  /**
   * Silences the channel.
   * @returns {void}
   */
  stop() {
    this.#track = null;
    this.#loop.stop();
  }
}
