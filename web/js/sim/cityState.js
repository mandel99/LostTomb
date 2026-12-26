/**
 * Core city state decoded from a saved game (.sav) section map.
 * Native layouts: CityRecord (scenario/PlayerRecord.h, stride 18904, two players),
 * BuildingRecord (building/BuildingRecord.h, 264 bytes, 4000 entries) and
 * WalkerRecord (walker/WalkerRecord.h, 388 bytes, 2000 entries).
 * Field offsets follow the C static asserts that pin each struct member.
 */

import { decodeFerryQueues, decodeFerryPaths } from "./savedFerry.js";
import { loadTraderTable } from "./traderRecords.js";
import { loadWalkerNames } from "./walkerNames.js";
import { loadShipQueues } from "./dynamicQueue.js";
import { loadFloodSettings } from "./floodSettings.js";
import { decodeBuildingList } from "./buildingList.js";

/** Stored value types of the native records. */
const ValueType = Object.freeze({ U8: "u8", I8: "i8", I16: "i16", U16: "u16", I32: "i32", U32: "u32" });

/** Stride of one CityRecord (native sizeof, asserted in game/building/ConstructionBasicWarnings.c). */
export const CITY_RECORD_SIZE = 18904;
/** Ferry queue slots of the city (native FerryQueueCount); slot 0 is reserved. */
export const FERRY_QUEUE_COUNT = 50;

/** Stride of one BuildingRecord (native sizeof 264). */
export const BUILDING_RECORD_SIZE = 264;
/** Stride of one WalkerRecord (native sizeof, RecordQueries.h). */
export const WALKER_RECORD_SIZE = 388;
/** Building table entries in a saved game. */
export const BUILDING_CAPACITY = 4000;
/** Walker table entries in a saved game. */
export const WALKER_CAPACITY = 2000;
/** Number of age buckets in CityRecord.peopleAtAge. */
export const AGE_BUCKET_COUNT = 100;

/** Building record state values (building/BuildingStateIds.h). */
export const BuildingState = Object.freeze({
  Unused: 0, InUse: 1, Undo: 2, Created: 3, Rubble: 4, DeletedByGame: 5, DeletedByPlayer: 6,
});

/** Walker record state values (walker/WalkerStateIds.h). */
export const WalkerState = Object.freeze({ Unused: 0, Alive: 1, Dead: 2 });

