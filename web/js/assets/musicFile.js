/**
 * Reader for music.txt: the music and ambient tracks with their mission, delay and population ranges.
 */
import { decodeText } from "./binaryReader.js";

/** Marker line that flags the end of the previous track as followed by ambient sound. */
const AMBIENT_MARKER = "AMBIENT";

/** Converts the numeric tokens of a track line, keeping the previous value for any missing token. */
function mergeNumbers(previous, tokens) {
  return previous.map((value, index) => {
    const token = tokens[index];
    return token !== undefined && /^-?\d+$/.test(token) ? Number(token) : value;
  });
}

/**
 * Parses music.txt. Each track keeps the last-used values for mission, delay and population,
 * as the game does; an AMBIENT line marks the previous track with `ambientAfter`.
 */
export function parseMusic(buf) {
  const tracks = [];
  let defaults = [0, 0, 1, 100];
  for (const rawLine of decodeText(buf).split(/\r?\n/)) {
    const line = rawLine.trim();
    if (line === "" || line.startsWith(";")) continue;
    const tokens = line.split(/\s+/);
    if (tokens[0] === AMBIENT_MARKER) {
      if (tracks.length > 0) tracks[tracks.length - 1].ambientAfter = true;
      continue;
    }
    const [missionId, postTuneDelay, minPopulation, maxPopulation] = defaults = mergeNumbers(defaults, tokens.slice(2));
    tracks.push({
      file: tokens[0],
      tuneKind: tokens[1] ?? null,
      missionId,
      postTuneDelay,
      minPopulation,
      maxPopulation,
      ambientAfter: false,
    });
  }
  return tracks;
}
