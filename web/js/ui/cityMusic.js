/**
 * Music of the running city: the tunes of music.txt that fit the mission and the population, the ambient tunes between
 * them, and the battle track while the city is under attack.
 *
 * Original owners: game/runtime/MusicManager.c (MusicManagerAddTrack, MusicManagerUpdate), game/runtime/MusicPopulation.c
 * (MusicManagerSelectPopulationRange) and MissionMusicFrame in game/platform/WindowsMissionRuntime.c.
 */
import { AMBIENT_TUNE } from "../assets/musicFile.js";

/** Folder of the tunes of music.txt, and the track of an attack. */
const MUSIC_FOLDER = "audio/music/";
export const BATTLE_TRACK = `${MUSIC_FOLDER}battle.mp3`;
/** Most music tracks and ambient tunes of one mission. */
const MUSIC_TRACK_LIMIT = 50;
const AMBIENT_TUNE_LIMIT = 10;
/** The city is at peace up to this many enemies in it and boats out. */
const PEACE_ENEMIES = 15;
const PEACE_BOATS = 4;
/** Volume lost per frame while the battle track fades out, as a share of the full volume. */
const FADE_STEP = 0.05;
/** The C runtime random numbers run from 0 up to this value (excluded). */
const RANDOM_RANGE = 32768;
const MILLISECONDS_PER_SECOND = 1000;

/** Steps of the music manager (native MusicManager.phase). */
export const MusicPhase = Object.freeze({ tune: 0, ambient: 1, startWait: 2, wait: 3 });

/**
 * Music tracks and ambient tunes of one mission (MusicManagerAddTrack).
 * @param {Object[]} table tracks of music.txt (parseMusic)
 * @param {number} missionId mission of the settings
 * @returns {{tunes: Object[], ambient: Object[]}} the tracks in file order
 */
export function musicOfMission(table, missionId) {
  const own = (table ?? []).filter((track) => track.missionId === missionId);
  return {
    tunes: own.filter((track) => track.tuneKind !== AMBIENT_TUNE).slice(0, MUSIC_TRACK_LIMIT),
    ambient: own.filter((track) => track.tuneKind === AMBIENT_TUNE).slice(0, AMBIENT_TUNE_LIMIT),
  };
}

/** The music manager of the game: one for all cities, so its tune and its wait carry over to the next one. */
export class CityMusic {
  /**
   * Selects the first tunes for an empty city (native MusicManagerSelectPopulationRange with force).
   * @param {Object[]} table tracks of music.txt (parseMusic)
   * @param {number} missionId mission of the settings
   */
  constructor(table, missionId) {
    this.table = table;
    this.missionId = missionId;
    this.music = musicOfMission(table, missionId);
    this.phase = MusicPhase.tune;
    this.waiting = false;
    this.currentTrack = 0;
    this.firstTrack = 0;
    this.lastTrack = 0;
    this.previousTrack = 0;
    this.waitStart = 0;
    this.delay = 0;
    this.battleActive = false;
    this.fading = false;
    this.selectRange(0, true);
  }

  /**
   * Takes the tracks of a mission.
   * @param {number} missionId mission of the settings
   * @returns {void}
   */
  setMission(missionId) {
    if (missionId === this.missionId) return;
    this.missionId = missionId;
    this.music = musicOfMission(this.table, missionId);
  }

  /**
   * Selects the tunes that fit the population when the current one does not (MusicManagerSelectPopulationRange). A new range
   * starts with an ambient tune unless the manager was waiting.
   * @param {number} population population of the city
   * @param {boolean} force selects the range anew in any case
   * @returns {void}
   */
  selectRange(population, force) {
    const { tunes } = this.music;
    // A slot past the last track is empty in the native table: its range is 0 to 0.
    const { minPopulation = 0, maxPopulation = 0 } = tunes[this.currentTrack] ?? {};
    if (maxPopulation < population || population < minPopulation || force) {
      let first = 0;
      while (first < tunes.length && !(tunes[first].minPopulation <= population && population <= tunes[first].maxPopulation)) first += 1;
      let last = first;
      while (last < tunes.length && tunes[last].minPopulation <= population) last += 1;
      this.firstTrack = first;
      this.lastTrack = last - 1;
    }
    if (this.currentTrack < this.firstTrack || this.currentTrack > this.lastTrack) this.currentTrack = this.firstTrack;
    if (this.firstTrack !== this.previousTrack) {
      this.previousTrack = this.firstTrack;
      if (!this.waiting) this.phase = MusicPhase.ambient;
    }
  }