/** CityRecord fields this port reads and writes, keyed by name. */
export const CityField = Object.freeze({
  taxRate: { offset: 8, type: ValueType.I32 },
  treasury: { offset: 12, type: ValueType.I32 },
  /* Reserved id stamped on each new building record (native CityRecord allocationReservedId; buildingAllocator.js). */
  allocationReservedId: { offset: 5, type: ValueType.U8 },
  healthRating: { offset: 24, type: ValueType.I32 },
  population: { offset: 36, type: ValueType.I32 },
  peopleAtAge: { offset: 9668, type: ValueType.I16, count: AGE_BUCKET_COUNT },
  highestPopulation: { offset: 18076, type: ValueType.I32 },
  cultureRating: { offset: 17100, type: ValueType.I32 },
  prosperityRating: { offset: 17104, type: ValueType.I32 },
  monumentRating: { offset: 17108, type: ValueType.I32 },
  kingdomRating: { offset: 17112, type: ValueType.I32 },
  /* Kingdom entry and exit of the road (CityRecord kingdomEntryX and kingdomExitTile; kingdomAccess.js). */
  kingdomEntryX: { offset: 10104, type: ValueType.I16 },
  kingdomEntryY: { offset: 10106, type: ValueType.I16 },
  kingdomEntryTile: { offset: 10108, type: ValueType.I32 },
  kingdomExitX: { offset: 10112, type: ValueType.I16 },
  kingdomExitY: { offset: 10114, type: ValueType.I16 },
  kingdomExitTile: { offset: 10116, type: ValueType.I32 },
  peaceRating: { offset: 17116, type: ValueType.I32 },
  wageRate: { offset: 11272, type: ValueType.U32 },
  laborEmployed: { offset: 11252, type: ValueType.I32 },
  wagesCurrentYear: { offset: 11284, type: ValueType.U32 },
  importsCurrentYear: { offset: 18284, type: ValueType.U32 },
  importsPreviousYear: { offset: 18288, type: ValueType.U32 },
  importsAccumulator: { offset: 18292, type: ValueType.U32 },
  exportsCurrentYear: { offset: 18296, type: ValueType.U32 },
  exportsPreviousYear: { offset: 18300, type: ValueType.U32 },
  exportsAccumulator: { offset: 18304, type: ValueType.U32 },
  wagesPreviousYear: { offset: 11292, type: ValueType.U32 },
  wageUnitsCurrentYear: { offset: 17628, type: ValueType.U32 },
  wageUnitsPreviousYear: { offset: 17832, type: ValueType.U32 },
  salary: { offset: 11416, type: ValueType.U32 },
  salaryPreviousYear: { offset: 11408, type: ValueType.U32 },
  salaryCurrentYear: { offset: 11424, type: ValueType.U32 },
  personalSavings: { offset: 17488, type: ValueType.I32 },
  cityStateWord: { offset: 18204, type: ValueType.I32 },
  /* Day tick tutorial latches: the fire tutorial and the healthcare tutorial were announced (native tutorialActiveA/B). */
  tutorialActiveA: { offset: 18208, type: ValueType.U32 },
  tutorialActiveB: { offset: 18212, type: ValueType.U32 },
  mansionPlaced: { offset: 18844, type: ValueType.U32 },
  /* Osiris curse: 1 while the next flood destroys farms, 2 once it began (CityRecord osirisFloodDestroysFarms). */
  osirisFloodDestroysFarms: { offset: 18840, type: ValueType.I32 },
  /* Finance and labour (static asserts of scenario/PlayerRecord.h). */
  populationInPoorHousing: { offset: 9992, type: ValueType.I32 },
  populationInFineHousing: { offset: 9996, type: ValueType.I32 },
  /* Set by the year's house population step; the yearly ageing and births consume it (CityRecord yearlyUpdateRequested). */
  yearlyUpdateRequested: { offset: 10004, type: ValueType.I32 },
  tierPopulation: { offset: 9868, type: ValueType.U32, count: 20 },
  taxPopulationCollected: { offset: 11296, type: ValueType.U32, count: 2 },
  taxPopulationUncollected: { offset: 11304, type: ValueType.U32, count: 2 },
  taxCoverage: { offset: 11312, type: ValueType.U32, count: 3 },
  taxesCollected: { offset: 11324, type: ValueType.U32, count: 2 },
  taxesUncollected: { offset: 11332, type: ValueType.U32, count: 2 },
  taxesCurrentYear: { offset: 11340, type: ValueType.U32 },
  taxesPreviousYear: { offset: 11344, type: ValueType.U32 },
  /** Four TaxWeightedBand words: [band * 2] collected, [band * 2 + 1] uncollected. */
  taxWeighted: { offset: 11348, type: ValueType.U32, count: 4 },
  tradeIncomeCurrentYear: { offset: 11364, type: ValueType.U32 },
  tradeIncomePreviousYear: { offset: 11368, type: ValueType.U32 },
  tradeExpenseCurrentYear: { offset: 11372, type: ValueType.U32 },
  tradeExpensePreviousYear: { offset: 11376, type: ValueType.U32 },
  interestCurrentYear: { offset: 11380, type: ValueType.U32 },
  interestPreviousYear: { offset: 11384, type: ValueType.U32 },
  sundriesPreviousYear: { offset: 11392, type: ValueType.U32 },
  sundriesCurrentYear: { offset: 11396, type: ValueType.U32 },
  constructionPreviousYear: { offset: 11400, type: ValueType.U32 },
  constructionCurrentYear: { offset: 11404, type: ValueType.U32 },
  rankClamped: { offset: 11420, type: ValueType.I32 },
  incomePreviousYear: { offset: 11428, type: ValueType.U32 },
  expensesPreviousYear: { offset: 11436, type: ValueType.U32 },
  unemploymentRate: { offset: 11260, type: ValueType.I32 },
  unemploymentPercentageForSenate: { offset: 11264, type: ValueType.I32 },
  laborUnfilled: { offset: 11268, type: ValueType.I32 },
  wageRateKingdom: { offset: 11276, type: ValueType.I32 },
  prosperitySupplyLevel: { offset: 10612, type: ValueType.I32 },
  /** Four-by-two venue show counts, flat: [row * 2] shows (booth, bandstand, pavilion, senet house). */
  venueShows: { offset: 17248, type: ValueType.I32, count: 8 },
  monumentRatingReset: { offset: 17468, type: ValueType.I32 },
  /** Gold the mines delivered to the palace over the whole game (CityRecord goldDelivered; workshopInput.js). */
  goldDelivered: { offset: 17120, type: ValueType.I32 },
  prosperityTrend: { offset: 17124, type: ValueType.I32 },
  initialRank: { offset: 17484, type: ValueType.I32 },
  /** Running countdown that locks the salary window (CityRecord countdownValue). */
  countdownValue: { offset: 17620, type: ValueType.I32 },
  /* Reign countdown flag, the months a continue granted, and the once-only mission end flags (CityRecord countdownActive,
     countdownExtensionMonths, missionLostMessageShown, missionWonWindowShown; victory.js, missionEnd.js). */
  countdownActive: { offset: 17616, type: ValueType.I32 },
  countdownExtensionMonths: { offset: 17624, type: ValueType.I32 },
  missionLostMessageShown: { offset: 18196, type: ValueType.I32 },
  missionWonWindowShown: { offset: 18200, type: ValueType.I32 },
  /* Difficulty of the mission (0 very easy to 4 impossible) and the score base the city score subtracts (CityRecord difficulty, cityScoreBase). */
  difficulty: { offset: 18344, type: ValueType.I32 },
  /* Festival square position and placed flag (static asserts festivalSquareX == 18336, festivalSquarePlaced == 18452); -1 while none is built. */
  festivalSquareX: { offset: 18336, type: ValueType.I32 },
  festivalSquareY: { offset: 18340, type: ValueType.I32 },
  festivalSquarePlaced: { offset: 18452, type: ValueType.I16 },
  cityScoreBase: { offset: 17568, type: ValueType.I32 },
  carriedIncomePreviousYear: { offset: 17492, type: ValueType.U32 },
  templeComplexPlaced: { offset: 17528, type: ValueType.I16 },
  /** Herd animals, birds and predators ticked in this walker cycle (CityRecord animalCount). */
  animalCount: { offset: 17530, type: ValueType.I16 },
  /** Building id of the palace and whether a palace is placed (CityRecord palaceBuildingId, palacePlaced). */
  palaceBuildingId: { offset: 10128, type: ValueType.I32 },
  palacePlaced: { offset: 17542, type: ValueType.I16 },
  /** Palace tile and grid offset (CityRecord palaceX, palaceY, palaceGridOffset). */
  palaceX: { offset: 10120, type: ValueType.I16 },
  palaceY: { offset: 10122, type: ValueType.I16 },
  palaceGridOffset: { offset: 10124, type: ValueType.I32 },
  /** Recruiter tile, grid offset, building and placed flag (CityRecord recruiterX to recruiterPlaced). */
  recruiterX: { offset: 17572, type: ValueType.I16 },
  recruiterY: { offset: 17574, type: ValueType.I16 },
  recruiterGridOffset: { offset: 17576, type: ValueType.I32 },
  recruiterBuildingId: { offset: 17580, type: ValueType.U32 },
  recruiterPlaced: { offset: 17584, type: ValueType.U32 },
  /** Distribution center tile, grid offset, building and placed flag (CityRecord distributionCenterX to distributionCenterPlaced). */
  distributionCenterX: { offset: 17908, type: ValueType.I16 },
  distributionCenterY: { offset: 17910, type: ValueType.I16 },
  distributionCenterGridOffset: { offset: 17912, type: ValueType.I32 },
  distributionCenterBuildingId: { offset: 17916, type: ValueType.I32 },
  distributionCenterPlaced: { offset: 17920, type: ValueType.I32 },
  /** Whether a military academy stands (CityRecord militaryAcademyPlaced). */
  militaryAcademyPlaced: { offset: 18896, type: ValueType.I32 },
  /** Upgrades of the temple complex (CityRecord templeComplexUpgrades). */
  templeComplexUpgrades: { offset: 17546, type: ValueType.I16 },
  /** Sphinx stage kept when the sphinx is deleted (CityRecord sphinxStageBeforeDelete). */
  sphinxStageBeforeDelete: { offset: 18900, type: ValueType.I32 },
  /** Donate dialog amount, gift dialog size 0..2, the three gift name variants and costs (CityRecord, PlayerRecord.h). */
  donationAmount: { offset: 17500, type: ValueType.I32 },
  /* Building ids of the staffed docks by list slot (dockClaim.js). */
  dockBuildingIds: { offset: 17504, type: ValueType.I16, count: 10 },
  giftChoice: { offset: 17752, type: ValueType.I32 },
  giftNameIndex: { offset: 17768, type: ValueType.I32, count: 3 },
  giftCost: { offset: 17780, type: ValueType.I32, count: 3 },
  giftSent: { offset: 17756, type: ValueType.I32 },
  giftCount: { offset: 17760, type: ValueType.I32 },
  tributeUnpaid: { offset: 17640, type: ValueType.I32 },
  tributeUnpaidYears: { offset: 17644, type: ValueType.I32 },
  /* Debt and tribute of the kingdom (CityRecord members of scenario/PlayerRecord.h; debtSteps.js). */
  bailoutReceived: { offset: 17560, type: ValueType.I32 },
  debtWarningShown: { offset: 17564, type: ValueType.I32 },
  carriedIncomeCurrentYear: { offset: 17496, type: ValueType.U32 },
  goldIncomeCurrentYear: { offset: 18352, type: ValueType.U32 },
  provisionalTribute: { offset: 17632, type: ValueType.U32 },
  tributeDue: { offset: 17636, type: ValueType.U32 },
  /** Reserved wait flag and months the monuments page reads for the completed wait (CityRecord reservedWait*). */
  reservedWaitFlag: { offset: 18464, type: ValueType.I32 },
  reservedWaitMonths: { offset: 18472, type: ValueType.I32 },
  debtMonths: { offset: 18476, type: ValueType.I32 },
  debtYears: { offset: 18480, type: ValueType.I32 },
  salaryPenalty: { offset: 17792, type: ValueType.I32 },
  milestonePenalty: { offset: 17796, type: ValueType.I32 },
  ignoredRequestPenalty: { offset: 17800, type: ValueType.I32 },
  kingdomRatingLast: { offset: 17804, type: ValueType.I32 },
  kingdomChange: { offset: 17808, type: ValueType.I32 },
  prosperityCap: { offset: 18088, type: ValueType.I32 },
  /* The ten largest road networks, largest first: the region id and its tile count (RoadNetworkRank rows written by
   * CityRebuildRoadNetworks; roadNetworks.js). */
  largestRoadNetworks: { offset: 18092, count: 10, stride: 8, fields: {
    id: { offset: 0, type: ValueType.U32 },
    size: { offset: 4, type: ValueType.U32 },
  } },
  /* Months left of the trade and export effects of Ra (CityRecord raExportsBonusMonths, raNoTradeMonths,
   * raTradeBonusMonths, raTradePenaltyMonths, raTradeMinorPenaltyMonths); -1 when the effect is off. */
  raExportsBonusMonths: { offset: 17868, type: ValueType.I32 },
  raNoTradeMonths: { offset: 18356, type: ValueType.I32 },
  raTradeBonusMonths: { offset: 18820, type: ValueType.I16 },
  raTradePenaltyMonths: { offset: 18822, type: ValueType.I16 },
  raTradeMinorPenaltyMonths: { offset: 18824, type: ValueType.I16 },
  /* Kingdom soldiers that left the map, plague walkers alive and enemy and Egyptian warships alive (CityRecord
   * rescuedCount, plagueWalkers, boatsOut): the walker deletion and the combat set-up keep them. */
  rescuedCount: { offset: 18068, type: ValueType.I32 },
  plagueWalkers: { offset: 18816, type: ValueType.I32 },
  boatsOut: { offset: 18848, type: ValueType.I32 },
  taxForecast: { offset: 17900, type: ValueType.U32 },
  goldIncomePreviousYear: { offset: 18348, type: ValueType.U32 },
  templeComplexBuildingId: { offset: 18220, type: ValueType.U32 },
  /* Alternates 0 and 10 while a Bast temple complex halves the culture decay (TickPhases case 35). */
  templeGodBonus: { offset: 18832, type: ValueType.U32 },
  monumentBuildingIds: { offset: 18236, type: ValueType.I32, count: 3 },
  monumentDefinitionIds: { offset: 18224, type: ValueType.I32, count: 3 },
  sphinxStage: { offset: 17210, type: ValueType.I16 },
  /* Burial provisions dialog: the resource that is open, the amount delivered when it opened and the amount chosen to send. */
  burialGoodsResource: { offset: 10620, type: ValueType.I32 },
  burialGoodsDelivered: { offset: 10624, type: ValueType.I32 },
  burialGoodsAmount: { offset: 10628, type: ValueType.I32 },
  /* Set once the sphinx completion message was shown (static assert sphinxCompletionShown follows burialGoodsAmount, 10632). */
  sphinxCompletionShown: { offset: 10632, type: ValueType.I32 },
  /* Labour: ten LaborCategory rows (demand, allocated, covered, buildingCount, priority; 20 bytes each). */
  laborCategories: { offset: 11052, count: 10, stride: 20, fields: {
    demand: { offset: 0, type: ValueType.I32 },
    allocated: { offset: 4, type: ValueType.I32 },
    covered: { offset: 8, type: ValueType.I32 },
    buildingCount: { offset: 12, type: ValueType.I32 },
    priority: { offset: 16, type: ValueType.I32 },
  } },
  laborFreeWorkers: { offset: 11256, type: ValueType.I32 },
  /* Workers available to the labour pass (laborAvailable, set by the migration census). */
  laborAvailable: { offset: 11048, type: ValueType.I32 },
  /* Health target and the sentiment and food values of the last month (static asserts of scenario/PlayerRecord.h). */
  targetHealth: { offset: 20, type: ValueType.I32 },
  previousHappiness: { offset: 17720, type: ValueType.I32 },
  sentimentWageRate: { offset: 17976, type: ValueType.I32 },
  sentimentUnemployment: { offset: 17716, type: ValueType.I32 },
  sentimentHousingDue: { offset: 18059, type: ValueType.U8 },
  foodConsumedLastMonth: { offset: 17884, type: ValueType.I32 },
  foodProducedLastMonth: { offset: 17888, type: ValueType.I32 },
  foodProducedThisMonth: { offset: 17892, type: ValueType.I32 },
  /* Census of the housing mood: people in huts and in residences (static asserts of scenario/PlayerRecord.h). */
  populationInHuts: { offset: 17980, type: ValueType.I32 },
  populationInResidences: { offset: 17984, type: ValueType.I32 },
  wagesForecast: { offset: 18080, type: ValueType.U32 },
  /* Finance expense copies and the projected balance (CityRecord wagesExpenseCurrentYear and the like; advisorFinance.js). */
  wagesExpenseCurrentYear: { offset: 11288, type: ValueType.U32 },
  interestExpenseCurrentYear: { offset: 11388, type: ValueType.U32 },
  salaryExpenseCurrentYear: { offset: 11412, type: ValueType.U32 },
  treasuryCopy: { offset: 11452, type: ValueType.I32 },
  balanceCurrentYear: { offset: 11456, type: ValueType.I32 },
  /* Finance: current-year income and expenses, net balances (the pages read the previous-year and tax fields above). */
  incomeCurrentYear: { offset: 11432, type: ValueType.U32 },
  expensesCurrentYear: { offset: 11440, type: ValueType.U32 },
  netPreviousYear: { offset: 11444, type: ValueType.I32 },
  netCurrentYear: { offset: 11448, type: ValueType.I32 },
  /* Religion: five gods, indexed 0..4 by the page code (1-based angriestGod is converted there). */
  godMoods: { offset: 17296, type: ValueType.I8, count: 5 },
  godDisplayedMoods: { offset: 17306, type: ValueType.I8, count: 5 },
  godWrathBolts: { offset: 17316, type: ValueType.I8, count: 5 },
  godHappyAnkhs: { offset: 18454, type: ValueType.I8, count: 5 },
  /** Months of the low-mood delay: 20 while a displayed mood is below 30, then counted down (cityPhases.js). */
  godLowMoodDelay: { offset: 17880, type: ValueType.I32 },
  godMonthsSinceFestival: { offset: 17376, type: ValueType.I32, count: 5 },
  monthsSinceFestival: { offset: 17292, type: ValueType.I32 },
  festivalGodChoice: { offset: 17648, type: ValueType.I32 },
  festivalSizeChoice: { offset: 17652, type: ValueType.I32 },
  festivalSize: { offset: 17656, type: ValueType.I32 },
  festivalMonthsLeft: { offset: 17660, type: ValueType.I32 },
  festivalCosts: { offset: 17668, type: ValueType.I32, count: 3 },
  festivalGrandBeer: { offset: 17680, type: ValueType.I32 },
  festivalGrandUnavailable: { offset: 17684, type: ValueType.I32 },
  festivalWaitA: { offset: 17704, type: ValueType.I32 },
  festivalWaitB: { offset: 17708, type: ValueType.I32 },
  angriestGod: { offset: 17416, type: ValueType.I32 },
  religionDemand: { offset: 17440, type: ValueType.I32 },
  housesRequiringReligion: { offset: 17244, type: ValueType.I32 },
  /* Population and migration. populationHistory holds 2400 history values, then its write index and count. */
  roomInHouses: { offset: 56, type: ValueType.I32 },
  populationHistory: { offset: 60, type: ValueType.I32, count: 2400 },
  populationHistoryWriteIndex: { offset: 9660, type: ValueType.I32 },
  populationHistoryRecordedCount: { offset: 9664, type: ValueType.I32 },
  migrationState: { offset: 10048, type: ValueType.I32 },
  migrationNewcomers: { offset: 10044, type: ValueType.I32 },
  migrationPercentage: { offset: 10028, type: ValueType.I32 },
  refusedImmigrantsToday: { offset: 10024, type: ValueType.I32 },
  migrationReason: { offset: 17424, type: ValueType.I32 },
  kingdomSoldiersPresent: { offset: 17988, type: ValueType.I32 },
  /* Cargo flag that puts the flagship sail on the next river boat (CityRecord riverBoatPendingCargo). */
  riverBoatPendingCargo: { offset: 18176, type: ValueType.U32 },
  /* Luxury goods kinds the city gets, recounted by the trader spawn update (CityRecord luxuryKindsAvailable). */
  luxuryKindsAvailable: { offset: 18084, type: ValueType.I32 },
  /* Resource cursors of the import and export yard searches (CityRecord tradeImportResource, tradeExportResource). */
  tradeImportResource: { offset: 17552, type: ValueType.I32 },
  /* Resource cursors of the caravan imports (CityRecord caravanImportResource, caravanBackupImportResource). */
  caravanImportResource: { offset: 17092, type: ValueType.I32 },
  caravanBackupImportResource: { offset: 17096, type: ValueType.I32 },
  tradeExportResource: { offset: 17556, type: ValueType.I32 },
  /* Gift flags by gift item of the scenario gift events (CityRecord giftReceived). */
  giftReceived: { offset: 18852, type: ValueType.U8, count: 40 },
  enemiesInCity: { offset: 17972, type: ValueType.I32 },
  rioters: { offset: 17452, type: ValueType.I32 },
  attackingNatives: { offset: 18216, type: ValueType.I32 },
  /* Native law breach countdown and the restless natives flag (natives.js; the tower sentry reads nativesRestless). */
  lawBreach: { offset: 17732, type: ValueType.I32 },
  nativesRestless: { offset: 17812, type: ValueType.I32 },
  /* Set by the first mission post spawn; the native trader spawn of the meeting place needs it positive (natives.js). */
  walkerGenerationSpawnGate: { offset: 17820, type: ValueType.I32 },
  /* Meeting point of the natives: the first native meeting place, the reference of the enemy destination (natives.js, enemyArmyPlan.js). */
  meetingPointX: { offset: 17824, type: ValueType.I32 },
  meetingPointY: { offset: 17828, type: ValueType.I32 },
  /* Health and education demand, and houses requiring each service. */
  healthDemand: { offset: 17436, type: ValueType.I32 },
  educationDemand: { offset: 17444, type: ValueType.I32 },
  /* Entertainment demand and the house counters the advisor reasons read (CityRatingsAdvisorReasons, advisorReasons.js). */
  entertainmentDemand: { offset: 17448, type: ValueType.I32 },
  housesMissingCourthouse: { offset: 17192, type: ValueType.I32 },
  housesMissingAnyCourthouse: { offset: 18252, type: ValueType.I32 },
  housesMissingDentist: { offset: 17188, type: ValueType.I32 },
  housesMissingHealth: { offset: 17212, type: ValueType.I32 },
  /* The other counters of the house requirement check (HouseCheckRequirements), cleared before every evolve pass. */
  housesMissingWater: { offset: 17156, type: ValueType.I32 },
  housesMissingWell: { offset: 17160, type: ValueType.I32 },
  housesMissingFood: { offset: 17196, type: ValueType.I32 },
  housesMissingMoreHealth: { offset: 17216, type: ValueType.I32 },
  housesRequiringDentist: { offset: 17220, type: ValueType.I32 },
  housesRequiringCourthouse: { offset: 17224, type: ValueType.I32 },
  housesRequiringHealth: { offset: 17228, type: ValueType.I32 },
  housesRequiringMoreCourthouse: { offset: 18248, type: ValueType.I32 },
  /* Houses that miss a second luxury kind; the evolve pass does not clear it (HouseCheckRequirements). */
  housesMissingSecondLuxury: { offset: 18172, type: ValueType.I32 },
  /* Cells that only the demand reset writes: one counter, and four pairs whose first value is cleared (CityHousesResetDemands). */
  unusedHouseDemand: { offset: 17184, type: ValueType.I32 },
  unusedDemandCounters: { offset: 17060, type: ValueType.I32, count: 8 },
  housesMissingMoreEducation: { offset: 17168, type: ValueType.I32 },
  housesMissingEducation: { offset: 17172, type: ValueType.I32 },
  housesMissingReligion: { offset: 17232, type: ValueType.I32 },
  housesMissingSecondReligion: { offset: 17236, type: ValueType.I32 },
  housesMissingThirdReligion: { offset: 17240, type: ValueType.I32 },
  housesRequiringSchool: { offset: 17176, type: ValueType.I32 },
  housesRequiringLibrary: { offset: 17180, type: ValueType.I32 },
  housesMissingEntertainment: { offset: 17288, type: ValueType.I32 },
  housesMissingMoreEntertainment: { offset: 17164, type: ValueType.I32 },
  entertainmentAdviceMode: { offset: 17280, type: ValueType.I32 },
  entertainmentAdviceFlag: { offset: 17284, type: ValueType.I32 },
  festivalSquareShows: { offset: 17608, type: ValueType.I32 },
  festivalSquareNoShows: { offset: 17612, type: ValueType.I32 },
  /* House averages of the culture pass (cityPhasesB.js stepEntertainment). averageEntertainment shares its offset with entertainmentAdviceFlag. */
  averageEntertainment: { offset: 17284, type: ValueType.I32 },
  averageReligion: { offset: 17688, type: ValueType.I32 },
  averageEducation: { offset: 17692, type: ValueType.I32 },
  averageHealth: { offset: 17696, type: ValueType.I32 },
  plagueHouseCount: { offset: 18256, type: ValueType.I32 },
  foodTypesAvailable: { offset: 10608, type: ValueType.U32 },
  /* Food: stored total, monthly need, months of stock, staffed granaries and the nine granary totals. */
  foodStoredTotal: { offset: 10604, type: ValueType.U32 },
  foodMonthlyNeed: { offset: 17836, type: ValueType.I32 },
  foodMonths: { offset: 11032, type: ValueType.U32 },
  staffedGranaries: { offset: 11036, type: ValueType.U32 },
  /* Granaries on a road whose staff covers less than all or less than half of the work, and those of the second count
     that hold food (native CityRebuildFood counters of the city record). */
  granariesUnderFullStaff: { offset: 17840, type: ValueType.U32 },
  granariesUnderHalfStaff: { offset: 17844, type: ValueType.U32 },
  granariesUnderHalfStaffWithFood: { offset: 17848, type: ValueType.U32 },
  granaryFoodTotals: { offset: 18492, type: ValueType.U32, count: 9 },
  /* Summary: happiness is at offset 16; sentiment cause and crime grade. */
  happiness: { offset: 16, type: ValueType.I32 },
  sentimentLowMoodCause: { offset: 17728, type: ValueType.I32 },
  crimeLevel: { offset: 18272, type: ValueType.I32 },
  /* Newcomers of the previous month and the criminal count, which share a union with the yearly stolen amount. */
  migrationNewcomersPrevious: { offset: 18268, type: ValueType.I32 },
  criminals: { offset: 18276, type: ValueType.I32 },
  /* Ratings advisor: selected button and explanation codes. */
  selectedRating: { offset: 17456, type: ValueType.I32 },
  cultureExplanation: { offset: 17460, type: ValueType.I32 },
  prosperityExplanation: { offset: 17464, type: ValueType.I32 },
  kingdomExplanation: { offset: 17472, type: ValueType.I32 },
  peaceExplanation: { offset: 17476, type: ValueType.I32 },
  /* Trade and resources, indexed by resource id (36 entries). */
  tradeStatus: { offset: 10278, type: ValueType.I16, count: 36 },
  tradeAmountHundreds: { offset: 10350, type: ValueType.I16, count: 36 },
  resourcePermissions: { offset: 10422, type: ValueType.I16, count: 36 },
  resourceStockpiled: { offset: 10888, type: ValueType.I32, count: 36 },
  resourcesStored: { offset: 18672, type: ValueType.U32, count: 36 },
  /* Last yard the city-wide withdraw visited (CityRecord storageCityCursor). */
  storageCityCursor: { offset: 10066, type: ValueType.I16 },
  /* Known flags that keep a food or goods kind listed once it was seen (native foodKnown, resourceKnown). */
  foodKnown: { offset: 10636, type: ValueType.U8, count: 9 },
  resourceKnown: { offset: 10645, type: ValueType.U8, count: 36 },
  /* Warehouse space and workshop stock tables (cityPhasesB.js stepWarehouseStock and stepWorkshopStock). */
  storageSpace: { offset: 18528, type: ValueType.U32, count: 36 },
  workshopStock: { offset: 15460, type: ValueType.I32, count: 40 },
  workshopSpace: { offset: 15620, type: ValueType.I32, count: 40 },
  /** Nonzero when the second player slot is active (cityPhasesB.js workshop and warehouse steps). */
  playerActive: { offset: 2, type: ValueType.U8 },
  resourceScroll: { offset: 18484, type: ValueType.I32 },
  resourceListFilter: { offset: 18892, type: ValueType.U8 },
  /* Military: counts by PlayerMilitaryCount (11 bytes) and the soldier total. */
  militaryCounts: { offset: 18021, type: ValueType.U8, count: 11 },
  /* Transport ships of the player, recounted when the advisors open (WalkerRecountPlayerNavalTypes). */
  transportShips: { offset: 18020, type: ValueType.U8 },
  soldiers: { offset: 18040, type: ValueType.I32 },
  /** Battle sound timers that the attacking invaders count down (native soundTimerA and soundTimerB). */
  soundTimerA: { offset: 18047, type: ValueType.U8 },
  soundTimerB: { offset: 18048, type: ValueType.U8 },
  /* Player-one countdown of the flood city (CityPlayerOneCountdownAdvance, players[1]; simulationTick.js). */
  floodCityCountdown: { offset: 10132, type: ValueType.I16 },
  /* Yearly ledger of the festivals and the requests (FinanceRolloverSundries and FinanceRolloverRequestsFestivals). */
  festivalCostPreviousYear: { offset: 17550, type: ValueType.U16 },
  festivalCostCurrentYear: { offset: 17548, type: ValueType.U16 },
  festivalEventsCurrentYear: { offset: 18308, type: ValueType.U32 },
  specialExpensesPreviousYear: { offset: 18260, type: ValueType.U32 },
  specialExpensesCurrentYear: { offset: 18264, type: ValueType.U32 },
  /* Collapse and theft counters (PlayerRecord.h unions: kingdomYearCounterG, festivalCostCurrentYear, festivalEventsCurrentYear
     and sundriesCurrentYear; CellCollapse.c). collapseCount is capped at 12, robberyCount is a 16-bit count. */
  collapseCount: { offset: 18008, type: ValueType.I32 },
  /* Yearly kingdom counters, cleared with collapseCount when the kingdom rating closes the year. */
  kingdomYearCounterA: { offset: 17148, type: ValueType.I32 },
  kingdomYearCounterB: { offset: 17152, type: ValueType.I32 },
  kingdomYearCounterC: { offset: 17736, type: ValueType.I32 },
  kingdomYearCounterD: { offset: 17740, type: ValueType.I32 },
  kingdomYearCounterE: { offset: 17744, type: ValueType.I32 },
  kingdomYearCounterF: { offset: 17748, type: ValueType.I32 },
  robberyCount: { offset: 17548, type: ValueType.I16 },
  savingsLost: { offset: 18308, type: ValueType.I32 },
  stolenAmountTotal: { offset: 11396, type: ValueType.I32 },
  /* Yearly population, migration batch, trader, fishing and event counters; the legacy workshop tables are read by the save upgrade only. */
  unusedFoodState: { offset: 32, type: ValueType.I32 },
  previousPopulation: { offset: 40, type: ValueType.I32 },
  schoolAgePopulation: { offset: 44, type: ValueType.I32 },
  academyAgePopulation: { offset: 48, type: ValueType.I32 },
  totalCapacity: { offset: 52, type: ValueType.I32 },
  birthsThisYear: { offset: 9948, type: ValueType.I32 },
  deathsThisYear: { offset: 9952, type: ValueType.I32 },
  homelessRemovedThisYear: { offset: 9956, type: ValueType.I32 },
  immigrationAmountPerBatch: { offset: 9960, type: ValueType.I32 },
  emigrationAmountPerBatch: { offset: 9964, type: ValueType.I32 },
  displacedPopulation: { offset: 9976, type: ValueType.I32 },
  populationLastChange: { offset: 9980, type: ValueType.I32 },
  averagePopulation: { offset: 9984, type: ValueType.I32 },
  cumulativePopulation: { offset: 9988, type: ValueType.I32 },
  yearsCounted: { offset: 10000, type: ValueType.I32 },
  lastUsedHouseAdd: { offset: 10008, type: ValueType.I32 },
  lastUsedHouseRemove: { offset: 10012, type: ValueType.I16 },
  immigratedToday: { offset: 10016, type: ValueType.I32 },
  emigratedToday: { offset: 10020, type: ValueType.I32 },
  emigrationDuration: { offset: 10036, type: ValueType.I32 },
  immigrationDuration: { offset: 10040, type: ValueType.I32 },
  landExitGridOffset: { offset: 10116, type: ValueType.I32 },
  legacyWorkshopStock: { offset: 10524, type: ValueType.I16, count: 20 },
  legacyWorkshopSpace: { offset: 10564, type: ValueType.I16, count: 20 },
  lowerClassPercentage: { offset: 11040, type: ValueType.I32 },
  workingAgePopulation: { offset: 11044, type: ValueType.I32 },
  unusedRiskTotal: { offset: 17428, type: ValueType.I32 },
  walkerContactCounter: { offset: 17432, type: ValueType.U32 },
  seaTradeCities: { offset: 17532, type: ValueType.I16 },
  landTradeCities: { offset: 17534, type: ValueType.I16 },
  seaTraderCooldown: { offset: 17536, type: ValueType.I16 },
  landTraderCooldown: { offset: 17538, type: ValueType.I16 },
  staffedFishingWharves: { offset: 17544, type: ValueType.U16 },
  festivalGod: { offset: 17664, type: ValueType.I32 },
  enemiesToLeave: { offset: 17872, type: ValueType.I32 },
  fishingWharvesWithoutBoat: { offset: 17968, type: ValueType.U32 },
  accessAnchorBuildingId: { offset: 18036, type: ValueType.I32 },
  resourceSettingsSeen: { offset: 18488, type: ValueType.I32 },
  forceRequestResolution: { offset: 18828, type: ValueType.I32 },
  osirisDoubleFarmYield: { offset: 18836, type: ValueType.I32 },
});

