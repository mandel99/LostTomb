/**
 * Reader for music.txt: the music and ambient tracks with their mission, delay and population ranges.
 */
import { decodeText } from "./binaryReader.js";

/** Marker line that flags the end of the previous track as followed by ambient sound. */
const AMBIENT_MARKER = "AMBIENT";

/** Second token of an ambient tune; any other one is music. */
export const AMBIENT_TUNE = "A";

/** Converts the numeric tokens of a track line, keeping the previous value for any missing token. */
function mergeNumbers(previous, tokens) {
  return previous.map((value, index) => {
    const token = tokens[index];
    return token !== undefined && /^-?\d+$/.test(token) ? Number(token) : value;
  });
}

/**
 * Parses music.txt. Each track keeps the last-used values for mission, delay and population,
 * as the game does; an AMBIENT line marks the last music track of the current mission with `ambientAfter`.
 */
export function parseMusic(buf) {
  const tracks = [];
  let defaults = [0, 0, 1, 100];
  /** Last music track of each mission: the ambient marker belongs to the mission of the line before it. */
  const lastTune = new Map();
  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line === "" || line.startsWith(";")) continue;
    const tokens = line.split(/[\s,]+/).filter(Boolean);
    if (tokens.length === 0) continue;
    if (tokens[0] === AMBIENT_MARKER) {
      const tune = lastTune.get(defaults[0]);
      if (tune) tune.ambientAfter = true;
      continue;
    }
    const [missionId, postTuneDelay, minPopulation, maxPopulation] = defaults = mergeNumbers(defaults, tokens.slice(2));
    const track = {
      file: tokens[0],
      tuneKind: tokens[1] ?? null,
      missionId,
      postTuneDelay,
      minPopulation,
      maxPopulation,
      ambientAfter: false,
    };
    tracks.push(track);
    if (track.tuneKind !== AMBIENT_TUNE) lastTune.set(missionId, track);
  }
  return tracks;
}
