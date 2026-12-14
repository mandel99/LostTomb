#pragma once

/* The chunks of a saved game, in the order the file holds them. */
enum SavedChunk {
    /* the settings the game was started with */
    ChunkMissionId, ChunkCampaign, ChunkPreviousCampaignLink,
    ChunkCampaignLink,
    /* the file: its version and the table of its own chunks */
    ChunkFileVersion, ChunkSchemaPresent, ChunkSchema,
    /* the map grids */
    ChunkImages, ChunkEdges, ChunkBuildingIds, ChunkTerrain,
    ChunkCanalWater, ChunkWalkerIds, ChunkFootprints, ChunkBuildingDamage,
    ChunkRandom, ChunkDesirability, ChunkElevation, ChunkHeat,
    ChunkUndoCanals, ChunkUndoBuildingDamage,
    /* walkers and formations */
    ChunkWalkers, ChunkRouteWalkerIds, ChunkRouteSteps, ChunkFormations,
    ChunkHighestFormationId, ChunkLastLegionId, ChunkLegionCount,
    /* cities and buildings */
    ChunkCities, ChunkCityHeader, ChunkPlayerNames, ChunkCurrentCity,
    ChunkBuildings,
    /* the clock, the view and the economy */
    ChunkCityOrientation, ChunkTickCounter, ChunkDay, ChunkMonth, ChunkYear,
    ChunkTotalDays, ChunkHighestBuildingEver, ChunkLocustCountdown,
    ChunkRandomFirst, ChunkRandomSecond, ChunkCameraX, ChunkCameraY,
    ChunkGraphMode, ChunkHailstormCountdown, ChunkEmpireScrollX,
    ChunkEmpireScrollY, ChunkSelectedEmpireObject, ChunkEmpireCities,
    ChunkIndustryTotal, ChunkIndustryActive, ChunkResourcePrices,
    /* the next name of every walker kind */
    ChunkCitizenNames, ChunkHomelessNames, ChunkLaborerNames,
    ChunkPatricianNames, ChunkHunterNames, ChunkMarketNames,
    ChunkDeliveryBoyNames, ChunkTradeShipNames, ChunkTradeCaravanNames,
    ChunkEntertainerNames, ChunkMusicianNames, ChunkDancerNames,
    ChunkOsirisPriestNames, ChunkRaPriestNames, ChunkPtahPriestNames,
    ChunkSethPriestNames, ChunkBastPriestNames, ChunkTeacherNames,
    ChunkHealthWorkerNames, ChunkEmbalmerNames, ChunkFiremanNames,
    /* the scenario, the messages and the lists of buildings */
    ChunkScenario, ChunkDeadlineYear, ChunkMessages,
    ChunkNextMessageSequence, ChunkMessageCount, ChunkNewestMessage,
    ChunkPopulationMilestones, ChunkMessageCounts, ChunkMessageDelays,
    ChunkBurningTotal, ChunkBurningScratch, ChunkWalkerSequence,
    ChunkStartingFavor, ChunkPersonalSavings, ChunkMissionRunCount,
    ChunkUnusedEmpireRecords, ChunkIsCustomScenario, ChunkCitySounds,
    ChunkHighestBuilding, ChunkTradeBoats, ChunkNextTradeBoat,
    ChunkBurningList, ChunkWellList, ChunkWaterLiftList,
    ChunkFirstTutorialActive, ChunkTutorialCounter,
    /* the next names of the extra enemies */
    ChunkFirstEnemyExtraNames, ChunkSecondEnemyExtraNames,
    ChunkThirdEnemyExtraNames, ChunkFourthEnemyExtraNames,
    /* plagues, totals and trade */
    ChunkFrogsCountdown, ChunkPyramidSpeedupCountdown, ChunkSweepTotal,
    ChunkFormationTotal3, ChunkFormationTotal2, ChunkFormationTotal1,
    ChunkFormationTotal0, ChunkSoldierStrengthTicks, ChunkStorages,
    ChunkTradeLimits, ChunkTradeAmounts, ChunkSoldiersAvailable,
    ChunkNextBuildingSerial, ChunkUnusedRouteCountFirst,
    ChunkWeightedRouteCount, ChunkRouteSearchCount,
    ChunkUnusedRouteCountSecond, ChunkEntryX, ChunkEntryY, ChunkExitX,
    ChunkExitY, ChunkInvasionSequence,
    /* repairs, the map edge, events, ferries and the empire */
    ChunkRepairAttempts, ChunkRepairFailures, ChunkMapName,
    ChunkCityBookmarks, ChunkSweepCountdown, ChunkEntryTile, ChunkExitTile,
    ChunkUnusedSettings, ChunkMeadow, ChunkEvents, ChunkFerryQueues,
    ChunkFerryPaths, ChunkUnusedNames, ChunkHistory, ChunkEmpireCitySlots,
    ChunkEmpireObjects, ChunkEmpireRoutes, ChunkVariation,
    ChunkVegetationRates, ChunkSphinxSpots, ChunkFloodplain,
    ChunkServiceVisits, ChunkSunTempleSpots,
    /* the next name of the remaining walker kinds */
    ChunkArchitectNames, ChunkConstableNames, ChunkTaxCollectorNames,
    ChunkMagistrateNames, ChunkFerryBoatNames, ChunkTowerSentryNames,
    ChunkEnemyType7Names, ChunkEnemyType6Names, ChunkEnemyType5Names,
    ChunkEnemyType4Names, ChunkEnemyType0Names, ChunkEnemyType2Names,
    ChunkEnemyType1Names, ChunkEnemyType3Names, ChunkEnemyShipNames,
    ChunkBedouinNames,
    /* tutorial, undo and the monument work spots */
    ChunkTutorialFlags, ChunkMenuFlags, ChunkBuildingTypes,
    ChunkGameIsReplay, ChunkFertility, ChunkSmallObeliskSpots,
    ChunkLargeObeliskSpots, ChunkMummyLimit, ChunkDifficulty,
    ChunkMissionRecords, ChunkLibrarySpots, ChunkCaesareumSpots,
    ChunkLighthouseSpots, ChunkAbuSimbelSpots, ChunkRoyalTombSpots,
    SavedSceneChunks
};
