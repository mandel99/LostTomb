/**
 * Ids and tables of the map editor (native EditorToolIds.h, the sidebar button table and the map size table).
 */

/** Sidebar actions of the editor (native EditorAction): the category of the selected tool. */
export const EditorAction = Object.freeze({
  Clear: 0, Trees: 1, Water: 2, EarthquakePoint: 3, Shrub: 4, Rock: 5, Meadow: 6, Elevation: 7, BrushSize: 8, AccessRamp: 9,
  Road: 10, RaiseLand: 11, LowerLand: 12, InvasionPoint: 13, EntryExit: 14, EntryPoint: 15, ExitPoint: 16, River: 17,
  RiverEntry: 18, RiverExit: 19, Natives: 20, NativeHut: 21, NativeMeeting: 22, NativeCrops: 23, FishingPoint: 24,
  HerdPoint: 25, Floodplain: 26, IrrigationDitch: 27, PredatorPoint: 28, Marsh: 29, Dune: 30, LandingPoint: 31,
  Predators: 32, MonumentRock: 33,
});

/** Construction type of the canal brush (native Irrigation); no menu row selects it. */
export const CANAL_BRUSH = 135;

/** Tiles that each brush size paints (native EditorPaintApplyLive). */
export const BRUSH_TILES = Object.freeze([1, 5, 13, 25, 41]);

/** Column and row offsets of the brush tiles from the pointer tile, nearest first (native brushOffsets). */
export const BRUSH_OFFSETS = Object.freeze([
  [0, 0], [0, -1], [1, 0], [0, 1], [-1, 0], [1, -1], [1, 1], [-1, 1], [-1, -1], [0, -2], [2, 0], [0, 2], [-2, 0],
  [0, -3], [1, -2], [2, -1], [3, 0], [2, 1], [1, 2], [0, 3], [-1, 2], [-2, 1], [-3, 0], [-2, -1], [-1, -2],
  [0, -4], [1, -3], [2, -2], [3, -1], [4, 0], [3, 1], [2, 2], [1, 3], [0, 4], [-1, 3], [-2, 2], [-3, 1], [-4, 0],
  [-3, -1], [-2, -2], [-1, -3],
]);

/** Map sizes of the New map list: tiles, grid index of the first tile and the columns skipped after each row. */
export const MAP_SIZES = Object.freeze([
  { width: 56, height: 56, gridStart: 19694, border: 172 }, { width: 84, height: 84, gridStart: 16488, border: 144 },
  { width: 112, height: 112, gridStart: 13282, border: 116 }, { width: 140, height: 140, gridStart: 10076, border: 88 },
  { width: 170, height: 170, gridStart: 6641, border: 58 }, { width: 226, height: 226, gridStart: 229, border: 2 },
].map(Object.freeze));

/** Text group of the map size names. */
export const MAP_SIZE_TEXTS = 33;
