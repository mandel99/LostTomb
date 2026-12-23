/**
 * The sound of a building when its info window opens. The native window plays the selection sound of the building type
 * once at its first draw, centred, at the effects volume, while sound effects are on.
 *
 * Original owner: game/ui/BuildingInfoLive.c (BuildingInfoLiveDrawBackground).
 */
import { buildingInfoSound } from "../assets/buildingSounds.js";

/**
 * Plays the selection sound of a building whose info window opens.
 * @param {{effects?: {play: function(string, number, number): void}, settings?: Object}} context game context
 * @param {{buildingType: number, subtype?: number}} building building record
 * @returns {void}
 */
export function playBuildingSound(context, building) {
  const { soundEffectsEnabled = 1, soundEffectsVolume = 100 } = context.settings ?? {};
  const path = buildingInfoSound(building);
  if (path && soundEffectsEnabled) context.effects?.play(path, soundEffectsVolume / 100, 0);
}