  /**
   * Runs one step of the music manager while the music channel is silent (MusicManagerUpdate).
   * @param {{player: Object, population: number, volume: number, random: function(): number, now: number}} frame the music channel, the
   *   population, the volume from 0 to 1, the C runtime random numbers and the time in milliseconds
   * @returns {void}
   */
  update({ player, population, volume, random, now }) {
    const { tunes, ambient } = this.music;
    if (this.phase === MusicPhase.tune) this.selectRange(population, false);
    player.volume = volume;
    switch (this.phase) {
      case MusicPhase.tune: {
        if (tunes.length === 0) break;
        // The native plays an empty name for a slot past the last track: silence, no delay and no ambient tune after it.
        const tune = tunes[this.currentTrack];
        if (tune) void player.play(MUSIC_FOLDER + tune.file, { loop: false });
        this.delay = (tune?.postTuneDelay ?? 0) * MILLISECONDS_PER_SECOND;
        this.waiting = false;
        this.currentTrack += 1;
        this.phase = tune?.ambientAfter ? MusicPhase.ambient : MusicPhase.startWait;
        break;
      }
      case MusicPhase.ambient:
        if (ambient.length > 0) {
          const pick = Math.trunc((random() * ambient.length) / RANDOM_RANGE);
          void player.play(MUSIC_FOLDER + ambient[pick].file, { loop: false });
        }
        this.phase = MusicPhase.startWait;
        break;
      case MusicPhase.startWait:
        this.phase = MusicPhase.wait;
        this.waitStart = now;
        break;
      default:
        if (this.waitStart + this.delay < now) {
          if (this.currentTrack > this.lastTrack) this.currentTrack = this.firstTrack;
          this.phase = MusicPhase.tune;
          this.waiting = true;
        }
    }
  }

  /**
   * Runs the music of one frame (MissionMusicFrame): the battle track starts with a large attack and fades out after it; at
   * peace the city window runs the music manager whenever the channel is silent.
   * @param {{player: Object, city: Object, settings: Object, random: function(): number, now: number, cityWindow: boolean}} frame the
   *   music channel, the player record, the settings, the C runtime random numbers, the time in milliseconds and whether the
   *   city window is in front
   * @returns {void}
   */
  frame({ player, city, settings, random, now, cityWindow }) {
    if (!player) return;
    const enabled = (settings?.soundMusicEnabled ?? 1) !== 0;
    const volume = (settings?.soundMusicVolume ?? 100) / 100;
    if ((city.enemiesInCity ?? 0) <= PEACE_ENEMIES && (city.boatsOut ?? 0) <= PEACE_BOATS) {
      if (this.battleActive) {
        this.fading = true;
        this.battleActive = false;
      }
      if (!player.playing && cityWindow && enabled) this.update({ player, population: city.population ?? 0, volume, random, now });
    } else if (!this.battleActive && enabled) {
      player.volume = volume;
      void player.play(BATTLE_TRACK, { loop: true });
      this.battleActive = true;
    }
    if (this.fading) this.fade(player);
  }

  /**
   * One step of the music fade (SoundStreamFadeDown): five hundredths quieter, and below silence the track ends.
   * @param {Object} player the music channel
   * @returns {void}
   */
  fade(player) {
    if (player.playing) {
      const level = Math.round((player.volume - FADE_STEP) * 100) / 100;
      if (level >= 0) {
        player.volume = level;
        return;
      }
      player.stop();
    }
    this.fading = false;
  }
}
