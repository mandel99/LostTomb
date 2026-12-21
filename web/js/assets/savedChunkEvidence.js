/**
 * Evidence for the saved chunks that the writer (js/sim/saveGameWriter.js) does not encode from live state. Every such chunk keeps the
 * bytes the loaded file held (or the new-game values of js/sim/newGame.js), and each entry says why that is right, from the game C:
 *  - constant: no gameplay writer; the chunk is set only by the loader, the campaign flow, the new-game setup or the map editor;
 *  - written: a gameplay writer exists, the live value rides in bytes the port already updates in place;
 *  - host: host state (clock, audio, window), not game state;
 *  - remaining: a gameplay writer exists in the C and the port has no equivalent yet (listed in the report of the save writer).
 * The encoded chunks are listed by encodedChunkNames() of the writer; this table covers the others.
 */

/** Statuses of an evidence entry. */
export const ChunkEvidence = Object.freeze({ constant: "constant", written: "written", host: "host", remaining: "remaining" });

/** Evidence by chunk name: [status, note]. */
export const SAVED_CHUNK_EVIDENCE = Object.freeze({
  campaign: ["constant", "settings record; CampaignStart and ScenarioStartMission only"],
  previousCampaignLink: ["constant", "settings record; CampaignStart, CampaignContinue and ScenarioStartMission only"],
  campaignLink: ["constant", "settings record; CampaignStart, CampaignContinue and ScenarioStartMission only"],
  fileVersion: ["constant", "written by the writer itself (version word)"],
  schemaPresent: ["constant", "written by the writer itself (chunk count word)"],
  schema: ["constant", "written by the writer itself (SavedGameSchemaBind table)"],
  elevation: ["constant", "only game/editor/Elevation.c writes the elevation grid; the map file supplies it"],
  cityHeader: ["constant", "set by ScenarioPlayerCustomInit and ScenarioNewGameSetup at the start; no gameplay writer"],
  playerNames: ["constant", "the player name copy of ScenarioNewGameSetup; no gameplay writer"],
  mapName: ["constant", "the scenario file name, set by the map loader"],
  startingFavor: ["constant", "settings record; ScenarioStartMission and CampaignStart only"],
  personalSavings: ["constant", "settings record; CampaignRecords at the end of a mission only"],
  missionRunCount: ["constant", "CampaignContinue increments it when a mission ends; not during play"],
  missionRecords: ["constant", "MissionRecordsApply at the mission start, MissionRecordsReset on load; not during play"],
  gameIsReplay: ["constant", "set by the mission start (ScenarioStartMission saves and restores it)"],
  unusedEmpireRecords: ["constant", "named unused; no reader or writer in the game"],
  unusedRouteCountFirst: ["constant", "named unused; no reader or writer in the game"],
  unusedRouteCountSecond: ["constant", "named unused; no reader or writer in the game"],
  unusedSettings: ["constant", "named unused; no reader or writer in the game"],
  unusedNames: ["constant", "named unused; no reader or writer in the game"],
  firstTutorialActive: ["constant", "no reference in the game C outside the chunk tables"],
  tutorialCounter: ["constant", "read only (the world map not-available warning, WalkerGenerationLive.c); no writer in the C"],
  entryX: ["constant", "map entry point, set by ScenarioInitCustom and the river entry; no gameplay writer"],
  entryY: ["constant", "map entry point, set by ScenarioInitCustom and the river entry; no gameplay writer"],
  exitX: ["constant", "map exit point, set by ScenarioInitCustom; no gameplay writer"],
  exitY: ["constant", "map exit point, set by ScenarioInitCustom; no gameplay writer"],
  entryTile: ["constant", "entry marker flag of the map load; no gameplay writer"],
  exitTile: ["constant", "exit marker flag of the map load; no gameplay writer"],
  empireCitySlots: ["constant", "the empire file slots, read by the empire file load; no gameplay writer"],
  scenario: ["written", "state.scenarioMetadata (the live metadata bytes, including the burial goods amounts of burialGoods.js) is written back; the events (scenarioHooks.js, legionRequests.js, giftEvents.js, eventFollowup.js) keep their state in the events chunk (state.scenarioEvents, encoded) and the price changes in the section bytes. Only the provisions delivered to a monument (monumentStoredAmounts) are written by the burial goods dialog (BurialGoods.c, MonumentsOverseerBurialGoodsConsumeGoods; the logic is in js/sim/burialGoods.js, the dialog window is ui/advisors/burialDialog.js)"],
  resourcePrices: ["written", "price events write through the section bytes (scenarioHooks.js priceTableOf), so the bytes carry the live prices"],
  floodplain: ["written", "state.floodSettings (floodSettings.js), loaded and saved; the nilometer events and the god effects change nextQuality through it. The flood world (state.flood, floodWorld.js) is created by the flood build at map load and shares this record, so the season update (flood.js updateFlood) rewrites the season, duration, quality and last quality words as the native does"],
  graphMode: ["host", "the advisor graph selection of the window, not game state"],
  citySounds: ["host", "audio timers started from the host clock (SoundCityInitialize, timeGetTime)"],
  cityBookmarks: ["written", "state.cityBookmarks, loaded and saved; Ctrl+F1..F4 store the tile at the middle of the view and F1..F4 centre on it (cityBookmarks.js, cityScreen.js)"],
  burningScratch: ["written", "state.burning.scratch: cleared by the burning ruins pass (Fire.c FireManagerProcessBurningBuildings), the only reference in the C"],
  wellList: ["remaining", "one scratch id list shared by the water access pass (Lifecycle.c CityUpdateWaterAccess), the meeting search and the laborer candidate search (WindowsSimulation.c); the bytes depend on the order of the last user, and the port has no such lists"],
  waterLiftList: ["remaining", "one 4000-entry scratch list shared by the house rebuild, migration, the frog plague and the water lift rebuild (WindowsSimulation.c); the port keeps its lists locally"],
  formationTotal0: ["written", "state.formationTotals from the formation recount (military/formationFigures.js, FormationCalculateFigures), run by every army step"],
  formationTotal1: ["written", "state.formationTotals from the formation recount (military/formationFigures.js, FormationCalculateFigures), run by every army step"],
  formationTotal2: ["written", "state.formationTotals from the formation recount (military/formationFigures.js, FormationCalculateFigures), run by every army step"],
  formationTotal3: ["written", "state.formationTotals from the formation recount (military/formationFigures.js, FormationCalculateFigures), run by every army step"],
  soldierStrengthTicks: ["written", "state.soldierStrengthTicks, counted by stepSoldierStrengthTicks (FormationEnemyUpdate); the strength update it triggers is military/soldierStrength.js (UpdateSoldierStrength; the grid is not a saved chunk)"],
  weightedRouteCount: ["written", "state.weightedRouteCount, counted by the weighted fills (routeStatistics.js countWeightedSearch; MapRoutingWeightedDistances)"],
  routeSearchCount: ["written", "state.routeSearchCount, counted by every distance fill (routeStatistics.js countRouteSearch; the search counter of the routing context)"],
  repairAttempts: ["written", "state.repairAttempts, counted by the house map position repair of the house tick (houseEvolve.js repairHouseMapPosition; TypeQueries.c BuildingHouseRepairMapPosition)"],
  repairFailures: ["written", "state.repairFailures, counted by the house map position repair of the house tick (houseEvolve.js repairHouseMapPosition; TypeQueries.c BuildingHouseRepairMapPosition)"],
  routeWalkerIds: ["written", "state.routeOwners / state.routeBytes of walkerRouteSlots.js, loaded by createCityState"],
  routeSteps: ["written", "state.routeOwners / state.routeBytes of walkerRouteSlots.js, loaded by createCityState"],
});