/** BuildingRecord fields used by the port. */
export const BuildingField = Object.freeze({
  /** Signed serial of the building; -1 marks an unclaimed tomb for the robbers (cityPhases.js). */
  serialNumber: { offset: 22, type: ValueType.I16 },
  /* Ferry landings: the linked landing (BuildingRecord linkedFerryBuildingId, negative while unlinked) and the queue slot. */
  linkedFerryBuildingId: { offset: 196, type: ValueType.I32 },
  ferryQueueId: { offset: 202, type: ValueType.U8 },
  /** Money value of a non-house building, refreshed each tick (stepMoneyValues). */
  moneyValue: { offset: 184, type: ValueType.U32 },
  state: { offset: 0, type: ValueType.U8 },
  player: { offset: 1, type: ValueType.U8 },
  size: { offset: 3, type: ValueType.U8 },
  houseIsMerged: { offset: 4, type: ValueType.U8 },
  houseSize: { offset: 5, type: ValueType.U8 },
  x: { offset: 6, type: ValueType.I16 },
  y: { offset: 8, type: ValueType.I16 },
  gridOffset: { offset: 12, type: ValueType.I32 },
  buildingType: { offset: 16, type: ValueType.I16 },
  subtype: { offset: 18, type: ValueType.I16 },
  housePopulation: { offset: 28, type: ValueType.I16 },
  /* Road network label (native roadNetworkId, byte 20) and kingdom access (KingdomAccess.c, roadAccess and failure ticks). */
  roadNetworkId: { offset: 20, type: ValueType.U8 },
  accessFailureTicks: { offset: 36, type: ValueType.U16 },
  immigrantWalkerId: { offset: 46, type: ValueType.I16 },
  /** Nonzero when the house carries the tax bonus (BuildingRecord byte 136). */
  taxBonus: { offset: 136, type: ValueType.U8 },
  taxCollectorService: { offset: 78, type: ValueType.U8 },
  houseTaxIncome: { offset: 140, type: ValueType.I32 },
  /* Labour: share, workers and houses covered (static asserts of building/BuildingRecord.h and city/Labor.c). */
  laborShare: { offset: 26, type: ValueType.I16 },
  numWorkers: { offset: 64, type: ValueType.I16 },
  housesCovered: { offset: 24, type: ValueType.I16 },
  prevPartBuildingId: { offset: 56, type: ValueType.I16 },
  /* Walker slot of the building and its spawn delay counter (BuildingRecord walkerId and walkerSpawnDelay). */
  walkerId: { offset: 42, type: ValueType.I16 },
  walkerSpawnDelay: { offset: 50, type: ValueType.U8 },
  resourceId: { offset: 67, type: ValueType.U8 },
  /* Houses: mood, crime, hunger and food variety (BuildingRecord, computed from the union layout). */
  houseSentiment: { offset: 194, type: ValueType.I8 },
  houseCrimeRisk: { offset: 228, type: ValueType.I32 },
  /* Storage yards: the first resource row of the scrolled orders list (same union as the house risks). */
  firstResourceRow: { offset: 224, type: ValueType.I32 },
  houseHungerMonths: { offset: 188, type: ValueType.U8 },
  houseFoodVariety: { offset: 127, type: ValueType.U8 },
  /* Houses: disease risks and access flags (static asserts of building/Demolition.c and building/Allocation.c). */
  houseMalariaRisk: { offset: 232, type: ValueType.I32 },
  housePlagueRisk: { offset: 252, type: ValueType.I32 },
  houseMortuaryAccess: { offset: 120, type: ValueType.U8 },
  housePhysicianAccess: { offset: 110, type: ValueType.U8 },
  houseDiseaseState: { offset: 135, type: ValueType.U8 },
  houseDiseaseCountdown: { offset: 240, type: ValueType.I32 },
  /* Houses: service access levels (BuildingRecord union at the house access block, offsets from building/BuildingRecord.h). */
  houseBoothAccess: { offset: 108, type: ValueType.U8 },
  houseBandstandAccess: { offset: 109, type: ValueType.U8 },
  housePavilionAccess: { offset: 111, type: ValueType.U8 },
  houseCourthouseAccess: { offset: 112, type: ValueType.U8 },
  houseSenetAccess: { offset: 113, type: ValueType.U8 },
  houseSchoolAccess: { offset: 114, type: ValueType.U8 },
  houseLibraryAccess: { offset: 115, type: ValueType.U8 },
  houseDentistAccess: { offset: 117, type: ValueType.U8 },
  houseApothecaryAccess: { offset: 118, type: ValueType.U8 },
  houseWaterService: { offset: 119, type: ValueType.U8 },
  houseGodAccess: { offset: 121, type: ValueType.U8, count: 5 },
  houseNoSpaceToExpand: { offset: 126, type: ValueType.U8 },
  houseEntertainment: { offset: 128, type: ValueType.I8 },
  houseEducationLevel: { offset: 129, type: ValueType.U8 },
  houseHealthLevel: { offset: 130, type: ValueType.U8 },
  houseGodCount: { offset: 131, type: ValueType.I8 },
  /** Show days of the juggler, musician and dancer of a venue (cityPhasesB.js stepEntertainment). */
  jugglerShowDays: { offset: 167, type: ValueType.U8 },
  musicianShowDays: { offset: 168, type: ValueType.U8 },
  dancerShowDays: { offset: 169, type: ValueType.U8 },
  templeUpgrade: { offset: 169, type: ValueType.U8 },
  /** Facing of a temple complex (native industryOrientation of the orientation union: top 0, right 2, bottom 4, left 6). */
  templeComplexOrientation: { offset: 170, type: ValueType.U8 },
  houseDevolveDelay: { offset: 132, type: ValueType.U8 },
  houseZooAccess: { offset: 134, type: ValueType.U8 },
  /* Houses: goods stock in the house union (beer, pottery, linen, jewelry) and the water and well flags of a house. */
  houseBeer: { offset: 100, type: ValueType.I16 },
  housePottery: { offset: 102, type: ValueType.I16 },
  houseLinen: { offset: 104, type: ValueType.I16 },
  houseJewelry: { offset: 106, type: ValueType.I16 },
  waterAccessState: { offset: 53, type: ValueType.U8 },
  /* The same byte read as the water access of wells, water supplies, lifts and docks (native farmWaterAccess). */
  farmWaterAccess: { offset: 53, type: ValueType.U8 },
  waterDependency: { offset: 54, type: ValueType.U8 },
  /* Water lifts, shrines and statues: the orientation byte of the record (native orientation union, waterLifts.js). */
  orientation: { offset: 170, type: ValueType.U8 },
  /* Ferry landings, docks and industry: the same byte as the orientation union, read by ferry routes (native
   * industryOrientation, a shore facing 0..3 of a landing; the route wants the opposite facing on the second one). */
  industryOrientation: { offset: 170, type: ValueType.U8 },
  /* Patrol cycle of a temple: the facing of its next priest patrol target (WalkerPatrolSetTarget). */
  walkerRoamDirection: { offset: 52, type: ValueType.U8 },
  hasWellAccess: { offset: 63, type: ValueType.U8 },
  /* Stock: house inventory and house food (12 and 8 WORD slots), granary food and granary stock (9 and 36 WORDs). */
  houseInventory: { offset: 84, type: ValueType.I16, count: 12 },
  houseFood: { offset: 84, type: ValueType.I16, count: 8 },
  granaryFood: { offset: 86, type: ValueType.I16, count: 9 },
  granaryResourceStored: { offset: 86, type: ValueType.I16, count: 36 },
  /* Bazaar stock: the market slots (resourceStock, from the same word as the granary stock), the word before them, the four
   * luxury demand timers (pottery, jewelry, linen, beer) and the market slot the buyer fetches (building/BuildingRecord.h). */
  resourceStock: { offset: 86, type: ValueType.I16, count: 36 },
  stockSlotNone: { offset: 84, type: ValueType.I16 },
  bazaarSupply: { offset: 158, type: ValueType.I16, count: 4 },
  bazaarFetchSlot: { offset: 172, type: ValueType.U8 },
  /* Second walker slot (static assert walkerId2 == 44), the second buyer or warehouseman slot (shipwrightBoatId == 182)
   * and the second market trader slot (traderWalkerId == 180, the union of farmLaborerId). */
  walkerId2: { offset: 44, type: ValueType.I16 },
  /* Ballista slot of a tower (static assert walkerId4 == 48). */
  walkerId4: { offset: 48, type: ValueType.I16 },
  shipwrightBoatId: { offset: 182, type: ValueType.I16 },
  traderWalkerId: { offset: 180, type: ValueType.I16 },
  /* Dock aliases of the same union members: busy ticks (jugglerShowDays), the three pushers and the docked boat; the
   * dock orientation is industryOrientation above. */
  dockBusyTicks: { offset: 167, type: ValueType.U8 },
  dockWalkerIds: { offset: 174, type: ValueType.I16, count: 3 },
  boatWalkerId: { offset: 180, type: ValueType.I16 },
  /* Granary road access, distance from the entry and the storage record of a granary. */
  hasRoadAccess: { offset: 68, type: ValueType.U8 },
  distanceFromEntry: { offset: 32, type: ValueType.I16 },
  storageId: { offset: 193, type: ValueType.U8 },
  /* Fire and collapse risk (BuildingRecord damageRisk, fireRisk, ruinTimer block; static layout of building/BuildingRecord.h). */
  damageRisk: { offset: 70, type: ValueType.I16 },
  fireRisk: { offset: 72, type: ValueType.I16 },
  ruinTimer: { offset: 74, type: ValueType.I16 },
  isFireProof: { offset: 76, type: ValueType.U8 },
  spawnWaitRandom: { offset: 77, type: ValueType.U8 },
  ruinHasPlague: { offset: 189, type: ValueType.U8 },
  demolitionMarked: { offset: 191, type: ValueType.U8 },
  /* Chain of multi-part buildings (static asserts of building/BuildingRecord.h). */
  nextPartBuildingId: { offset: 58, type: ValueType.I16 },
  /* The legion formation of a fort and its parade ground (BuildingRecord formationId). */
  formationId: { offset: 80, type: ValueType.I16 },
  /* Stock of an industry or storage part (static assert storedAmount == 60). */
  storedAmount: { offset: 60, type: ValueType.I16 },
  /* Second input stock and its resource model (static asserts secondaryInputStock == 204, secondaryResourceModel == 206). */
  secondaryInputStock: { offset: 204, type: ValueType.I16 },
  secondaryResourceModel: { offset: 206, type: ValueType.I16 },
  /* Venue plaza anchor grid offset, view orientation of the stage pair and plaza flag (static asserts venueGridOffset == 208, venueOrientation == 212, venueHasPlaza == 216). */
  venueGridOffset: { offset: 208, type: ValueType.U32 },
  venueOrientation: { offset: 212, type: ValueType.I32 },
  venueHasPlaza: { offset: 216, type: ValueType.I32 },
  /* Farm and industry progress share one WORD (native union; static assert farmProgress == 84). */
  farmProgress: { offset: 84, type: ValueType.I16 },
  /* Abu Simbel stage counter of the root and the sun temple picture variant (static asserts abuSimbelStage == 84 in
     monuments/BaseProgress.c and sunTempleVariant == 84 in monuments/ConstructionLive.c, separate union members). */
  abuSimbelStage: { offset: 84, type: ValueType.I32 },
  sunTempleVariant: { offset: 84, type: ValueType.I32 },
  /* Farm workers and industry pauses (static asserts assignedWalkerCount == 166, farmLaborDays == 167, farmLaborerId == 180). */
  assignedWalkerCount: { offset: 166, type: ValueType.U8 },
  farmLaborDays: { offset: 167, type: ValueType.U8 },
  industryPauseDays: { offset: 169, type: ValueType.U8 },
  industryCurseDays: { offset: 173, type: ValueType.U8 },
  farmLaborerId: { offset: 180, type: ValueType.I16 },
  /* Shipwright boat order (union with farmLaborerId, static assert boatOrder == 180) and the monument stage (static assert monumentStage == 88). */
  boatOrder: { offset: 180, type: ValueType.I16 },
  monumentStage: { offset: 88, type: ValueType.I32 },
  /* Pyramid part fields (static asserts pyramidSizeVariant == 84, pyramidWorkPhase == 85, pyramidWorkColumn == 86, pyramidWorkRow == 87,
     monumentStage == 88 with its byte view, pyramidWorkerId == 100, monumentRemainingBlocks == 200). */
  pyramidSizeVariant: { offset: 84, type: ValueType.U8 },
  pyramidWorkPhase: { offset: 85, type: ValueType.U8 },
  pyramidWorkColumn: { offset: 86, type: ValueType.U8 },
  pyramidWorkRow: { offset: 87, type: ValueType.U8 },
  pyramidTargetLayers: { offset: 88, type: ValueType.U8 },
  pyramidRamp1Height: { offset: 89, type: ValueType.U8 },
  pyramidRamp2Height: { offset: 90, type: ValueType.U8 },
  pyramidPrepMask: { offset: 91, type: ValueType.U8 },
  pyramidWorkerId: { offset: 100, type: ValueType.I16 },
  /* Ramp work positions and picture of a pyramid part (native pyramidWorkerXA/YA/XB/YB at 92 to 98 and pyramidWorkerImage at 104, written by PyramidUpdatePieceImage, read by the part draw). */
  pyramidWorkerXA: { offset: 92, type: ValueType.I16 },
  pyramidWorkerYA: { offset: 94, type: ValueType.I16 },
  pyramidWorkerXB: { offset: 96, type: ValueType.I16 },
  pyramidWorkerYB: { offset: 98, type: ValueType.I16 },
  pyramidWorkerImage: { offset: 104, type: ValueType.U32 },
  monumentRemainingBlocks: { offset: 200, type: ValueType.I16 },
  /* Royal tomb part (static asserts complexProgressFlags == 100, royalTombChamberKind == 104, royalTombNeighbourOffsets == 108, royalTombRemainingWork == 132, royalTombView == 144; BuildingRecord.h order: progress, take-workers flag, chamber kind, view, completed image, stock, closed image). */
  royalTombProgress: { offset: 96, type: ValueType.I32 },
  tombCanTakeWorkers: { offset: 100, type: ValueType.I32 },
  /* Monument progress flags of a complex root (static assert complexProgressFlags == 100, game/monuments/MausoleumImages.c). */
  complexProgressFlags: { offset: 100, type: ValueType.I32 },
  royalTombChamberKind: { offset: 104, type: ValueType.I32 },
  /* Monument anchor (BuildingRecord originX, originY, mausoleumOrientation): read by the mission records of a finished mission. */
  originX: { offset: 104, type: ValueType.I32 },
  originY: { offset: 108, type: ValueType.I32 },
  mausoleumOrientation: { offset: 112, type: ValueType.U32 },
  royalTombNeighbourOffsets: { offset: 108, type: ValueType.I32, count: 6 },
  royalTombRemainingWork: { offset: 132, type: ValueType.I32, count: 3 },
  royalTombView: { offset: 144, type: ValueType.U32 },
  royalTombCompletedImage: { offset: 148, type: ValueType.U8 },
  royalTombClosedImage: { offset: 156, type: ValueType.U8 },
  /* Flood and disease distances (static asserts marshDistance == 248, waterDistance == 244; housePlagueDistance follows houseMalariaRisk). */
  housePlagueDistance: { offset: 236, type: ValueType.I32 },
  waterDistance: { offset: 244, type: ValueType.I32 },
  marshDistance: { offset: 248, type: ValueType.I32 },
  /* Fields of the native record the port reads and writes by name (offsets of game/building/BuildingRecord.h); a name at
     the offset and type of an earlier field is its union alias (linkRecordAliases). */
  housePopulationRoom: { offset: 30, type: ValueType.I16 },
  houseHighestPopulation: { offset: 34, type: ValueType.I16 },
  roadAccessX: { offset: 38, type: ValueType.I16 },
  roadAccessY: { offset: 40, type: ValueType.I16 },
  laborCategory: { offset: 66, type: ValueType.U8 },
  houseStockBeforeInventory: { offset: 82, type: ValueType.I16 },
  monumentWorkerId: { offset: 92, type: ValueType.I32 },
  monumentIsRoot: { offset: 96, type: ValueType.I32 },
  abuSimbelBuiltParts: { offset: 97, type: ValueType.U8, count: 12 },
  wharfCatches: { offset: 100, type: ValueType.I16 },
  complexCompletionShown: { offset: 104, type: ValueType.U8 },
  mausoleumCompletionShown: { offset: 116, type: ValueType.U8 },
  pyramidCompletionShown: { offset: 128, type: ValueType.U8 },
  houseEvolveText: { offset: 133, type: ValueType.U8 },
  royalTombStock: { offset: 152, type: ValueType.I32 },
  royalTombCompletionShown: { offset: 157, type: ValueType.U8 },
  bazaarPotterySupply: { offset: 158, type: ValueType.I16 },
  bazaarJewelrySupply: { offset: 160, type: ValueType.I16 },
  bazaarLinenSupply: { offset: 162, type: ValueType.I16 },
  bazaarBeerSupply: { offset: 164, type: ValueType.I16 },
  activeShowCount: { offset: 166, type: ValueType.U8 },
  monumentLaborDays: { offset: 168, type: ValueType.U8 },
  thirdStorageWalkerId: { offset: 182, type: ValueType.I16 },
  houseDesirability: { offset: 190, type: ValueType.I8 },
  problemFlag: { offset: 195, type: ValueType.U8 },
  repairQueueId: { offset: 203, type: ValueType.U8 },
  problemOverlayFlags: { offset: 256, type: ValueType.I32 },
  destinationWalkerCount: { offset: 260, type: ValueType.I16 },
  destinationPayloadTotal: { offset: 262, type: ValueType.I16 },
  /* Water flag of a placed building (BuildingRecord hasWaterNearby). */
  hasWaterNearby: { offset: 192, type: ValueType.U8 },
});

