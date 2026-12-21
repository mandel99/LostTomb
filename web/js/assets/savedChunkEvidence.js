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
  scenario: ["remaining", "scenario metadata; events and the port read it. The provisions delivered to a monument (monumentStoredAmounts) are written by the monument burial deliveries, which the port does not apply"],
  resourcePrices: ["written", "price events write through the section bytes (scenarioHooks.js priceTableOf), so the bytes carry the live prices"],
  floodplain: ["remaining", "FloodplainSettings change with flood quality events and the flood season; the port does not keep a live flood world (state.flood)"],
  graphMode: ["host", "the advisor graph selection of the window, not game state"],
  citySounds: ["host", "audio timers started from the host clock (SoundCityInitialize, timeGetTime)"],
  cityBookmarks: ["written", "state.cityBookmarks, loaded and saved; Ctrl+F1..F4 (SetBookmark, a projection cell of the view centre) and F1..F4 are not ported, so the stored tiles never change"],
  burningScratch: ["remaining", "scratch word of the fireman fire search (FireSearchState); cleared by Fire.c, set by the search"],
  wellList: ["remaining", "scratch id list of the well and meeting searches (WindowsSimulation.c bindings); the port keeps its lists locally"],
  waterLiftList: ["remaining", "scratch id list of the migration and water lift passes; the port keeps its lists locally"],
  formationTotal0: ["remaining", "soldier totals of FormationCount (WindowsSimulation.c); the port does not keep them"],
  formationTotal1: ["remaining", "soldier totals of FormationCount (WindowsSimulation.c); the port does not keep them"],
  formationTotal2: ["remaining", "soldier totals of FormationCount (WindowsSimulation.c); the port does not keep them"],
  formationTotal3: ["remaining", "soldier totals of FormationCount (WindowsSimulation.c); the port does not keep them"],
  soldierStrengthTicks: ["remaining", "ticks of the soldier strength update of the army step; the port does not keep it"],
  weightedRouteCount: ["remaining", "route search statistic of the routing; the port has no counter"],
  routeSearchCount: ["remaining", "route search statistic of the routing (totalRoutesCalculated); the port has no counter"],
  repairAttempts: ["remaining", "counted by the kingdom route repair (TypeQueries.c); the port has no counter"],
  repairFailures: ["remaining", "counted by the kingdom route repair (TypeQueries.c); the port has no counter"],
  routeWalkerIds: ["written", "state.routeOwners / state.routeBytes of walkerRouteSlots.js, loaded by createCityState"],
  routeSteps: ["written", "state.routeOwners / state.routeBytes of walkerRouteSlots.js, loaded by createCityState"],
});
