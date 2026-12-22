/**
 * Empire culture table (native empireCultureTable in scenario/MissionSceneProgram.c): for each empire city name
 * (nameId, 66 entries) two values. Column 1 is the luxury goods name the city's culture asks for: the resource
 * id is the text entry of resource names (group 23), the luxury slot of a city is the name less 38 (LuxuryGoods.c,
 * BuildingInfoContentLive.c InfoHouseTradeGoods). Column 0 is the image offset of a foreign city in its city group
 * (EmpireObjectCityImage).
 */

/** Culture rows as [imageOffset, luxuryName] pairs, indexed by the city name id. */
export const EMPIRE_CULTURE_TABLE = Object.freeze([
  [11, 38], [11, 38], [14, 40], [9, 38], [11, 38], [11, 38],
  [9, 38], [15, 42], [11, 38], [14, 44], [11, 38], [14, 46],
  [1, 48], [14, 50], [16, 46], [9, 38], [11, 38], [11, 38],
  [9, 44], [11, 38], [11, 38], [16, 46], [11, 38], [9, 44],
  [14, 42], [11, 38], [0, 48], [5, 40], [11, 38], [11, 38],
  [11, 38], [4, 40], [11, 38], [11, 38], [11, 38], [11, 38],
  [2, 46], [12, 42], [11, 38], [11, 38], [11, 38], [11, 38],
  [3, 38], [14, 44], [11, 46], [9, 42], [11, 52], [11, 38],
  [11, 52], [9, 38], [10, 46], [11, 38], [11, 52], [11, 40],
  [15, 46], [11, 38], [9, 38], [4, 48], [4, 40], [11, 38],
  [11, 38], [14, 44], [11, 38], [11, 38], [4, 40], [4, 40],
]);

/** Number of the first luxury name (native luxury slot base, InfoHouseTradeGoods subtracts it). */
export const LUXURY_NAME_BASE = 38;

/**
 * Luxury slot of a city: its culture's luxury name less the base (0 to 15).
 * @param {number} nameId city name id (0 to 65)
 * @returns {number} the slot in the luxury counters, or -1 when the name id is outside the table
 */
export function luxurySlotOfName(nameId) {
  const row = EMPIRE_CULTURE_TABLE[nameId];
  return row ? row[1] - LUXURY_NAME_BASE : -1;
}
