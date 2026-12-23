/**
 * Automatic save of the running mission after a simulation tick (native AutosaveDispatch): the first tick of a mission
 * writes a save, and January and July write another one while the autosave setting is off its blocking value.
 *
 * Original owner: game/runtime/AutosaveDispatch.c, called by MissionAutosave of game/platform/WindowsMissionRuntime.c.
 */
import { RunKind } from "./missionEnd.js";

/** Values of the save word of the player record: a new mission, already saved, and due again (set by the day tick). */
export const SaveWord = Object.freeze({ newMission: 0, saved: 1, due: 2 });

const REPLAY_FILE = "autosave_replay.sav";
const HISTORY_FILE = "autosave_history.sav";
const MISSION_FILE = "autosave.sav";

/**
 * File the mission has to be saved to now, and marks the save as done.
 * @param {{cityStateWord?: number}} city the player record
 * @param {{kind: number, autosave: number, playerName: string}} run kind of the run (RunKind), the autosave setting (nonzero
 *   blocks the saves of January and July) and the family name
 * @returns {?{path: string, family: boolean}} the save path and whether the family record keeps it, or null when none is due
 */
export function dueMissionSave(city, { kind, autosave, playerName }) {
  const word = city.cityStateWord ?? SaveWord.newMission;
  if (word === SaveWord.saved || (word === SaveWord.due && autosave !== 0)) return null;
  const family = kind === RunKind.family;
  let file = MISSION_FILE;
  if (family) file = word === SaveWord.newMission ? REPLAY_FILE : HISTORY_FILE;
  city.cityStateWord = SaveWord.saved;
  return { path: `Save/${playerName}/${file}`, family };
}