/** WalkerRecord fields used by the port. */
export const WalkerField = Object.freeze({
  type: { offset: 10, type: ValueType.U8 },
  /* Resource the walker carries or serves, and its phrase id (WalkerRecord resourceId and phraseId; the window shows the phrase). */
  resourceId: { offset: 11, type: ValueType.U8 },
  phraseId: { offset: 125, type: ValueType.U8 },
  /* Advisor the phrase points to (WalkerRecord phraseGroup). */
  phraseGroup: { offset: 305, type: ValueType.U8 },
  /* Creation fields of WalkerCreate: friendly flag, phrase counters, name id and group (WalkerNameSet), request event id. */
  isFriendly: { offset: 13, type: ValueType.U8 },
  phraseCounter: { offset: 124, type: ValueType.U8 },
  phraseCityCounter: { offset: 126, type: ValueType.U8 },
  nameId: { offset: 112, type: ValueType.I16 },
  nameGroup: { offset: 152, type: ValueType.I32 },
  requestEventId: { offset: 306, type: ValueType.I16 },
  /* Index of the trader record of a caravan leader or trade ship (WalkerRecord traderRecordId, after the phrase bytes). */
  traderRecordId: { offset: 127, type: ValueType.U8 },
  state: { offset: 14, type: ValueType.U8 },
  owner: { offset: 15, type: ValueType.U8 },
  direction: { offset: 17, type: ValueType.U8 },
  x: { offset: 20, type: ValueType.I16 },
  y: { offset: 22, type: ValueType.I16 },
  previousX: { offset: 24, type: ValueType.I16 },
  previousY: { offset: 26, type: ValueType.I16 },
  /** Grid index of the walker's tile (map x and y are relative to the map's start in the grid). */
  gridOffset: { offset: 32, type: ValueType.I32 },
  destinationX: { offset: 36, type: ValueType.I16 },
  destinationY: { offset: 38, type: ValueType.I16 },
  destinationGridOffset: { offset: 40, type: ValueType.I32 },
  actionState: { offset: 56, type: ValueType.U8 },
  /* Source tile (static assert sourceX == 44) of the walkers. */
  sourceX: { offset: 44, type: ValueType.I16 },
  sourceY: { offset: 46, type: ValueType.I16 },
  /* Bazaar buyer: sources visited, the market slots it fetches, the sources it stopped at and the amounts loaded
   * (static asserts carriedGoods == 156, buyerAmounts == 188 of commerce/BuyerLoad.c and BuyerDispatch.c). */
  buyerSourceCount: { offset: 147, type: ValueType.U8 },
  carriedGoods: { offset: 156, type: ValueType.I32, count: 4 },
  buyerSources: { offset: 172, type: ValueType.I32, count: 4 },
  buyerAmounts: { offset: 188, type: ValueType.I32, count: 4 },
  /* Image and movement state (walker/WalkerRecord.h; the walker layer reads these native names). */
  animationFrame: { offset: 1, type: ValueType.U8 },
  /* A warship on kingdom service (WalkerRecord kingdomService; the navy advisor toggles it). */
  kingdomService: { offset: 2, type: ValueType.U8 },
  imageId: { offset: 4, type: ValueType.I32 },
  useCrossCountry: { offset: 12, type: ValueType.U8 },
  previousDirection: { offset: 18, type: ValueType.U8 },
  routeProgress: { offset: 60, type: ValueType.I16 },
  routeLength: { offset: 62, type: ValueType.I16 },
  /* Ticks a cross-country walker stays raised over a building tile (native crossCountryTerrainTimer). */
  crossCountryTerrainTimer: { offset: 64, type: ValueType.U8 },
  progressOnTile: { offset: 57, type: ValueType.I8 },
  /* Home building (WalkerRecord buildingId), wait counter and speed phase (WalkerSpeedScheduleLive). */
  buildingId: { offset: 90, type: ValueType.I16 },
  /* Target building and entertainment or destination building of the walker (WalkerRecord targetBuildingId and its union). */
  targetBuildingId: { offset: 92, type: ValueType.I16 },
  entertainmentBuildingId: { offset: 94, type: ValueType.I16 },
  waitTicks: { offset: 54, type: ValueType.I16 },
  speedPhase: { offset: 352, type: ValueType.U8 },
  isOnRoad: { offset: 65, type: ValueType.U8 },
  /* Roaming state of the service walkers (WalkerRecord.h roam fields). */
  maxRoamLength: { offset: 66, type: ValueType.I16 },
  roamLength: { offset: 68, type: ValueType.I16 },
  roamChoseDestination: { offset: 70, type: ValueType.U8 },
  roamRandomCounter: { offset: 71, type: ValueType.U8 },
  roamTurnDirection: { offset: 72, type: ValueType.U8 },
  roamTicksUntilTurn: { offset: 73, type: ValueType.U8 },
  crossCountryX: { offset: 74, type: ValueType.I16 },
  crossCountryY: { offset: 76, type: ValueType.I16 },
  currentHeight: { offset: 120, type: ValueType.U8 },
  /** Cart offset pair: cartOffsetX and cartOffsetY (signed bytes). */
  cartOffset: { offset: 108, type: ValueType.I8, count: 2 },
  cartImageId: { offset: 384, type: ValueType.I32 },
  /* Melee fields (walker/WalkerRecord.h; the offsets are asserted in the native SoldierTickLive.c and SpearLive.c). */
  actionStateBeforeWait: { offset: 16, type: ValueType.U8 },
  attackDirection: { offset: 19, type: ValueType.U8 },
  damage: { offset: 29, type: ValueType.U8 },
  formationIndex: { offset: 96, type: ValueType.I16 },
  /* Roster slot in the formation and the at-rest flag (WalkerRecord indexInFormation and formationAtRest; FormationCalculateFigures). */
  indexInFormation: { offset: 98, type: ValueType.U8 },
  formationAtRest: { offset: 99, type: ValueType.U8 },
  combatDelay: { offset: 106, type: ValueType.U8 },
  /* Highest risk or need a service walker saw (WalkerRecord serviceMetric; the walker phrase reads it). */
  serviceMetric: { offset: 102, type: ValueType.U8 },
  attackerCount: { offset: 139, type: ValueType.U8 },
  firstAttackerId: { offset: 140, type: ValueType.I16 },
  secondAttackerId: { offset: 142, type: ValueType.I16 },
  opponentId: { offset: 144, type: ValueType.I16 },
  /* Projectile fields (WalkerRecord missileDamage, targetWalkerId, targetedByWalkerId and the sequence pair). */
  missileDamage: { offset: 28, type: ValueType.U8 },
  targetWalkerId: { offset: 130, type: ValueType.I16 },
  targetedByWalkerId: { offset: 132, type: ValueType.I16 },
  createdSequence: { offset: 134, type: ValueType.I16 },
  targetWalkerCreatedSequence: { offset: 136, type: ValueType.I16 },
  /* Monument travel of the stone masons, bricklayers and laborers on a pyramid (WalkerRecord monumentFromBuilding to
   * monumentTravelLength share their bytes with the cross-country pair and target; monumentWalkMode is also pyramidWalkMode). */
  monumentFromBuilding: { offset: 74, type: ValueType.I16 },
  monumentFromPosition: { offset: 76, type: ValueType.I16 },
  monumentToBuilding: { offset: 78, type: ValueType.I16 },
  monumentToPosition: { offset: 80, type: ValueType.I16 },
  monumentTravelProgress: { offset: 82, type: ValueType.I16 },
  monumentTravelLength: { offset: 84, type: ValueType.I16 },
  monumentWalkMode: { offset: 288, type: ValueType.I16 },
  /* Ferry path record of a ferry boat (WalkerRecord ferryPathId, which shares its bytes with formationId and childGroupId). */
  ferryPathId: { offset: 284, type: ValueType.I32 },
  /* Ghost flag, partner walker, terrain use, carried stock index and retry count (WalkerRecord isGhost, leadingWalkerId,
   * terrainUsage, carrierStockIndex and retryCount). */
  isGhost: { offset: 101, type: ValueType.U8 },
  leadingWalkerId: { offset: 104, type: ValueType.I16 },
  terrainUsage: { offset: 114, type: ValueType.U8 },
  carrierStockIndex: { offset: 122, type: ValueType.U8 },
  retryCount: { offset: 340, type: ValueType.U8 },
  /* Animal fields: the hunter lodge link, the frame counters and the idle wait units (WalkerRecord hunterBuildingId,
   framesPerImage, frameTick and animalRestUnits). */
  hunterBuildingId: { offset: 312, type: ValueType.I32 },
  framesPerImage: { offset: 324, type: ValueType.I32 },
  frameTick: { offset: 328, type: ValueType.I32 },
  animalRestUnits: { offset: 98, type: ValueType.U8 },
  /* Ticks an alerted animal stays alert (WalkerRecord alertTicks). */
  alertTicks: { offset: 146, type: ValueType.U8 },
  /* Tile chain (native WalkerRecord nextWalkerIdOnSameTile, tileChainOrdinal; walker/TileChain.c), the bridge height
   * ramp of a follower (heightAdjustedTicks, targetHeight), the carried load, the route slot and the laborer cycle. */
  nextWalkerIdOnSameTile: { offset: 8, type: ValueType.I16 },
  tileChainOrdinal: { offset: 138, type: ValueType.U8 },
  heightAdjustedTicks: { offset: 119, type: ValueType.U8 },
  targetHeight: { offset: 121, type: ValueType.U8 },
  carriedAmount: { offset: 116, type: ValueType.U16 },
  /* Trader fields (WalkerRecord tradeCityId, tradeLoadsHeld, shipImportBalance over the carried load, dockWaitTicks). */
  tradeCityId: { offset: 110, type: ValueType.U8 },
  tradeLoadsHeld: { offset: 111, type: ValueType.U8 },
  shipImportBalance: { offset: 116, type: ValueType.I16 },
  dockWaitTicks: { offset: 123, type: ValueType.U8 },
  slotLinkId: { offset: 58, type: ValueType.I16 },
  laborerCycle: { offset: 107, type: ValueType.U8 },
  /* Combat, ship, projectile, march and migrant fields of the same record; several share their bytes with a field above, as in the native unions. */
  alternativeLocationIndex: { offset: 0, type: ValueType.U8 },
  skipNextMove: { offset: 3, type: ValueType.U8 },
  formationPositionX: { offset: 48, type: ValueType.I16 },
  shipLandingX: { offset: 48, type: ValueType.I16 },
  formationPositionY: { offset: 50, type: ValueType.I16 },
  shipLandingY: { offset: 50, type: ValueType.I16 },
  /* Straight-line flight of a projectile or a dust cloud (WalkerRecord crossCountrySetup, over the monument travel bytes). */
  crossCountryError: { offset: 86, type: ValueType.I16 },
  crossCountryAxis: { offset: 88, type: ValueType.U8 },
  crossCountrySpeedMultiplier: { offset: 89, type: ValueType.U8 },
  /* The setup is a view over the fields above and the monument travel fields it shares its bytes with (the native union). */
  crossCountrySetup: { group: {
    targetX: "monumentToBuilding", targetY: "monumentToPosition", deltaX: "monumentTravelProgress",
    deltaY: "monumentTravelLength", error: "crossCountryError", axis: "crossCountryAxis",
    speedMultiplier: "crossCountrySpeedMultiplier",
  } },
  ownerWalkerId: { offset: 90, type: ValueType.I16 },
  criminalTargetId: { offset: 94, type: ValueType.I16 },
  destinationBuildingId: { offset: 94, type: ValueType.I16 },
  hunterPreyId: { offset: 94, type: ValueType.I16 },
  displacedPeople: { offset: 100, type: ValueType.U8 },
  hasSail: { offset: 102, type: ValueType.U8 },
  waitReason: { offset: 102, type: ValueType.U8 },
  attackImageOffset: { offset: 106, type: ValueType.U8 },
  attackTimer: { offset: 107, type: ValueType.U8 },
  cartOffsetX: { offset: 108, type: ValueType.I8 },
  cartOffsetY: { offset: 109, type: ValueType.I8 },
  isBoat: { offset: 118, type: ValueType.U8 },
  waitTicksNextTarget: { offset: 128, type: ValueType.U8 },
  fishingRestTicks: { offset: 146, type: ValueType.U8 },
  shipFormationId: { offset: 146, type: ValueType.U8 },
  shipRerouteTicks: { offset: 146, type: ValueType.U8 },
  formationId: { offset: 284, type: ValueType.I32 },
  unusedCombatCell: { offset: 292, type: ValueType.I32 },
  hitPoints: { offset: 296, type: ValueType.I32 },
  maximumHitPoints: { offset: 300, type: ValueType.I32 },
  hasLegionAboard: { offset: 304, type: ValueType.U8 },
  marchTilesMoved: { offset: 308, type: ValueType.I32 },
  /* The four pace bytes, counted as one number (NavigationLive2.c Tick). */
  paceTicks: { offset: 312, type: ValueType.I32 },
  marchLastX: { offset: 316, type: ValueType.I32 },
  movementSpeed: { offset: 316, type: ValueType.I32 },
  fastRunTileLimit: { offset: 320, type: ValueType.I32 },
  marchLastY: { offset: 320, type: ValueType.I32 },
  savedSourceX: { offset: 332, type: ValueType.I16 },
  savedSourceY: { offset: 334, type: ValueType.I16 },
  combatAttack: { offset: 336, type: ValueType.I32 },
  movementPhase: { offset: 340, type: ValueType.U8 },
  combatAttackBonus: { offset: 344, type: ValueType.I32 },
  shipOrder: { offset: 348, type: ValueType.I32 },
  festivalWaitTicks: { offset: 356, type: ValueType.I32 },
  ramCooldownTicks: { offset: 356, type: ValueType.I32 },
  /* Troops aboard an invasion ship: soldiers, invasion number, enemy kind, attack target and scenario event (WalkerRecord
   * invasionSoldiers, invasionSequence, invasionNation, invasionFormationParam and invasionEventId). */
  invasionSoldiers: { offset: 364, type: ValueType.I32 },
  invasionSequence: { offset: 368, type: ValueType.I32 },
  invasionNation: { offset: 372, type: ValueType.I32 },
  invasionFormationParam: { offset: 376, type: ValueType.I32 },
  invasionEventId: { offset: 380, type: ValueType.I32 },
});

