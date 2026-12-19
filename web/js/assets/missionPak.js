/**
 * Campaign mission packages (mission1.pak .. mission5.pak).
 * A package starts with an offset table indexed by mission id; each entry points at a save-format
 * stream (the same chunk layout as a .sav file) holding that mission's state.
 */
import { parseSaveGame } from "./saveFile.js";

/** Bytes of one offset-table entry (a little-endian signed 32-bit offset). */
const OFFSET_BYTES = 4;

/** Offset value meaning no mission is stored under that id. */
const NO_MISSION_OFFSET = 0;

/**
 * Reads a mission package: lists the missions it stores and returns their bytes on request.
 * `getScenario(index)` returns the mission's bytes as an ArrayBuffer (save-format, parse with parseSaveGame), or null.
 */
export function parseMissionPak(arrayBuffer) {
  const view = new DataView(arrayBuffer);
  const tableEnd = arrayBuffer.byteLength >= OFFSET_BYTES ? view.getInt32(0, true) : 0;
  const tableCount = tableEnd > 0 ? Math.floor(tableEnd / OFFSET_BYTES) : 0;
  const offsets = new Map();
  for (let index = 0; index < tableCount; index += 1) {
    const offset = view.getInt32(index * OFFSET_BYTES, true);
    if (offset > NO_MISSION_OFFSET && offset < arrayBuffer.byteLength) offsets.set(index, offset);
  }
  const missions = [...offsets].map(([index, offset]) => ({ index, offset }));

  /** Returns the bytes of one mission: from its offset through the end of its save-format stream. */
  const getScenario = (index) => {
    const offset = offsets.get(index);
    if (offset === undefined) return null;
    const rest = arrayBuffer.slice(offset);
    const { consumedBytes } = parseSaveGame(rest);
    return rest.slice(0, consumedBytes);
  };

  return { missionCount: missions.length, missions, getScenario };
}
