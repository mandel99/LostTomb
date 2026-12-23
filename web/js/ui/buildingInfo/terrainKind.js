/**
 * Terrain kind of a clicked tile (TerrainKind in BuildingInfoLive.c): which terrain description the info window
 * shows for a tile that holds no building, from the tile's terrain bits, its footprint bits and its bridge image.
 */

/** Terrain bits (TerrainFlags.h). */
const Flag = Object.freeze({
  Tree: 1, Rock: 2, Water: 4, Building: 8, Shrub: 16, Garden: 32, Road: 64, Canal: 256, Meadow: 2048, Rubble: 4096,
  Wall: 16384, Floodplain: 65536, Marshland: 262144, OreRock: 1048576, SecondOreRock: 2097152, BrickWall: 4194304,
  StoneWall: 8388608, Dune: 33554432, MonumentRock: 536870912,
});
/** Combined masks of the native tests. */
const Mask = Object.freeze({
  OreRock: Flag.Rock | Flag.OreRock,
  MonumentRock: Flag.Rock | Flag.MonumentRock,
  AnyRock: Flag.Rock | Flag.OreRock | Flag.SecondOreRock | Flag.MonumentRock,
  BrickWall: Flag.Wall | Flag.BrickWall,
  StoneWall: Flag.Wall | Flag.StoneWall,
  AnyWall: Flag.Wall | Flag.BrickWall | Flag.StoneWall,
});
/** Footprint bit that marks a tile of a cleared terrain (the native bitfield test 128). */
const FOOTPRINT_CLEARED = 128;

/** Terrain info kinds (TerrainInfoKind of BuildingInfoLive.h); the window texts are the kind plus an entry offset. */
export const TerrainInfo = Object.freeze({
  Nothing: 0, Woodland: 1, Rocks: 2, Water: 3, Trees: 4, Earthquake: 5, Road: 6, IrrigationDitch: 7, Rubble: 8,
  MudWall: 9, EmptyLand: 10, Bridge: 11, Gardens: 12, Plaza: 13, ToCapital: 14, ToKingdom: 15, OreRock: 16,
  NormalRock: 17, SpecialRock: 18, FloodPlain: 19, SubmergedFloodPlain: 20, Marshland: 21, SandDunes: 22,
  BrickWall: 23, Wall: 24, Meadow: 25, Cliffs: 26,
});
/** Result for a tile that keeps the previous kind (native -1): no window is opened for it. */
export const TERRAIN_KEEP = -1;
/** Result for a tile whose building is shown (native -2). */
export const TERRAIN_BUILDING = -2;

/**
 * Terrain kind of a tile.
 * @param {{terrain: ArrayLike<number>, buildingIds: ArrayLike<number>, footprints: ArrayLike<number>, tileDirection: ArrayLike<number>}} grids city grids
 * @param {number} index grid index of the tile
 * @param {{entryTile?: number, exitTile?: number, lighthouse?: boolean, buildingId?: number}} [flags] grid indices of the kingdom entry
 *   and exit flags, whether the tile carries a lighthouse, and the building shown for the tile (the grid entry by default)
 * @returns {number} a TerrainInfo kind, TERRAIN_KEEP or TERRAIN_BUILDING
 */
export function terrainKindOf(grids, index, flags = {}) {
  const terrain = grids.terrain[index];
  const empty = (grids.buildingIds[index] ?? 0) === 0;
  if (empty && grids.tileDirection[index] !== 0) return (terrain & Flag.Water) ? TerrainInfo.Bridge : TerrainInfo.EmptyLand;
  if (grids.footprints[index] & FOOTPRINT_CLEARED) {
    if (terrain & Flag.Dune) return TerrainInfo.SandDunes;
    if (terrain & Flag.Rock) return TerrainInfo.Earthquake;
    if (terrain & Flag.Road) return TerrainInfo.Plaza;
    return TERRAIN_KEEP;
  }
  if (terrain & Flag.Tree) return TerrainInfo.Woodland;
  if ((terrain & Flag.Rock) && !flags.lighthouse) {
    if (index === flags.entryTile) return TerrainInfo.ToCapital;
    if (index === flags.exitTile) return TerrainInfo.ToKingdom;
    const rocks = terrain & Mask.AnyRock;
    if (rocks === Mask.OreRock) return TerrainInfo.OreRock;
    if (rocks === Flag.Rock) return TerrainInfo.NormalRock;
    if (rocks === Mask.MonumentRock) return TerrainInfo.Cliffs;
    return TerrainInfo.Rocks;
  }
  const walls = terrain & Mask.AnyWall;
  const building = (terrain & Flag.Building) !== 0;
  if ((terrain & Flag.Water) && !(terrain & (Flag.Building | Flag.Floodplain))) return TerrainInfo.Water;
  if (terrain & Flag.Shrub) return TerrainInfo.Trees;
  if (terrain & Flag.Garden) return TerrainInfo.Gardens;
  if ((terrain & Flag.Road) && !building) return TerrainInfo.Road;
  if (terrain & Flag.Canal) return TerrainInfo.IrrigationDitch;
  if (terrain & Flag.Rubble) return TerrainInfo.Rubble;
  if (terrain & Flag.Marshland) return TerrainInfo.Marshland;
  if (terrain & Flag.Dune) return TerrainInfo.SandDunes;
  if (walls === Flag.Wall) return TerrainInfo.MudWall;
  if (walls === Mask.BrickWall) return TerrainInfo.BrickWall;
  if (walls === Mask.StoneWall) return TerrainInfo.Wall;
  if ((terrain & (Flag.Water | Flag.Floodplain)) === Flag.Floodplain && !building) return TerrainInfo.FloodPlain;
  if ((terrain & Flag.Meadow) && !building) return TerrainInfo.Meadow;
  if ((terrain & Flag.Floodplain) && !building) return TerrainInfo.SubmergedFloodPlain;
  return (flags.buildingId ?? grids.buildingIds[index] ?? 0) === 0 ? TerrainInfo.EmptyLand : TERRAIN_BUILDING;
}