/**
 * Byte size of one stored value of the given type.
 * @param {string} type a ValueType entry
 * @returns {number} size in bytes
 */
function elementSize(type) {
  if (type === ValueType.U8 || type === ValueType.I8) return 1;
  if (type === ValueType.I16 || type === ValueType.U16) return 2;
  return 4;
}

/**
 * Reads one stored value from a record.
 * @param {DataView} view view over the whole section
 * @param {number} at byte offset of the record start in the view
 * @param {{offset:number,type:string}} spec field layout
 * @returns {number} the decoded value
 */
function readValue(view, at, spec) {
  const pos = at + spec.offset;
  switch (spec.type) {
    case ValueType.U8: return view.getUint8(pos);
    case ValueType.I8: return view.getInt8(pos);
    case ValueType.I16: return view.getInt16(pos, true);
    case ValueType.U16: return view.getUint16(pos, true);
    case ValueType.I32: return view.getInt32(pos, true);
    case ValueType.U32: return view.getUint32(pos, true);
    default: throw new RangeError(`unknown value type ${spec.type}`);
  }
}

/** Building and walker records the simulation filled with zeros since the load (noteClearedRecord). */
const clearedRecords = new WeakSet();

/**
 * Notes that a record was filled with zeros as a whole (native BuildingDelete and WalkerDelete), so that the save writer
 * starts from zeros for it and not from the bytes the loaded file held in its slot.
 * @param {Object} record live record
 * @returns {void}
 */
