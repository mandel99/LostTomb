/**
 * Terrain bits and masks that the map editor tools read and write (native map/TerrainFlags.h).
 */
export const Terrain = Object.freeze({
  Tree: 1, Rock: 2, Water: 4, Building: 8, Shrub: 16, Garden: 32, Road: 64, Groundwater: 128, Canal: 256, Elevation: 512,
  AccessRamp: 1024, Meadow: 2048, Floodplain: 65536, Marshland: 262144, OutsideMap: 524288, OreRock: 1048576,
  SecondOreRock: 2097152, Dune: 33554432, DeepWater: 67108864, MonumentRock: 536870912, MonumentFloor: 1073741824,
});

/** Every rock bit and the bits of each rock brush. */
export const ANY_ROCK = Terrain.Rock | Terrain.OreRock | Terrain.SecondOreRock | Terrain.MonumentRock;
export const ORE_ROCK = Terrain.Rock | Terrain.OreRock;
export const SECOND_ORE_ROCK = Terrain.Rock | Terrain.SecondOreRock;
export const THIRD_ORE_ROCK = Terrain.Rock | Terrain.OreRock | Terrain.SecondOreRock;
export const MONUMENT_ROCK = Terrain.Rock | Terrain.MonumentRock;
/** Bits of the ground kinds that one brush replaces with another (native TerrainMaskSurfaceKinds). */
export const SURFACE_KINDS = 1714751871;
/** Bits kept when the ground kind changes. */
export const KEPT = ~SURFACE_KINDS;
/** Bits that make a tile not clear for a point (native TerrainMaskNotClear): every bit but groundwater, meadow, well
 * access, floodplain, irrigation and a monument site. */
export const NOT_CLEAR = 4009678719;
/** Bits that stop the floodplain (native TerrainMaskFloodplainObstacle). */
export const FLOODPLAIN_OBSTACLE = 573839923;
/** Elevated land. */
export const ELEVATED = Terrain.Elevation | Terrain.AccessRamp;
