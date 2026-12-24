/**
 * Texts of the small goods panels (game/ui/TooltipGoods.c): the luxury kinds the trade advisor lists and the goods a
 * map flag walker carries.
 */

import { MAP_FLAG_TYPE } from "../../sim/walkerTypes/mapFlags.js";

/** Text groups: resource names (luxury kinds) and the walker goods names (group 49 holds grain alone). */
const LUXURY_TEXT_GROUP = 23;
const LUXURY_TEXT_FIRST = 39;
export const WALKER_TEXT_GROUP = 48;
export const WALKER_GRAIN_TEXT_GROUP = 49;
/** Resource ids that have their own walker text entry (ResourceIds.h). */
const Resource = Object.freeze({
  Grain: 1, Meat: 2, Lettuce: 3, Bricks: 12, Pottery: 13, Barley: 14, Limestone: 25, Granite: 26, Copper: 29,
  Sandstone: 30, Lamps: 34,
});
/** Offsets that turn the resource id into the text entry in each id range. */
const Offset = Object.freeze({ Barley: 9, Granite: 13, Sandstone: 26, Low: -40, High: -10 });
/** Ids below this limit use the low offset; the compare is signed (native: id less 50 below 8). */
const LOW_LIMIT = 58;

/**
 * Text of the luxury panel: the names of the kinds that have a city, separated by commas.
 * @param {number[]} counts cities per luxury kind (sixteen)
 * @param {(group: number, entry: number) => string} text text lookup
 * @returns {string} the panel text
 */
export function luxuryPanelText(counts, text) {
  const names = [];
  counts.forEach((count, kind) => {
    if (count !== 0) names.push(text(LUXURY_TEXT_GROUP, kind + LUXURY_TEXT_FIRST));
  });
  return names.join(",");
}

/**
 * First map flag on a tile (the walk along the tile's walkers in TooltipHandleHoverLive and TooltipDrawWalkerGoods).
 * @param {Object[]} walkers walker records
 * @param {number} first id of the first walker on the tile, 0 for none
 * @returns {Object|null} the flag's walker record, or null
 */
export function mapFlagOnTile(walkers, first) {
  let id = first;
  while (id !== 0 && walkers[id] && walkers[id].type !== MAP_FLAG_TYPE) id = walkers[id].nextWalkerIdOnSameTile ?? 0;
  return id === 0 ? null : walkers[id] ?? null;
}

/**
 * Text group and entry of the goods a map flag walker carries (WalkerGoodsText).
 * @param {number} goods resource id of the walker
 * @returns {{group: number, entry: number}} the text of the goods
 */
export function walkerGoodsEntry(goods) {
  if (goods === Resource.Grain) return { group: WALKER_GRAIN_TEXT_GROUP, entry: 3 };
  const group = WALKER_TEXT_GROUP;
  if (goods === Resource.Meat) return { group, entry: 5 };
  if (goods === Resource.Lettuce) return { group, entry: 6 };
  if (goods === Resource.Bricks) return { group, entry: 18 };
  if (goods === Resource.Pottery) return { group, entry: 19 };
  if (goods >= Resource.Barley && goods <= Resource.Limestone) return { group, entry: goods + Offset.Barley };
  if (goods >= Resource.Granite && goods <= Resource.Copper) return { group, entry: goods + Offset.Granite };
  if (goods >= Resource.Sandstone && goods <= Resource.Lamps) return { group, entry: goods + Offset.Sandstone };
  return { group, entry: goods + (goods < LOW_LIMIT ? Offset.Low : Offset.High) };
}