export function noteClearedRecord(record) {
  clearedRecords.add(record);
}

/**
 * Tells whether a record was filled with zeros since the load.
 * @param {Object} record live record
 * @returns {boolean} true when the loaded bytes of its slot are gone
 */
export function isClearedRecord(record) {
  return clearedRecords.has(record);
}

/**
 * Copies a record with its own arrays, so that a later clearing of the record leaves the copy alone (the undo keeps whole records).
 * @param {Object} record live record
 * @returns {Object} the copy
 */
export function copyRecord(record) {
  const copy = { ...record };
  for (const key of Object.keys(copy)) if (Array.isArray(copy[key])) copy[key] = copy[key].slice();
  if (clearedRecords.has(record)) clearedRecords.add(copy);
  return copy;
}

/** Alias links of each layout, cached (layoutAliases). */
const aliasLinks = new WeakMap();

/**
 * Scalar fields that are one element of an array field: the luxury goods of a house are inventory slots 8 to 11, and the
 * four walkers of a venue (named after the bazaar timers) are the four supply words.
 */
const ELEMENT_ALIASES = Object.freeze({
  houseBeer: ["houseInventory", 8], housePottery: ["houseInventory", 9],
  houseLinen: ["houseInventory", 10], houseJewelry: ["houseInventory", 11],
  bazaarPotterySupply: ["bazaarSupply", 0], bazaarJewelrySupply: ["bazaarSupply", 1],
  bazaarLinenSupply: ["bazaarSupply", 2], bazaarBeerSupply: ["bazaarSupply", 3],
  cartOffsetX: ["cartOffset", 0], cartOffsetY: ["cartOffset", 1],
});

/**
 * Stored value of a number under a value type (the signed or unsigned reading of the same bytes).
 * @param {number|undefined} value any integer, undefined while the field is unset
 * @param {string} type a ValueType entry
 * @returns {number|undefined} the value as the type reads it
 */
function valueAs(value, type) {
  if (value === undefined || value === null) return value;
  switch (type) {
    case ValueType.U8: return value & 255;
    case ValueType.I8: return (value << 24) >> 24;
    case ValueType.I16: return (value << 16) >> 16;
    case ValueType.U16: return value & 65535;
    case ValueType.I32: return value | 0;
    default: return value >>> 0;
  }
}

/**
 * Returns the alias links of a record layout (the native record has one union member there): every later scalar field with
 * the offset and width of an earlier one, every array that starts at the offset of a longer array of its type, and the
 * element aliases. The longest array of an offset is the primary one.
 * @param {Object} layout named field layout
 * @returns {Array<{alias: string, primary: string, kind: string, count?: number, index?: number, type?: string, length?: number}>}
 *   the links; kind is scalar, array (the same array), part (its first count elements) or element
 */
function layoutAliases(layout) {
  let links = aliasLinks.get(layout);
  if (links) return links;
  links = [];
  const first = new Map();
  const arrays = new Map();
  for (const [name, spec] of Object.entries(layout)) {
    if (spec.fields || spec.group) continue;
    if (spec.count) {
      const key = `${spec.offset}:${spec.type}`;
      if (!arrays.has(key)) arrays.set(key, []);
      arrays.get(key).push(name);
      continue;
    }
    const element = ELEMENT_ALIASES[name];
    if (element && layout[element[0]]?.count) {
      links.push({ alias: name, primary: element[0], kind: "element", index: element[1], length: layout[element[0]].count });
    }
    const key = `${spec.offset}:${elementSize(spec.type)}`;
    if (first.has(key)) {
      const primary = first.get(key);
      const differs = layout[primary].type !== spec.type;
      links.push({ alias: name, primary, kind: "scalar", type: differs ? spec.type : undefined, primaryType: layout[primary].type });
    } else {
      first.set(key, name);
    }
  }
  for (const names of arrays.values()) {
    const primary = names.reduce((best, name) => (layout[name].count > layout[best].count ? name : best));
    for (const name of names) {
      if (name === primary) continue;
      const count = layout[name].count;
      links.push({ alias: name, primary, count, length: layout[primary].count, kind: count === layout[primary].count ? "array" : "part" });
    }
  }
  aliasLinks.set(layout, links);
  return links;
}

/**
 * Accessors of one alias link; every accessor reads and writes the primary field of its own record.
 * @param {Object} link a link of layoutAliases
 * @returns {{get: function(): *, set: function(*): void}} the property accessors
 */
