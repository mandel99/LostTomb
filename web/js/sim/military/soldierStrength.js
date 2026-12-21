/**
 * Soldier strength map (UpdateSoldierStrength and AddSoldierStrength, game/military/EnemyQueries.c): one byte per map
 * tile that the enemy companies read to pick their targets. Every legion in use adds one point to a square around its
 * position for each ring of three soldiers, from a radius of 7 down by one per ring; a tile that holds a walker of the
 * archer, infantry or charioteer types gets the protection bonus on top.
 * The grid is state.soldierStrength (a byte per cell of the 228 by 228 grid, rebuilt from zero each update); the update
 * runs from stepSoldierStrengthTicks through state.soldierHooks.updateSoldierStrength.
 */
import { MAP_SIDE } from "../../render/cityGeometry.js";
import { ensureTileChain } from "../tileChain.js";

/** Size of the strength grid in bytes (StrengthSize). */
const STRENGTH_SIZE = MAP_SIDE * MAP_SIDE;
/** Legion formations scanned (MaximumLegions), rings of soldiers, the largest radius, soldiers per ring, the bonus. */
const MAXIMUM_LEGIONS = 6;
const STRENGTH_RINGS = 6;
const MAXIMUM_STRENGTH_RADIUS = 7;
const SOLDIERS_PER_RING = 3;
const PROTECTION_BONUS = 2;
/** Walker types of the protected soldiers (Archer to Charioteer, WalkerTypeIds.h). */
const FIRST_PROTECTED_TYPE = 11;
const LAST_PROTECTED_TYPE = 13;
/** Formation state of a formation in use. */
const FORMATION_IN_USE = 1;

/**
 * Adds an amount to the strength of the tiles of a square (AddSoldierStrength). The square is clipped to the map; a
 * tile with a walker of a soldier type takes the protection bonus after the amount.
 * @param {Object} state city state with soldierStrength, mapWidth, mapHeight, gridStart and the walker grid
 * @param {number} x centre column
 * @param {number} y centre row
 * @param {number} radius half side of the square
 * @param {number} amount points added to each tile
 * @returns {void}
 */
export function addSoldierStrength(state, x, y, radius, amount) {
  const width = state.mapWidth ?? MAP_SIDE;
  const height = state.mapHeight ?? MAP_SIDE;
  const origin = state.gridStart ?? state.mapOrigin ?? 0;
  const walkerGrid = ensureTileChain(state)?.gridHeads;
  const strength = state.soldierStrength;
  const xMin = Math.max(0, x - radius);
  const yMin = Math.max(0, y - radius);
  const xMax = Math.min(width - 1, x + radius);
  const yMax = Math.min(height - 1, y + radius);
  for (let row = yMin; row <= yMax; row += 1) {
    for (let column = xMin; column <= xMax; column += 1) {
      const tile = origin + row * MAP_SIDE + column;
      const value = (strength[tile] + amount) & 255;
      strength[tile] = value;
      const walker = walkerGrid?.[tile] ?? 0;
      if (walker > 0) {
        const type = state.walkers[walker].type;
        if (type >= FIRST_PROTECTED_TYPE && type <= LAST_PROTECTED_TYPE) strength[tile] = (value + PROTECTION_BONUS) & 255;
      }
    }
  }
}

/**
 * Rebuilds the strength grid from the legions (UpdateSoldierStrength): clears it, then each legion in use adds one point
 * per ring of members.
 * @param {Object} state city state with formations
 * @returns {void}
 */
export function updateSoldierStrength(state) {
  if (!state.soldierStrength || state.soldierStrength.length !== STRENGTH_SIZE) state.soldierStrength = new Uint8Array(STRENGTH_SIZE);
  state.soldierStrength.fill(0);
  for (let id = 1; id <= MAXIMUM_LEGIONS; id += 1) {
    const formation = state.formations?.[id];
    if (!formation || formation.state !== FORMATION_IN_USE || formation.isLegion === 0) continue;
    for (let ring = 0; ring < STRENGTH_RINGS; ring += 1) {
      if (formation.memberCount > ring * SOLDIERS_PER_RING) {
        addSoldierStrength(state, formation.x, formation.y, MAXIMUM_STRENGTH_RADIUS - ring, 1);
      }
    }
  }
}
