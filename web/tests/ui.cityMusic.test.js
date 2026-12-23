// Tests for the city music (js/ui/cityMusic.js): the tunes of the mission, the wait between them and the battle track.
import { test } from "node:test";
import assert from "node:assert/strict";
import { BATTLE_TRACK, CityMusic, MusicPhase, musicOfMission } from "../js/ui/cityMusic.js";

/** Music channel that records what it plays. */
const channel = () => ({
  volume: 1, playing: false, played: [], loops: [],
  play(path, { loop }) { this.played.push(path); this.loops.push(loop); this.playing = true; },
  stop() { this.playing = false; },
});
const tune = (file, minPopulation, maxPopulation, extra = {}) => ({
  file, tuneKind: "M", missionId: 2, postTuneDelay: 20, minPopulation, maxPopulation, ambientAfter: false, ...extra,
});
const table = [
  tune("other.mp3", 0, 100000, { missionId: 1 }),
  tune("small.mp3", 0, 299, { ambientAfter: true }),
  tune("small2.mp3", 0, 299),
  tune("large.mp3", 300, 100000),
  tune("birds.mp3", 0, 100000, { tuneKind: "A" }),
  tune("wind.mp3", 0, 100000, { tuneKind: "A" }),
];
const settings = { soundMusicEnabled: 1, soundMusicVolume: 80 };

/** Runs one frame with a silent channel, as after a tune ended. */
function frame(music, player, options = {}) {
  music.frame({ player, city: { population: 100, enemiesInCity: 0, boatsOut: 0, ...options.city }, settings: options.settings ?? settings,
    random: () => 20000, now: options.now ?? 0, cityWindow: options.cityWindow ?? true });
}

test("a mission has its own tunes and ambient tunes", () => {
  const { tunes, ambient } = musicOfMission(table, 2);
  assert.deepEqual(tunes.map(({ file }) => file), ["small.mp3", "small2.mp3", "large.mp3"]);
  assert.deepEqual(ambient.map(({ file }) => file), ["birds.mp3", "wind.mp3"]);
});

test("a tune plays once, then an ambient tune, then the delay, then the next tune", () => {
  const music = new CityMusic(table, 2);
  const player = channel();
  frame(music, player);
  assert.deepEqual(player.played, ["audio/music/small.mp3"]);
  assert.deepEqual(player.loops, [false]);
  assert.equal(player.volume, 0.8);
  frame(music, player);
  assert.equal(player.played.length, 1, "nothing changes while the tune plays");
  player.playing = false;
  frame(music, player);
  assert.equal(player.played.at(-1), "audio/music/wind.mp3");
  player.playing = false;
  frame(music, player, { now: 1000 });
  assert.equal(music.phase, MusicPhase.wait);
  frame(music, player, { now: 21000 });
  assert.equal(music.phase, MusicPhase.wait, "the delay has to pass completely");
  frame(music, player, { now: 21001 });
  frame(music, player, { now: 21002 });
  assert.equal(player.played.at(-1), "audio/music/small2.mp3");
});

test("a grown city moves to the tunes of its population", () => {
  const music = new CityMusic(table, 2);
  music.selectRange(500, false);
  assert.deepEqual([music.firstTrack, music.lastTrack, music.currentTrack], [2, 2, 2]);
  assert.equal(music.phase, MusicPhase.ambient);
});

test("music waits for the city window and the music switch", () => {
  const music = new CityMusic(table, 2);
  const player = channel();
  frame(music, player, { cityWindow: false });
  frame(music, player, { settings: { ...settings, soundMusicEnabled: 0 } });
  assert.deepEqual(player.played, []);
});

test("a large attack loops the battle track, which fades out afterwards", () => {
  const music = new CityMusic(table, 2);
  const player = channel();
  frame(music, player, { city: { enemiesInCity: 16 } });
  frame(music, player, { city: { boatsOut: 5 } });
  assert.deepEqual(player.played, [BATTLE_TRACK]);
  assert.deepEqual(player.loops, [true]);
  frame(music, player);
  assert.equal(player.volume, 0.75);
  for (let step = 0; step < 15; step += 1) frame(music, player);
  assert.equal(player.volume, 0);
  assert.equal(player.playing, true);
  frame(music, player);
  assert.equal(player.playing, false);
  frame(music, player);
  assert.equal(player.played.at(-1), "audio/music/small.mp3");
});