function aliasAccessors({ primary, kind, count, index, type, primaryType, length }) {
  if (kind === "element") {
    return {
      get() { return this[primary]?.[index]; },
      set(value) { (this[primary] ??= new Array(length).fill(0))[index] = value; },
    };
  }
  if (kind === "part") {
    return {
      get() { return this[primary]?.slice(0, count); },
      set(values) {
        this[primary] ??= new Array(length).fill(0);
        for (let i = 0; i < count; i += 1) this[primary][i] = values?.[i] ?? 0;
      },
    };
  }
  if (type) {
    return {
      get() { return valueAs(this[primary], type); },
      set(value) { this[primary] = valueAs(value, primaryType); },
    };
  }
  return {
    get() { return this[primary]; },
    set(value) { this[primary] = value; },
  };
}

/**
 * Links the union aliases of a record (native union members share their bytes): each alias name reads and writes the
 * first field of its offset, so a value set through either name is the one the other name and the save writer see.
 * A value the alias holds before linking is kept when the primary field has none.
 * @param {Object} record live record (alias properties become accessors)
 * @param {Object} layout named field layout of the record
 * @returns {Object} the same record
 */
export function linkRecordAliases(record, layout) {
  for (const [name, spec] of Object.entries(layout)) {
    if (spec.group) linkGroup(record, name, spec.group);
  }
  for (const link of layoutAliases(layout)) {
    const own = Object.getOwnPropertyDescriptor(record, link.alias);
    if (own && own.get) continue;
    const descriptor = aliasDescriptor(link);
    if (own && own.value !== undefined) {
      const held = link.kind === "element" ? record[link.primary]?.[link.index] : record[link.primary];
      if (held === undefined || held === 0) descriptor.set.call(record, own.value);
    }
    Object.defineProperty(record, link.alias, descriptor);
  }
  return record;
}

/**
 * Property descriptor of one alias link, built once and shared by every record of the layout.
 * @param {Object} link a link of layoutAliases
 * @returns {PropertyDescriptor} enumerable accessor descriptor
 */
function aliasDescriptor(link) {
  link.descriptor ??= { ...aliasAccessors(link), enumerable: true, configurable: true };
  return link.descriptor;
}

/** Shared shape of the decoded records of each layout, cached (tableShape). */
const tableShapes = new WeakMap();

/**
 * Shape of the records of one table: a prototype that holds the alias and group accessors once for all records, and the
 * layout of the fields each record stores itself. An alias reads and writes the primary field of its own record.
 * @param {Object} layout named field layout
 * @returns {{prototype: Object, stored: Object}} the shared prototype and the layout without the alias fields
 */
function tableShape(layout) {
  let shape = tableShapes.get(layout);
  if (shape) return shape;
  const prototype = {};
  const stored = { ...layout };
  for (const link of layoutAliases(layout)) {
    Object.defineProperty(prototype, link.alias, aliasDescriptor(link));
    delete stored[link.alias];
  }
  for (const [name, spec] of Object.entries(layout)) {
    if (!spec.group) continue;
    // A group is linked to its record on the first use.
    Object.defineProperty(prototype, name, {
      get() { linkGroup(this, name, spec.group); return this[name]; },
      set(value) { linkGroup(this, name, spec.group); this[name] = value; },
      enumerable: false, configurable: true,
    });
    delete stored[name];
  }
  shape = { prototype, stored };
  tableShapes.set(layout, shape);
  return shape;
}

/**
 * Copies the field values of an all-zero record; the arrays and sub-records of the copy are its own.
 * @param {Object} blank decoded all-zero record
 * @param {string[]} lists names of its array fields
 * @param {Object} prototype shared prototype of the table
 * @returns {Object} the new record
 */
function copyBlankRecord(blank, lists, prototype) {
  const record = { __proto__: prototype, ...blank };
  for (const name of lists) record[name] = blank[name].map((value) => (typeof value === "object" ? { ...value } : value));
  return record;
}

/**
 * Defines a group field of a record: an object whose members read and write other fields of the same record (a native
 * struct that lies over those fields in a union). Assigning an object to the group copies its members.
 * @param {Object} record decoded or created record
 * @param {string} name group field name
 * @param {Object<string,string>} members record field name by member name
 * @returns {void}
 */
function linkGroup(record, name, members) {
  const own = Object.getOwnPropertyDescriptor(record, name);
  if (own && own.get) return;
  const view = {};
  for (const [member, field] of Object.entries(members)) {
    Object.defineProperty(view, member, {
      get() { return record[field]; },
      set(value) { record[field] = value; },
      enumerable: true,
    });
  }
  const held = own?.value;
  Object.defineProperty(record, name, {
    get() { return view; },
    set(value) { if (value) for (const member of Object.keys(members)) if (value[member] !== undefined) view[member] = value[member]; },
    enumerable: false, configurable: true,
  });
  if (held) record[name] = held;
}

/** Field entries of each layout, listed once. */
const layoutEntries = new WeakMap();

/**
 * Decodes the named fields of one record. A spec with `fields` and `stride` (and `count`) decodes
 * an array of sub-records, each read with `fields` relative to its own start (used for LaborCategory).
 * @param {DataView} view section view
 * @param {number} at record start in the view
 * @param {Object<string,{offset:number,type?:string,count?:number,stride?:number,fields?:Object}>} layout named field layout
 * @param {Object} [out] object that receives the fields
 * @returns {Object<string,number|number[]|Object[]>} plain object with one entry per field
 */
export function decodeRecord(view, at, layout, out = {}) {
  let entries = layoutEntries.get(layout);
  if (!entries) layoutEntries.set(layout, entries = Object.entries(layout));
  for (let e = 0; e < entries.length; e += 1) {
    const name = entries[e][0];
    const spec = entries[e][1];
    if (spec.group) continue;
    if (spec.fields) {
      out[name] = Array.from({ length: spec.count }, (_, i) => decodeRecord(view, at + spec.offset + i * spec.stride, spec.fields));
    } else if (spec.count) {
      const size = elementSize(spec.type);
      out[name] = Array.from({ length: spec.count }, (_, i) => readValue(view, at + i * size, spec));
    } else {
      out[name] = readValue(view, at, spec);
    }
  }
  return out;
}

/**
 * Writes one named field of a record back into its bytes (for round-trip tests and later writers).
 * @param {DataView} view section view
 * @param {number} at record start in the view
 * @param {{offset:number,type:string}} spec field layout
 * @param {number} value new value
 */
export function writeValue(view, at, spec, value) {
  const pos = at + spec.offset;
  switch (spec.type) {
    case ValueType.U8: view.setUint8(pos, value); break;
    case ValueType.I8: view.setInt8(pos, value); break;
    case ValueType.I16: view.setInt16(pos, value, true); break;
    case ValueType.U16: view.setUint16(pos, value, true); break;
    case ValueType.I32: view.setInt32(pos, value, true); break;
    case ValueType.U32: view.setUint32(pos, value >>> 0, true); break;
    default: throw new RangeError(`unknown value type ${spec.type}`);
  }
}

/**
 * A record that lives in bytes: every stored field reads and writes its place in the view, a list field reads and writes
 * its elements, and a group reads and writes its member fields. Used where the native code addresses memory as a record
 * that no table of this port holds.
 * @param {DataView} view bytes that hold the record
 * @param {number} at record start in the view
 * @param {Object<string,{offset?:number,type?:string,count?:number,group?:Object}>} layout named field layout without sub-records
 * @returns {Object} live record over the bytes
 */
export function recordOverBytes(view, at, layout) {
  const record = {};
  for (const [name, spec] of Object.entries(layout)) {
    if (spec.group) continue;
    if (spec.count) {
      const size = elementSize(spec.type);
      const list = { length: spec.count };
      for (let i = 0; i < spec.count; i += 1) {
        Object.defineProperty(list, i, {
          get() { return readValue(view, at + i * size, spec); },
          set(value) { writeValue(view, at + i * size, spec, value); },
          enumerable: true,
        });
      }
      Object.defineProperty(record, name, { value: list, enumerable: true });
    } else {
      Object.defineProperty(record, name, {
        get() { return readValue(view, at, spec); },
        set(value) { writeValue(view, at, spec, value); },
        enumerable: true,
      });
    }
  }
  for (const [name, spec] of Object.entries(layout)) {
    if (spec.group) linkGroup(record, name, spec.group);
  }
  return record;
}

/**
 * Returns a DataView over a decoded section's bytes.
 * @param {{data:Uint8Array}|undefined} section a section from parseSaveGame
 * @returns {DataView|null} view, or null when the section is missing
 */
function viewOf(section) {
  if (!section) return null;
  return new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
}

/**
 * Reads the first little-endian int32 of a section, or 0 when the section is missing.
 * Used for the year, which is negative before year 0 (the game counts years B.C. as negatives).
 * @param {{data:Uint8Array}|undefined} section a plain 4-byte section
 * @returns {number} the stored value
 */
function firstI32(section) {
  const view = viewOf(section);
  return view && view.byteLength >= 4 ? view.getInt32(0, true) : 0;
}

/**
 * Reads the first little-endian u32 of a section, or 0 when the section is missing.
 * @param {{data:Uint8Array}|undefined} section a plain 4-byte section
 * @returns {number} the stored value
 */
function firstU32(section) {
  const view = viewOf(section);
  return view && view.byteLength >= 4 ? view.getUint32(0, true) : 0;
}

/**
 * Reads the route slot owners (one signed word per slot) of a saved game.
 * @param {{data: Uint8Array}|undefined} section routeWalkerIds chunk
 * @returns {Int16Array|undefined} owner walker id per slot, or undefined when the chunk is missing
 */
function loadRouteOwners(section) {
  if (!section) return undefined;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  return Int16Array.from({ length: section.data.length >> 1 }, (_, slot) => view.getInt16(slot * 2, true));
}

/**
 * Reads the view bookmarks (a tile and an unused word per bookmark; -1 is unset) of a saved game.
 * @param {{data: Uint8Array}|undefined} section cityBookmarks chunk
 * @returns {Int32Array} the eight words
 */
function loadBookmarks(section) {
  const words = new Int32Array(BOOKMARK_WORDS).fill(-1);
  if (!section) return words;
  const view = new DataView(section.data.buffer, section.data.byteOffset, section.data.byteLength);
  for (let index = 0; index < Math.min(words.length, section.data.length >> 2); index += 1) words[index] = view.getInt32(index * 4, true);
  return words;
}

/**
 * Reads one signed little-endian 32-bit word of a section, or 0 when the section is missing or too short.
 * @param {{data:Uint8Array}|undefined} section saved section
 * @param {number} index word index
 * @returns {number} the stored value
 */
function wordAt(section, index) {
  const view = viewOf(section);
  return view && view.byteLength >= index * 4 + 4 ? view.getInt32(index * 4, true) : 0;
}

/** Menu flags of the tutorial (TutorialMenuFlagCount). */
/** Words of the four view bookmarks (two per bookmark). */
const BOOKMARK_WORDS = 8;
const MENU_FLAG_COUNT = 15;

/** Words of ChunkMessageCounts that the port holds: fire count, collapse count, blocked ship messages and the dock warning timer (Fire.c, TraderLive.c, TraderSpawn.c). */
export const MESSAGE_COUNT_FIRE = 1;
export const MESSAGE_COUNT_COLLAPSE = 2;
export const MESSAGE_COUNT_BLOCKED_SHIP = 4;
export const MESSAGE_COUNT_DOCK_TIMER = 10;

/** Number of message delay counters (ChunkMessageDelays: 20 DWORDs). */
export const MESSAGE_DELAY_COUNT = 20;
/** Message delay counter slots read by the port (WindowsSimulation.c bindings of ChunkMessageDelays). */
export const MessageDelaySlot = Object.freeze({ fire: 1, collapse: 2, workers: 8 });

/**
 * Decodes the message delay counters (ChunkMessageDelays) of a saved game.
 * @param {{data:Uint8Array}|undefined} section saved section
 * @returns {Int32Array} 20 counters, zero when the section is missing
 */
function loadMessageDelays(section) {
  const delays = new Int32Array(MESSAGE_DELAY_COUNT);
  const view = viewOf(section);
  for (let slot = 0; slot < MESSAGE_DELAY_COUNT && view && view.byteLength >= (slot + 1) * 4; slot++) {
    delays[slot] = view.getInt32(slot * 4, true);
  }
  return delays;
}

/**
 * Decodes a fixed-stride table of records.
 * @param {{data:Uint8Array}|undefined} section table section
 * @param {number} stride record size in bytes
 * @param {number} capacity maximum entries kept
 * @param {Object} layout named field layout
 * @returns {Object[]} decoded records; index equals the native record id
 */
function decodeTable(section, stride, capacity, layout) {
  const view = viewOf(section);
  if (!view) return [];
  const count = Math.min(capacity, Math.floor(view.byteLength / stride));
  const { prototype, stored } = tableShape(layout);
  // Most records of a table are unused and all zero: those are copied from one decoded blank record.
  let blank = null;
  let lists = [];
  return Array.from({ length: count }, (_, i) => {
    const start = i * stride;
    if (section.data.subarray(start, start + stride).some((byte) => byte !== 0)) {
      return decodeRecord(view, start, stored, { __proto__: prototype, id: i });
    }
    if (!blank) {
      // The spread copy is compact, unlike an object filled field by field, and is copied several times faster.
      blank = { ...decodeRecord(view, start, stored, { id: 0 }) };
      lists = Object.keys(blank).filter((name) => typeof blank[name] === "object");
    }
    const record = copyBlankRecord(blank, lists, prototype);
    record.id = i;
    return record;
  });
}

/** Byte positions of the flags behind the saved vegetation rates (native SavedVegetationRates found). */
export const VegetationFlagAt = Object.freeze({ treesFound: 16, treesPresent: 17, reedsFound: 18, reedsPresent: 19 });

/** Saved vegetation rates (native ChunkVegetationRates): land base, water base, land extra and water extra. */
export const VegetationRateField = Object.freeze({
  landBase: { offset: 0, type: ValueType.I32 },
  waterBase: { offset: 4, type: ValueType.I32 },
  landExtra: { offset: 8, type: ValueType.I32 },
  waterExtra: { offset: 12, type: ValueType.I32 },
});

/** The vegetation rates the program starts with (the static initializer of the vegetation search); no game changes them. */
export const VEGETATION_RATE_START = Object.freeze({ landBase: 25, waterBase: 35, landExtra: 0, waterExtra: 0 });

/** Bytes of the four vegetation rates at the start of the vegetationRates section (the found flags follow). */
const VEGETATION_RATE_BYTES = 16;

/**
 * Reads the saved vegetation rates; null when the section is missing or too short, so the vegetation step keeps its
 * defaults.
 * @param {{sections: Object<string,{data:Uint8Array}>}} sections the sections of a parsed saved game
 * @returns {Object|null} the rates by VegetationRateField names, or null
 */
function loadVegetationRates(sections) {
  const view = viewOf(sections.vegetationRates);
  return view && view.byteLength >= VEGETATION_RATE_BYTES ? decodeRecord(view, 0, VegetationRateField) : null;
}

/**
 * Builds the core city state from the sections of a parsed saved game.
 * Time fields are stored flat on the state; the active player is `state.city`.
 * Buildings and walkers are index-addressed like the native arrays (index 0 is unused).
 * @param {{sections:Object<string,{data:Uint8Array}>}} parsed result of parseSaveGame
 * @returns {Object} state with tick, day, month, year, totalDays, cities, currentCity, buildings, walkers and random
 */
export function createCityState(parsed) {
  const sections = parsed.sections;
  const cities = decodeTable(sections.cities, CITY_RECORD_SIZE, 2, CityField);
  const currentCity = firstU32(sections.currentCity);
  const state = {
    tick: firstU32(sections.tickCounter),
    day: firstU32(sections.day),
    month: firstU32(sections.month),
    year: firstI32(sections.year),
    totalDays: firstU32(sections.totalDays),
    cities,
    currentCity,
    /** Owner id of the player's buildings and walkers: the native current player cell, the same cell as currentCity. */
    currentPlayer: currentCity,
    buildings: decodeTable(sections.buildings, BUILDING_RECORD_SIZE, BUILDING_CAPACITY, BuildingField),
    /** Ids of the building list the house and water lift rebuilds share (ChunkWaterLiftList, buildingList.js). */
    buildingListIds: decodeBuildingList(sections.waterLiftList?.data),
    walkers: decodeTable(sections.walkers, WALKER_RECORD_SIZE, WALKER_CAPACITY, WalkerField),
    /** Walker name counters by slot (SavedSceneNameCounter, walkerNames.js) and the next created-walker sequence (ChunkWalkerSequence). */
    walkerNames: loadWalkerNames(parsed),
    /** Shipyard repair queues by repair queue id (the saved history snapshots, dynamicQueue.js). */
    shipQueues: loadShipQueues(sections.history),
    /** Walker route slots (ChunkRouteWalkerIds owners, ChunkRouteSteps facings; walkerRouteSlots.js) and the four view bookmarks. */
    routeOwners: loadRouteOwners(sections.routeWalkerIds),
    routeBytes: sections.routeSteps ? sections.routeSteps.data.slice() : undefined,
    cityBookmarks: loadBookmarks(sections.cityBookmarks),
    walkerSequence: firstU32(sections.walkerSequence),
    /** Soldier totals of the last formation recount (ChunkFormationTotal0..3) and the soldier strength tick counter (military/formationFigures.js). */
    formationTotals: [0, 1, 2, 3].map((index) => wordAt(sections[`formationTotal${index}`], 0)),
    soldierStrengthTicks: wordAt(sections.soldierStrengthTicks, 0),
    /** Floodplain settings of the chunk (floodSettings.js); the nilometer events and god effects change the next quality. */
    floodSettings: loadFloodSettings(sections.floodplain) ?? undefined,
    /** Advisor menu flags of the tutorial (ChunkMenuFlags, tutorialFlags.js updateMenuFlags). */
    menuFlags: Array.from({ length: MENU_FLAG_COUNT }, (_, i) => sections.menuFlags?.data?.[i] ?? 0),
    /** Ticks until the next no-dock warning (word 10 of ChunkMessageCounts, tradeSpawn.js). */
    dockWarningTimer: wordAt(sections.messageCounts, MESSAGE_COUNT_DOCK_TIMER),
    /** Blocked ship messages posted since a ship last docked (word 4 of ChunkMessageCounts, walkerTypes/tradeShips.js). */
    blockedShipMessages: wordAt(sections.messageCounts, MESSAGE_COUNT_BLOCKED_SHIP),
    /** Message delay counters (ChunkMessageDelays), counted down monthly by decrementMessageDelays. */
    messageDelays: loadMessageDelays(sections.messageDelays),
    random: { first: firstU32(sections.randomFirst), second: firstU32(sections.randomSecond) },
    /** Scenario inputs the host supplies (debtInterestRate, bailoutAmount, startYear, kingdomFixed, robberWarning, scenarioPenalty, milestoneYears, ratingGoals, populationGoal). */
    scenario: null,
    /** House tax multipliers by tier (HouseModel.taxMultiplier, 20 entries), supplied by the host. */
    houseTaxMultipliers: [],
    /** Optional listener: state.onEvent?.(name, data) for newDay, newMonth, newYear and treasuryChanged. */
    onEvent: null,
    /** Tick flag of the native global cleared by stepFlagReset (cityPhases.js). */
    /** Trader records of the trade caravans and ships (native TraderRecord ring, traderRecords.js). */
    traderTable: loadTraderTable(sections),
    /** Saved vegetation rates of the regrowth step (vegetationGrowth.js); null uses the defaults. */
    vegetationRates: loadVegetationRates(sections),
    /** Whether a woodcutter reaches a tree and a reed gatherer a reed patch: flags the last growth step left behind the rates. */
    treesFound: (sections.vegetationRates?.data?.[VegetationFlagAt.treesFound] ?? 0) !== 0,
    reedsFound: (sections.vegetationRates?.data?.[VegetationFlagAt.reedsFound] ?? 0) !== 0,
    unusedTickFlag: 0,
    /** Maintenance counters reset by stepResetCounters (cityPhases.js): first..fourth. */
    maintenanceCounters: { first: 0, second: 0, third: 0, fourth: 0 },
    /** Ticks counted by the criminal check; the check runs every tenth tick (stepCriminals). */
    criminalTick: 0,
    /** Host hooks of the gods mood step (cityPhases.js stepGodsMood); null leaves the step off. */
    godConfig: null,
    /** Host hooks and scenario inputs of the criminal check (stepCriminals); null leaves the step off. */
    criminalConfig: null,
    /** Host hook of the money values step (moneyValueForBuilding(state, id)); null leaves the step off. */
    moneyConfig: null,
    /** Highest building id in use, the scan bound of the phases; defaults to the table end when absent. */
    highestBuildingId: undefined,
    /** Ferry link stage and the landing waiting for its partner (native ferryState and firstFerry; ferry.js). */
    ferryLink: { ferryState: 0, firstFerry: 0 },
    /** Ferry passenger queues, FERRY_QUEUE_COUNT slots with slot 0 reserved (native FerryQueueRecord table). */
    ferryQueues: decodeFerryQueues(sections.ferryQueues)
      ?? Array.from({ length: FERRY_QUEUE_COUNT }, () => ({ state: 0, buildingId: 0, passengers: [] })),
    /** Route paths of the ferry boats: active flag and passenger walker ids per boat (native ferry path table). */
    ferryPaths: decodeFerryPaths(sections.ferryPaths) ?? [],
  };
  Object.defineProperty(state, "city", {
    /** @returns {Object} the active player's city record */
    get() { return cities[currentCity] ?? cities[0]; },
    enumerable: false,
  });
  return state;
}

/**
 * Port-only state added by the disaster and industry steps (not decoded from the save file).
 * Each step reads its own optional fields and skips the parts whose host hooks are missing.
 *
 * @typedef {Object} FloodState flood calendar and floodplain lists (state.flood, flood.js)
 * @property {boolean} hasFloodplain whether the map has a floodplain
 * @property {number} state FloodState value (1 imminent .. 6 none)
 * @property {number} currentList index of the list being processed (0..30)
 * @property {number} seasonMonth season month, season / 30
 * @property {number} progress length of the flood, in calendar cycles
 * @property {FloodSettings} settings floodplain settings of the season
 * @property {Array<{tiles: Array<FloodTile>, cursor: number|null, recedePasses: number}>} lists 30 flood lists
 * @property {number} recedeTick last recede tick selected
 * @property {number} lastRecedeTick previous recede tick, so a tick is handled once
 * @property {number} processed set to 0 after a list pass
 * @property {number} recalculate set to 1 when the flood needs routing and terrain refresh
 * @property {Object} [hooks] optional hooks: farmWarning(state), moveWalkerToDryTile(state, id), killWalker(state, id)
 *
 * @typedef {Object} FloodSettings floodplain settings (FloodplainSettings)
 * @property {number} initialSeason season start for the default year
 * @property {number} initialDuration flood duration
 * @property {number} initialQuality quality of the default flood
 * @property {number} season season start of the current year
 * @property {number} duration duration of the current flood
 * @property {number} quality flood quality, 0..100
 * @property {number} nextQuality quality of the next flood, 0..100
 * @property {number} lastQuality quality of the last flood
 *
 * @typedef {Object} FloodTile floodplain tile of a list (FloodTile)
 * @property {number} gridOffset tile index in state.grids
 * @property {number} x map x
 * @property {number} y map y
 * @property {number} depth depth of the flood at the tile
 * @property {boolean} isFloodplain whether the tile is a floodplain tile
 *
 * @property {Object} state.rng random generator: advance() returns the values object (seed1, random1_15Bit, random1_7Bit)
 * @property {Object} [state.grids] tile grids: terrain, buildingIds, footprint, random, fertility (flat arrays, row stride 228)
 * @property {number} [state.mapOrigin] grid index of map tile (0, 0)
 * @property {Object} [state.farmHooks] farm hooks: growthPercentage, farmCapacity, placeFarm, reduceFertility, hasWaterAccess, laborerFindWork, expectedProduce, showWarning
 * @property {Object} [state.industryHooks] industry hooks: resourceBlocked, productionPaused, templeUpgradePresent, godGroup, models
 * @property {Object} [state.diseaseHooks] disease hooks: infectHouse, publishMessage, nearestTerrain
 * @property {Object} [state.fireHooks] fire hooks: removePeople, clearBuildingTiles, placeRubble, postDisaster, setTutorialFlag
 * @property {number} [state.gameTick] running game tick used for the fire message spacing
 * @property {boolean} [state.housesFrozen] true while houses are frozen (no risk updates)
 * @property {Array<Object>} [state.houseModels] house models by subtype (diseaseRisk, malariaRisk)
 * @property {Array<Object>} [state.buildingModels] building models by type (laborers, fireRiskIncrement, damageRiskIncrement)
 */
