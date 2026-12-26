cmake_minimum_required(VERSION 3.25)

project(LostTomb LANGUAGES C RC)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(game STATIC
    game/monuments/ObeliskQueries.c
    game/scenario/SavedGameUpgrades.c
    game/scenario/SavedHistory.c
    game/scenario/SavedWalkerNames.c
    game/scenario/SavedEventUpgrade.c
    game/scenario/SavedGameSchema.c
    game/monuments/BuildRequirements.c
    game/monuments/LaborerJobs.c
    game/core/X87Numeric.c
    game/core/ProjectileAngle.c
    game/core/ProjectileDirection.c
    game/walker/CrossCountrySetup.c
    game/walker/Sound.c
    game/walker/ProjectileCreate.c
    game/walker/ProjectilePath.c
    game/walker/WalkerTargetSearch.c
    game/walker/FerryBoarding.c
    game/walker/Contact.c
    game/walker/Motion.c
    game/walker/CombatSteps.c
    game/walker/ChainCallbacks.c
    game/monuments/BaseProgress.c
    game/commerce/ExportKeep.c
    game/commerce/LuxuryGoods.c
    game/monuments/PyramidWorkQueries.c
    game/monuments/PyramidClaim.c
    game/monuments/PyramidProgress.c
    game/monuments/PyramidConstruction.c
    game/simulation/FloodCanals.c
    game/simulation/FloodEnd.c
    game/building/WorkCamp.c
    game/commerce/StorageSource.c
    game/monuments/LaborerJobFinders.c
    game/monuments/MonumentLaborerChecks.c
    game/monuments/MonumentMaterialChecks.c
    game/monuments/MonumentPlacement.c
    game/monuments/PyramidWorkers.c
    game/monuments/ComplexProgress.c
    game/map/RoadNetwork.c
    game/map/WaterRouting.c
    game/building/DockAccess.c
    game/map/RoadAccess.c
    game/building/LinkedParts.c
    game/scenario/SceneCounts.c
    game/scenario/SceneUi.c
    game/population/HealthCoverage.c
    game/population/FoodSupplyQuery.c
    game/ui/BuildMenu.c
    game/core/IntegerRoundUp.c
    game/core/OriginalBugFixes.c
    game/ui/CityIngameDispatch.c
    game/ui/WindowProcedureKeys.c
    game/ui/CityInputProgramData.c
    game/ui/CityInputActionBindings.c
    game/ui/EditorCityTools.c
    game/ui/EditorCityRouteActionsLive.c
    game/ui/BuildingInfoLive.c
    game/ui/BuildingInfoProgramData.c
    game/ui/BuildingInfoActionsLive.c
    game/ui/BuildingInfoActionBindings.c
    game/ui/CityPendingActions.c
    game/ui/WalkerPhraseLive.c
    game/ui/CityUndoLive.c
    game/ui/BuildingInfoDrawLive.c
    game/ui/BuildingInfoPanels.c
    game/ui/IndustryPanels.c
    game/ui/ShipPanels.c
    game/ui/BuildingInfoDrawBindings.c
    game/ui/BuildingInfoInitSupport.c
    game/ui/BuildingInfoInitBindings.c
    game/ui/BuildingInfoContentLive.c
    game/ui/UnitPanelLive.c
    game/ui/UnitCommandUi.c
    game/assets/SpritePixelConversion.c
    game/assets/SpriteFetchRows.c
    game/assets/SpritePixelLoading.c
    game/assets/SpriteAuxiliary.c
    game/assets/SpriteLibraries.c
    game/assets/SpriteLibraryRead.c
    game/commerce/MarketSelection.c
    game/commerce/MarketStorageSearch.c
    game/commerce/StorageQueries.c
    game/commerce/StorageWithdraw.c
    game/commerce/GranaryRepair.c
    game/commerce/GranarySupply.c
    game/city/AdvisorReasons.c
    game/city/AdvisorFinance.c
    game/city/FinanceMoney.c
    game/ui/AdvisorInitialize.c
    game/ui/AdvisorOpen.c
    game/scenario/TutorialAdvisors.c
    game/scenario/TutorialMessages.c
    game/ui/EventTextFormat.c
    game/ui/EventPhraseKeys.c
    game/ui/MonumentNames.c
    game/ui/CityInputActions.c
    game/ui/CityMapInput.c
    game/ui/ConstructionInput.c
    game/ui/ConstructionFinish.c
    game/editor/TerrainRefresh.c
    game/editor/Elevation.c
    game/map/ConstructionRoutes.c
    game/map/ConstructionFootprint.c
    game/map/WallConstruction.c
    game/map/RouteTilePlacement.c
    game/map/LandRouteFill.c
    game/map/RouteWalk.c
    game/map/ConstructionRouteActions.c
    game/map/ConstructionConnections.c
    game/map/SurfacePaint.c
    game/map/BridgePlacement.c
    game/map/BridgeRemoval.c
    game/monuments/PyramidDemolition.c
    game/monuments/Placement.c
    game/building/ConstructionResourceWarnings.c
    game/building/ConstructionCommitSupport.c
    game/building/ConstructionSiteChecks.c
    game/building/ConstructionBasicWarnings.c
    game/building/HousingWarnings.c
    game/building/HousingConstruction.c
    game/building/Demolition.c
    game/building/ConstructionCommit.c
    game/building/ConstructionPreview.c
    game/runtime/SoundEffectPlayer.c
    game/building/EntertainmentConstruction.c
    game/building/ConstructionUndo.c
    game/monuments/PyramidPreview.c
    game/ui/MessageDialogLive.c
    game/city/Labor.c
    game/map/FerryRouting.c
    game/building/FerryQueues.c
    game/city/Taxes.c
    game/city/Prosperity.c
    game/city/FoodRate.c
    game/military/FormationCounts.c
    game/military/ConstructionAlert.c
    game/military/RequestDispatch.c
    game/scenario/RequestDispatch.c
    game/ui/CityMessagePolicy.c
    game/ui/CityMessagePublish.c
    game/scenario/TutorialComplete.c
    game/city/FoodSupply.c
    game/commerce/TraderRecords.c
    game/building/ConstructionWarnings.c
    game/building/OccupancyQuery.c
    game/building/TypeQueries.c
    game/building/FarmHarvest.c
    game/building/VenueGeometry.c
    game/building/TickCounters.c
    game/building/SphinxQueries.c
    game/core/RecordGeometry.c
    game/core/RingQueue.c
    game/core/IntrusiveList.c
    game/core/ByteTokenizer.c
    game/scenario/SavedSceneStorage.c
    game/scenario/SavedSceneReader.c
    game/scenario/SavedGameIo.c
    game/scenario/SavedRoutes.c
    game/scenario/PlayerRelayout.c
    game/core/CrtRandom.c
    game/core/CompressionTables.c
    game/core/MemoryFill.c
    game/core/CompressionIo.c
    game/core/PkExplode.c
    game/core/PkImplode.c
    game/runtime/CompressionBuffer.c
    game/runtime/CrtX87Math.c
    game/runtime/CrtIeeeRaise.c
    game/runtime/CrtMathDispatch.c
    game/runtime/CrtAsin.c
    game/core/PkExplodeData.c
    game/core/MemoryStrings.c
    game/core/TextLength.c
    game/core/IntegerClamp.c
    game/core/PercentageAdjust.c
    game/core/PercentageScale.c
    game/core/StaticObjects.c
    game/core/StaticLifetimes.c
    game/editor/CityDetailButtons.c
    game/editor/EventButtons.c
    game/editor/EventList.c
    game/editor/SelectList.c
    game/editor/CityRouteButtons.c
    game/editor/EmpireObjectNudge.c
    game/editor/GodButtons.c
    game/editor/MapReset.c
    game/editor/MapDialogAction.c
    game/editor/ModalActions.c
    game/editor/MonumentButtons.c
    game/editor/NumericDialog.c
    game/editor/OptionButtons.c
    game/editor/NavigationButtons.c
    game/editor/PermissionButtons.c
    game/editor/PopupActions.c
    game/editor/RouteGeometry.c
    game/editor/Validation.c
    game/editor/TerrainKinds.c
    game/events/EventActions.c
    game/events/EventQueries.c
    game/events/GiftButtons.c
    game/military/EnemyQueries.c
    game/military/ArmyUpdate.c
    game/military/EnemyShipQueries.c
    game/military/NavalBehavior.c
    game/military/LegionOrders.c
    game/military/NativeOrders.c
    game/military/LegionRequests.c
    game/military/AcademyQueries.c
    game/military/RecruiterSpawn.c
    game/military/ShipwrightDemand.c
    game/military/TransportBoats.c
    game/military/BoatDockStates.c
    game/military/ShipStatus.c
    game/monuments/Stages.c
    game/monuments/MonumentObjects.c
    game/monuments/SphinxWork.c
    game/monuments/AbuSimbelWork.c
    game/monuments/MonumentWorkSpots.c
    game/monuments/PyramidFrontierSort.c
    game/monuments/ProvisionKinds.c
    game/monuments/BurialGoods.c
    game/monuments/Definitions.c
    game/monuments/ScenarioSlots.c
    game/monuments/TileRemoval.c
    game/monuments/StartupGeometry.c
    game/monuments/MausoleumProjection.c
    game/monuments/RoyalTombQueries.c
    game/monuments/MausoleumProjection.c
    game/map/ServiceVisit.c
    game/map/RoutingSearch.c
    game/map/TerrainQueries.c
    game/map/SceneGrid.c
    game/map/VenueTiles.c
    game/map/ImageContext.c
    game/map/TileAdjacency.c
    game/population/AgeCounts.c
    game/population/DemographyTables.c
    game/population/CultureMetrics.c
    game/population/HouseServices.c
    game/population/HouseEvolve.c
    game/population/ServiceProvision.c
    game/population/HouseEconomy.c
    game/population/HouseConsumption.c
    game/population/Migration.c
    game/city/LaborUnemployment.c
    game/commerce/WarehouseTrade.c
    game/building/Lifecycle.c
    game/building/LifecycleData.c
    game/building/Fire.c
    game/core/CrtQsort.c
    game/religion/GodEffects.c
    game/religion/GodCurses.c
    game/religion/GodDispatch.c
    game/religion/BuildingTypes.c
    game/religion/BastBlessing.c
    game/rendering/OverlayColumns.c
    game/rendering/OverlayTiles.c
    game/rendering/OverlayMetrics.c
    game/rendering/MinimapNativeMetrics.c
    game/rendering/MinimapMetricBindings.c
    game/rendering/OpenTombOverlay.c
    game/rendering/MonumentSpotAnimation.c
    game/rendering/MonumentSpotDraw.c
    game/rendering/MonumentSceneData.c
    game/rendering/SunTempleDraw.c
    game/rendering/AbuSimbelDraw.c
    game/rendering/ObeliskDraw.c
    game/rendering/PyramidDraw.c
    game/rendering/PyramidWalkerDraw.c
    game/rendering/GranaryDraw.c
    game/rendering/TempleAnnexDraw.c
    game/rendering/BuildingAnimationOffset.c
    game/rendering/BuildingStockDraw.c
    game/rendering/Primitives.c
    game/rendering/BuildingAnimations.c
    game/rendering/ImageDraw.c
    game/rendering/TerrainDiamond.c
    game/rendering/CityObjectLayers.c
    game/rendering/CityBuildingGhost.c
    game/rendering/ConstructionGhostParts.c
    game/rendering/CityGround.c
    game/rendering/OverlayTop.c
    game/rendering/CityTop.c
    game/rendering/CityRender.c
    game/rendering/WaterLiftImage.c
    game/rendering/DebugSprite.c
    game/rendering/SpriteCycle.c
    game/rendering/SpriteRawBlit.c
    game/rendering/SpriteRleBlit.c
    game/rendering/UpperSpriteDraw.c
    game/runtime/FrameGate.c
    game/runtime/GraphicsFrameRestore.c
    game/runtime/FigureActionNone.c
    game/runtime/PlacementDestructors.c
    game/runtime/GraphicsDirectdrawEnable.c
    game/runtime/GraphicsDeviceStartup.c
    game/runtime/GraphicsDisplayConfiguration.c
    game/runtime/GraphicsScreenResize.c
    game/runtime/GraphicsSurfaces.c
    game/runtime/GraphicsSurfacesClear.c
    game/runtime/GraphicsSurfaceContext.c
    game/runtime/GraphicsRefresh.c
    game/runtime/GraphicsStartup.c
    game/runtime/PlatformMeasureSpeed.c
    game/runtime/FileLoading.c
    game/runtime/FileList.c
    game/runtime/FileSize.c
    game/runtime/GameFileUpgrade.c
    game/runtime/CrtErrorTranslation.c
    game/runtime/CrtCalendar.c
    game/runtime/CrtHeapResize.c
    game/runtime/CrtHeapAlloc.c
    game/runtime/CrtStartupLeaves.c
    game/runtime/CrtNumericBits.c
    game/runtime/CrtVarargs.c
    game/runtime/CrtSignalTable.c
    game/runtime/CrtStreamBuffer.c
    game/runtime/ChunkIo.c
    game/runtime/CrtUnwindState.c
    game/runtime/CrtLowio.c
    game/runtime/CrtFileLength.c
    game/runtime/CrtNewHandlerDispatch.c
    game/runtime/CrtMultibyte.c
    game/runtime/CrtRuntimeLeaves.c
    game/runtime/CrtStackProbe.c
    game/runtime/WalkerActionProfile.c
    game/runtime/LegacyStreamPool.c
    game/runtime/CurrentDirectory.c
    game/runtime/FileDirectoryReset.c
    game/runtime/FileExists.c
    game/runtime/FilePathHelpers.c
    game/runtime/FileMediaRoot.c
    game/runtime/FileExistsMediaFallback.c
    game/runtime/FileExtensionOperations.c
    game/runtime/FileReadPart.c
    game/runtime/FilePositionedWriting.c
    game/runtime/FileWriting.c
    game/runtime/LoadingText.c
    game/runtime/AnimationFrameState.c
    game/runtime/AnimationTickCounters.c
    game/runtime/RandomGenerator.c
    game/runtime/SimulationTick.c
    game/runtime/NativeLeafQueries.c
    game/runtime/PendingUiState.c
    game/runtime/AutosaveDispatch.c
    game/runtime/CityPlayerCountdown.c
    game/runtime/MouseUpdate.c
    game/runtime/GameTickGate.c
    game/runtime/CameraScroll.c
    game/runtime/ApplicationStartup.c
    game/runtime/ApplicationSettingsShutdown.c
    game/runtime/ApplicationGameShutdown.c
    game/runtime/ApplicationMessageLoop.c
    game/runtime/ApplicationWindowMessages.c
    game/runtime/ApplicationWindowActivation.c
    game/runtime/DigitalSoundStream.c
    game/runtime/SoundStreamFade.c
    game/runtime/SmackVideoShutdown.c
    game/runtime/ApplicationStartupPrepare.c
    game/runtime/ApplicationWinmainRun.c
    game/runtime/ApplicationShutdown.c
    game/runtime/CursorSelection.c
    game/runtime/InputTransientReset.c
    game/runtime/StatusLogAppend.c
    game/runtime/StatusLogFormat.c
    game/runtime/StatusLogTimestamp.c
    game/runtime/FormatUnbounded.c
    game/runtime/ScreenBackgroundDispatch.c
    game/runtime/EventReasonPhrases.c
    game/runtime/ApplicationMediaProbe.c
    game/runtime/ApplicationWindow.c
    game/runtime/ApplicationWindowStartup.c
    game/runtime/ApplicationDisplayStartup.c
    game/runtime/ModelText.c
    game/runtime/MusicManager.c
    game/runtime/MusicPopulation.c
    game/runtime/SoundFileTable.c
    game/runtime/SoundFileIdLoad.c
    game/runtime/SoundEffectFiles.c
    game/runtime/SoundEffectInitialization.c
    game/runtime/BuildingSoundFiles.c
    game/runtime/SoundEffectRequest.c
    game/runtime/SoundInitialization.c
    game/runtime/DigitalSoundDevice.c
    game/runtime/CitySound.c
    game/runtime/GameDataLoading.c
    game/runtime/TextCatalog.c
    game/runtime/TextLoading.c
    game/runtime/TradeRecommendations.c
    game/runtime/TaxSentimentModel.c
    game/runtime/VideoPlayer.c
    game/runtime/VideoBlit.c
    game/runtime/SmackerWindowVideoStart.c
    game/runtime/TimedWindowTransition.c
    game/runtime/StartupWindowTransition.c
    game/runtime/StartupForegroundSlice.c
    game/runtime/StartupFrameSlice.c
    game/runtime/FastForwardNote.c
    game/runtime/SettingsIni.c
    game/runtime/SettingsLoad.c
    game/runtime/BuildingModelLoading.c
    game/runtime/FigureModelLoading.c
    game/runtime/GameStateInitialization.c
    game/runtime/LifecycleGuardLive.c
    game/runtime/CityView.c
    game/runtime/CityRotation.c
    game/runtime/CityWarningClear.c
    game/map/MapRing.c
    game/monuments/PyramidTileQuery.c
    game/map/SurfaceQueries.c
    game/map/GridGeometry.c
    game/map/PyramidSurface.c
    game/map/VegetationTiles.c
    game/map/SurfaceTiles.c
    game/building/KingdomAccess.c
    game/map/AccessRouting.c
    game/map/AnimalRouting.c
    game/map/BuildingAccessQueries.c
    game/map/NativeLeafFlags.c
    game/map/WaterTargets.c
    game/map/TerrainRingDistance.c
    game/map/DuneRegion.c
    game/map/FloodplainNormalize.c
    game/map/MoistureRebuild.c
    game/map/MoistureNumeric.c
    game/map/MoistureQueries.c
    game/scenario/SceneSurface.c
    game/map/ConstructionRegionImages.c
    game/map/RoadImages.c
    game/map/Deepwater.c
    game/map/FloodplainImages.c
    game/map/WaterImages.c
    game/map/SurfaceRefreshAll.c
    game/map/EntryExitFlags.c
    game/map/SurfaceImageTables.c
    game/map/ChannelImages.c
    game/map/SurfaceRegions.c
    game/map/SurfacePacking.c
    game/monuments/MausoleumImages.c
    game/monuments/PyramidImages.c
    game/monuments/PyramidImageData.c
    game/building/VenueImages.c
    game/monuments/ImageUpdates.c
    game/monuments/ImageQueries.c
    game/monuments/RoyalTombImages.c
    game/building/TempleImages.c
    game/building/TempleImageTables.c
    game/map/RotatedBuildings.c
    game/map/WaterBuildingImages.c
    game/map/DesirabilityRings.c
    game/map/SurfacePlacement.c
    game/map/FarmTiles.c
    game/building/Allocation.c
    game/building/ConstructionLoad.c
    game/building/ConstructionSupport.c
    game/building/AllocationDefinitions.c
    game/building/HouseHealth.c
    game/building/VacantLots.c
    game/runtime/CityWarning.c
    game/map/BuildingTiles.c
    game/map/HouseWater.c
    game/map/HouseImageData.c
    game/runtime/TextInputState.c
    game/runtime/StartupAssetLoading.c
    game/runtime/WindowGeometry.c
    game/runtime/SettingsDefaultNames.c
    game/scenario/CampaignStart.c
    game/scenario/CampaignContinue.c
    game/scenario/CampaignRecords.c
    game/scenario/CampaignMissionLoad.c
    game/scenario/ScenarioStateRead.c
    game/scenario/SavedGameStateRead.c
    game/scenario/SavedGameInitialize.c
    game/scenario/MissionSchema.c
    game/scenario/SceneAssets.c
    game/scenario/SceneRouting.c
    game/scenario/SceneRecordRebuild.c
    game/scenario/SceneRecords.c
    game/scenario/SceneEconomy.c
    game/simulation/FloodLists.c
    game/simulation/FloodBuild.c
    game/scenario/SceneInitializeBindings.c
    game/scenario/SceneAssetBindings.c
    game/scenario/SceneIndustry.c
    game/scenario/SceneStorage.c
    game/scenario/ScenarioLoadMap.c
    game/scenario/ScenarioInitCustom.c
    game/scenario/ScenarioNewGameSetup.c
    game/scenario/ScenarioStartMission.c
    game/scenario/RequestTravel.c
    game/scenario/ScenarioStartBindings.c
    game/scenario/MapFileLoad.c
    game/scenario/MapFileExists.c
    game/scenario/ScenarioPreview.c
    game/scenario/CampaignProfileLoad.c
    game/scenario/CampaignAvailability.c
    game/scenario/CampaignFile.c
    game/scenario/MissionRecords.c
    game/scenario/DefinitionCounts.c
    game/simulation/FinanceCalendar.c
    game/simulation/CultureRatings.c
    game/simulation/Disease.c
    game/simulation/IndustryProduction.c
    game/simulation/IndustryQueries.c
    game/simulation/FarmInitialization.c
    game/simulation/FloodSimulation.c
    game/simulation/FloodSettings.c
    game/commerce/EmpireQueries.c
    game/commerce/OurCityResource.c
    game/commerce/EmpireCityInit.c
    game/commerce/EmpireRouteGeometry.c
    game/commerce/EmpireImages.c
    game/commerce/ResourceSupply.c
    game/ui/MessageTokens.c
    game/ui/CityMessageText.c
    game/ui/TokenExpansion.c
    game/ui/CheatActions.c
    game/ui/EconomyActions.c
    game/ui/SettingsActions.c
    game/ui/MenuSystemActions.c
    game/ui/BuildingInfoIndustryLive.c
    game/ui/BuildingInfoServicesLive.c
    game/ui/BuildingInfoMonumentsLive.c
    game/ui/LabelText.c
    game/ui/MainMenu.c
    game/ui/MenuButtonFrame.c
    game/ui/MainMenuAction.c
    game/ui/CampaignMenu.c
    game/ui/MissionIntermezzo.c
    game/ui/VictoryDialog.c
    game/ui/MissionViews.c
    game/ui/EventListScroll.c
    game/ui/Briefing.c
    game/ui/BriefingHint.c
    game/ui/TooltipGoods.c
    game/ui/TooltipTextPanels.c
    game/ui/RichText.c
    game/ui/CustomMapSelection.c
    game/ui/FamilyMenuActions.c
    game/ui/PlayerProfileActions.c
    game/ui/FamilyOptions.c
    game/ui/LoadSaveActions.c
    game/ui/FileSelector.c
    game/ui/MenuOptionReset.c
    game/ui/LoadSaveDialog.c
    game/ui/MenuModalButtons.c
    game/ui/MenuTailActions.c
    game/ui/MessageActions.c
    game/ui/SelectionButtonActions.c
    game/ui/TableActions.c
    game/ui/MapSelectionRating.c
    game/ui/MapSelectionInvasions.c
    game/ui/PlayerSelection.c
    game/ui/PanelFrame.c
    game/ui/FrontMenuInput.c
    game/ui/FrontMenuAction.c
    game/ui/FrontMenuRender.c
    game/ui/HighScores.c
    game/ui/SmallButtonCallbacks.c
    game/ui/MessageBox.c
    game/ui/MenuDialog.c
    game/ui/BitmapFont.c
    game/ui/CheatLookup.c
    game/ui/GenericButtonFocus.c
    game/ui/MenuDropdownDraw.c
    game/ui/MenuDropdownInput.c
    game/scenario/MissionScene.c
    game/scenario/MissionSceneProgram.c
    game/ui/ImageButtonInput.c
    game/ui/EmpireHitTesting.c
    game/ui/OptionsWindows.c
    game/ui/EmpireWindowDraw.c
    game/ui/MessageListDraw.c
    game/ui/FestivalWindow.c
    game/scenario/SavedSceneNative.c
    game/runtime/GameMain.c
    game/ui/FileDialogConfirm.c
    game/editor/EventEditWindow.c
    game/ui/MapSelectionWindowDraw.c
    game/rendering/VenueGhost.c
    game/editor/EventSummary.c
    game/rendering/RotatingBuildingGhost.c
    game/rendering/TripleBuildingGhost.c
    game/military/InvasionLaunch.c
    game/building/IndustryProduction.c
    game/simulation/TickPhases.c
    game/events/GiftEvent.c
    game/events/InvasionEvent.c
    game/population/HouseFoodConsumption.c
    game/commerce/BazaarSources.c
    game/commerce/IndustryDelivery.c
    game/commerce/TraderSpawn.c
    game/editor/EmpireResourceValidation.c
    game/editor/EmpireFileRoutes.c
    game/events/EarthquakeStep.c
    game/events/EventFollowup.c
    game/commerce/StorageGatheringRank.c
    game/commerce/ResourceAvailability.c
    game/ui/EmpireObjectPlace.c
    game/map/WaterLiftPropagation.c
    game/commerce/ExportYardSearch.c
    game/commerce/StorageDeliveryDestination.c
    game/simulation/DayTick.c
    game/rendering/PairedBuildingGhost.c
    game/rendering/FerryGhost.c
    game/scenario/CityScore.c
    game/ui/MapSelectionListDraw.c
    game/ui/MissionSpeechFiles.c
    game/ui/MissionSpeechScreen.c
    game/simulation/DebtBailout.c
    game/commerce/ShipSellFromYard.c
    game/editor/EventListWindow.c
    game/events/FloodChangeEvent.c
    game/commerce/ShipBuyFromYard.c
    game/building/BuildingRequirements.c
    game/events/EventWrappers.c
    game/rendering/OverlayColumnDraw.c
    game/events/RequestStatus.c
    game/commerce/YardImportCapacity.c
    game/events/InvasionWarning.c
    game/editor/ScenarioSettingsWindow.c
    game/rendering/WaterBuildingGhost3.c
    game/scenario/MissionResultRecord.c
    game/rendering/WaterLiftGhost.c
    game/ui/CityHotkeys.c
    game/ui/IconRowPick.c
    game/editor/EditorDragApply.c
    game/rendering/EditorToolGhost.c
    game/events/EarthquakeTile.c
    game/events/EventManagerInit.c
    game/simulation/DebtPenalty.c
    game/ui/ListSliderDrag.c
    game/events/EventMonthTick.c
    game/simulation/FloodEditorRefresh.c
    game/ui/CheatWindow.c
    game/assets/SpriteManagerLifecycleLive.c
    game/building/FarmGrowth.c
    game/building/NearbyService.c
    game/building/PercentageCaption.c
    game/building/RecordLeafQueries.c
    game/building/SpecialAccess.c
    game/building/WalkerGenerationLive.c
    game/city/HealthRatingLive.c
    game/city/SentimentUpdateLive.c
    game/commerce/BuyerDestination.c
    game/commerce/BuyerDispatch.c
    game/commerce/BuyerLoad.c
    game/commerce/BuyerNextStop.c
    game/commerce/DeliveryDestinationLive.c
    game/commerce/DeliveryFinishLive.c
    game/commerce/StorageVisibleLive.c
    game/commerce/TradeModeLive.c
    game/editor/PaintApplyLive.c
    game/editor/RegionBitmapLive.c
    game/editor/RouteRemovePointLive.c
    game/map/AnimalNeighborLive.c
    game/map/EntertainerDistances.c
    game/map/FerryCrossingLive.c
    game/map/FertilityRefreshAll.c
    game/map/FertilityRegion.c
    game/map/GridReset.c
    game/map/ReachabilityVariants.c
    game/map/RouteExtensions.c
    game/map/RouteTargetsAndPaths.c
    game/map/TerrainTargetSearch.c
    game/map/TerrainUpdatesLive.c
    game/map/VegetationGrowthLive.c
    game/map/WeightedTargetLive.c
    game/military/FormationCreateLive.c
    game/military/FormationMoraleLive.c
    game/military/FormationSpawnLive.c
    game/military/HerdInitializeLive.c
    game/military/RecruitmentLive.c
    game/military/RequestRecallLive.c
    game/monuments/CompletionLive.c
    game/monuments/ConstructionLive.c
    game/monuments/GoalScoreLive.c
    game/monuments/LargeConstructionLive.c
    game/monuments/MausoleumPreviewLive.c
    game/monuments/PlacementPreviewLive.c
    game/monuments/PyramidAssignWorker.c
    game/monuments/PyramidBlockWorkLive.c
    game/monuments/PyramidLevelWaitLive.c
    game/monuments/PyramidWorkerDispatch.c
    game/monuments/ResourceConsumptionLive.c
    game/monuments/PyramidEntranceTables.c
    game/monuments/PyramidWorkTables.c
    game/monuments/PyramidPlacementTables.c
    game/monuments/SunTempleParts.c
    game/monuments/MausoleumParts.c
    game/monuments/ComplexMonumentTables.c
    game/scenario/SceneMonumentImages.c
    game/monuments/TempleWorkerLive.c
    game/monuments/TombWorkSearch.c
    game/monuments/UndoMausoleumParts.c
    game/platform/DirectdrawImport.c
    game/platform/WindowsPhysicalMemory.c
    game/population/PlayerCensusLive.c
    game/religion/EffectSpawnLive.c
    game/religion/GodMoodLive.c
    game/rendering/BitmapRowsLive.c
    game/rendering/PreviewConstructLive.c
    game/rendering/PreviewWrappers.c
    game/rendering/TempleComplexPreviewLive.c
    game/runtime/AmbientSelectLive.c
    game/runtime/AmbientTileLive.c
    game/runtime/BlockIoLive.c
    game/runtime/CommandLineTailLive.c
    game/runtime/CrtControlDispatch.c
    game/runtime/CrtDecimalOperationsLive.c
    game/runtime/CrtDecimalOutputLive.c
    game/runtime/CrtDecimalParse96.c
    game/runtime/CrtEhControlLive.c
    game/runtime/CrtEhSearchLive.c
    game/runtime/CrtEntryLive.c
    game/runtime/CrtFormatExtension.c
    game/runtime/CrtFormatLive.c
    game/runtime/CrtGetcwdLive.c
    game/runtime/CrtIntegerParseLive.c
    game/runtime/CrtIoExtensions.c
    game/runtime/CrtMathTwoArgLive.c
    game/runtime/CrtMessageBoxLive.c
    game/runtime/CrtMultiply96Live.c
    game/runtime/CrtProcessLive.c
    game/runtime/CrtScale96Live.c
    game/runtime/CrtStreamOpenDispatch.c
    game/runtime/CrtStreamOperationsLive.c
    game/runtime/DecimalAssignment.c
    game/runtime/DestructorsLive.c
    game/runtime/DualBufferRelease.c
    game/runtime/EhDispatchLive.c
    game/runtime/EhTryRangeLive.c
    game/runtime/EnvironmentAndDescriptors.c
    game/runtime/EnvironmentInstallLive.c
    game/runtime/ExceptionFilterLive.c
    game/runtime/ExitAndFormatWrappers.c
    game/runtime/FloatConvertLive.c
    game/runtime/FramePixelEffectLive.c
    game/runtime/GameFrameLive.c
    game/runtime/HeapFormatLeaves.c
    game/runtime/LocaleBridgeLive.c
    game/runtime/LocaleCaseLive.c
    game/runtime/LowioOpenLive.c
    game/runtime/LowioReadLive.c
    game/runtime/LowioWriteLive.c
    game/runtime/MbcaseLive.c
    game/runtime/MediaFileLive.c
    game/runtime/MusicConfigLive.c
    game/runtime/NumericRounding.c
    game/runtime/PlacementConstructLive.c
    game/runtime/QuotedSettingsLive.c
    game/runtime/RuntimeMessageLive.c
    game/runtime/SignalRaiseLive.c
    game/runtime/SoundAvailableSlot.c
    game/runtime/SoundCatalogLive.c
    game/runtime/SoundVolumeStep.c
    game/runtime/SpatialProviderLive.c
    game/runtime/SpatialSoundLive.c
    game/runtime/SpriteSoundLeaves.c
    game/runtime/StreamAndTextLeaves.c
    game/scenario/LoadExtensions.c
    game/scenario/MapLoadResetLive.c
    game/scenario/MissionOutcomeLive.c
    game/scenario/ReplayAvailabilityCache.c
    game/scenario/ScenarioSaveLive.c
    game/simulation/FloodListProcess.c
    game/simulation/FloodSeasonLive.c
    game/simulation/FloodSeasonUpdates.c
    game/simulation/FloodTileLive.c
    game/ui/ActiveTooltipLive.c
    game/ui/AdditionalDrawLeaves.c
    game/ui/AdvisorFestivalLive.c
    game/ui/AdvisorGraphsLive.c
    game/ui/AdvisorHintLive.c
    game/ui/AdvisorPanelsLive.c
    game/ui/BuildingWarningLive.c
    game/ui/CenteredTextPairLive.c
    game/ui/CitySummaryLive.c
    game/ui/CoverageAdvisorsLive.c
    game/ui/DialogControlsLive.c
    game/ui/DispatchLeaf.c
    game/ui/EmpireCityTradeLive.c
    game/ui/EmpireEditorInfoLive.c
    game/ui/EmpireMapLive.c
    game/ui/EmpireWindowFrame.c
    game/ui/FileMenuDrawLive.c
    game/ui/FinanceAdvisorLive.c
    game/ui/FocusButtonsLive.c
    game/ui/ForegroundDispatchLive.c
    game/ui/HealthReligionAdvisorsLive.c
    game/ui/HelpPanelLive.c
    game/ui/HighScoreStoreLive.c
    game/ui/HighScoreUpdateLive.c
    game/ui/InputDispatchPartial.c
    game/ui/ListScrollLive.c
    game/ui/MenuPanelsLive.c
    game/ui/MessageDialogDrawLive.c
    game/ui/MessageWindowLive.c
    game/ui/ModalButtonsLive.c
    game/ui/ModalDispatchLive.c
    game/ui/MonumentProvisionLive.c
    game/ui/ObjectivePanelLive.c
    game/ui/PanelAndSlider.c
    game/ui/PanelExtensions.c
    game/ui/PopulationAdvisorLive.c
    game/ui/ProfileDrawLive.c
    game/ui/RatingsAdvisorLive.c
    game/ui/RelativeDrawWrappers.c
    game/ui/RequestAdvisorLive.c
    game/ui/ResourceListLive.c
    game/ui/ResourceQuantityLive.c
    game/ui/ResourceSettingsLive.c
    game/ui/ScenarioGeneralPanelLive.c
    game/ui/ScenarioGoalsLive.c
    game/ui/ScenarioMonumentLive.c
    game/ui/ScenarioPanelsLive.c
    game/ui/ScrollMarkerLive.c
    game/ui/SelectionListLive.c
    game/ui/TextCursorLive.c
    game/ui/TooltipHoverLive.c
    game/ui/TooltipOverlayLive.c
    game/ui/WarningDrawLive.c
    game/ui/WarningInputLive.c
    game/ui/WarningScrollLive.c
    game/ui/WindowExtensionsLive.c
    game/walker/AnimalChoices.c
    game/walker/CartImageLive.c
    game/walker/CombatReset.c
    game/walker/CombatTargetLive.c
    game/walker/CombatTargetScanLive.c
    game/walker/EntertainerDestination.c
    game/walker/FishingLive.c
    game/walker/FishingTradeLive.c
    game/walker/FollowAndAttackLive.c
    game/walker/HerdTargetLive.c
    game/walker/HunterTargetLive.c
    game/walker/LaborerWorkLive.c
    game/walker/LawWalkersLive.c
    game/walker/CriminalLive.c
    game/walker/HunterLive.c
    game/walker/TombArtisanLive.c
    game/walker/FrogLive.c
    game/walker/CarpenterLive.c
    game/runtime/CrtStaticConstructors.c
    game/walker/LaborerLive.c
    game/walker/WarshipHelpersLive.c
    game/walker/TileTargetLive.c
    game/walker/NavalWalkersLive.c
    game/walker/LumberjackLive.c
    game/walker/BedouinLive.c
    game/walker/EnemySoldierLive.c
    game/walker/FestivalPriestLive.c
    game/walker/FishingSpotLive.c
    game/walker/ExplosionLive.c
    game/walker/NobleLive.c
    game/walker/TowerSentryLive.c
    game/walker/MarketBuyerLive.c
    game/walker/MarketTraderLive.c
    game/walker/PriestLive.c
    game/walker/CaravanDonkeyLive.c
    game/walker/StandardBearerLive.c
    game/walker/ServiceRoamersLive.c
    game/walker/CartPusherLive.c
    game/walker/CrossCountryRoamersLive.c
    game/walker/EntertainerLive.c
    game/walker/MarkerWalkersLive.c
    game/walker/ArrowLive.c
    game/walker/BirdLive.c
    game/walker/LocustLive.c
    game/walker/FishingBoatLive.c
    game/walker/WallSentryLive.c
    game/walker/WarehousemanLive.c
    game/walker/TraderLive.c
    game/walker/FiremanLive.c
    game/walker/MummyLive.c
    game/walker/PlagueCitizenLive.c
    game/walker/ReedGathererLive.c
    game/walker/SledLive.c
    game/walker/SpearLive.c
    game/walker/SledPullerLive.c
    game/walker/ShowmanLive.c
    game/walker/NavigationLive2.c
    game/walker/ProjectileTargetLive.c
    game/walker/RandomDestinationLive.c
    game/walker/RangedAttackLive.c
    game/walker/RouteClosest.c
    game/walker/RouteDirectionLive.c
    game/walker/RouteToDestinationLive.c
    game/walker/ServiceChoicesLive.c
    game/walker/ServiceDispatchLive.c
    game/walker/ServiceRoamLive.c
    game/walker/SoldierTickLive.c
    game/walker/SpeedScheduleLive.c
    game/walker/TargetExtensions.c
    game/walker/TargetFromWalker.c
    game/walker/TargetHerdLive.c
    game/walker/TargetSearchLive.c
    game/walker/TerrainCheckLive.c
    game/walker/TransportUnloadLive.c
    game/walker/UpdateCycleLive.c
    game/walker/MigrantActionsLive.c
    game/walker/ServiceActionsLive.c
    game/walker/HerdActionsLive.c
    game/walker/PredatorLive.c
    game/walker/SoldierLive.c
    game/walker/WalkerMoreActions.c
    game/walker/WarshipPatrolLive.c
    game/walker/WaterDestinationLive.c
    game/military/LegionFocusCycle.c
    game/walker/CombatInit.c
    game/events/EventRecurrence.c
    game/runtime/FileListIndex.c
    game/events/RequestDueMonths.c
    game/rendering/HouseStatusOverlay.c
    game/ui/NoticeScreen.c
    game/commerce/UndoStoreProbe.c
    game/population/HouseImageRefresh.c
    game/ui/CheatSubmit.c
    game/ui/FullscreenImages.c
    game/ui/PopupMessage.c
    game/ui/EditorGodsWindow.c
    game/ui/GenericButtonInput.c
    game/ui/ButtonLayout.c
    game/ui/MenuButtonLayoutInit.c
    game/ui/WindowLayoutKey.c
    game/ui/WindowLayout.c
    game/ui/UiTextLayout.c
    game/ui/CityMissionStatus.c
    game/ui/PlacementCost.c
    game/ui/PanelBlocks.c
    game/ui/DebugInfo.c
    game/ui/CityDebugGrid.c
    game/ui/CityMessageQueue.c
    game/ui/ButtonBorder.c
    game/ui/WindowStateActions.c
    game/ui/WalkerPortrait.c
    game/ui/WalkerVoiceNames.c
    game/ui/StorageOrderForeground.c
    game/ui/DisplayConfirmation.c
    game/runtime/MainMenuOpen.c
    game/ui/MenuScreens.c
    game/ui/TitleMenuBackground.c
    game/ui/MonumentTokens.c
    game/ui/PoliticalActions.c
    game/ui/SidebarLayout.c
    game/ui/SidebarBackground.c
    game/ui/SidebarContent.c
    game/ui/CityTopbar.c
    game/ui/CityChromeDraw.c
    game/rendering/Minimap.c
    game/rendering/MinimapWalkers.c
    game/rendering/MinimapImage.c
    game/rendering/WalkerOverlay.c
    game/rendering/WalkerDraw.c
    game/rendering/MinimapBuilding.c
    game/ui/TransportCursor.c
    game/ui/TerrainPanels.c
    game/ui/ViewInvalidation.c
    game/walker/RecordQueries.c
    game/walker/TileChain.c
    game/walker/Create.c
    game/population/Displaced.c
    game/walker/Create.c
    game/building/HouseMerge.c
    game/city/CellCollapse.c
    game/city/RatingUpdates.c
    game/map/DesirabilityRebuild.c
    game/monuments/GuildSpawners.c
    game/population/Criminals.c
    game/population/NativeSettlements.c
    game/core/DynamicQueueGrowth.c
    game/ui/AdvisorWindows.c
    game/ui/MilitaryAdvisor.c
    game/ui/MilitaryOverseerActions.c
    game/ui/TabStripDraw.c
    game/runtime/CrtEhVector.c
    game/runtime/CrtIostream.c
    game/runtime/CrtQuicktimeGlue.c
    game/runtime/InputCaptureClose.c
)

add_executable(sprite_real_data_verify
    tests/SpriteLibraryRealData.c
)
target_link_libraries(sprite_real_data_verify PRIVATE game)
target_link_options(sprite_real_data_verify PRIVATE /STACK:2097152)

add_executable(campaign_file_emulation
    tests/CampaignFileEmulation.c
)
target_link_libraries(campaign_file_emulation PRIVATE game)
target_link_options(campaign_file_emulation PRIVATE /STACK:2097152)

add_executable(application_directory_verify
    tests/ApplicationDirectory.c
)
target_link_libraries(application_directory_verify PRIVATE game)

target_include_directories(game
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/game"
)

if(MSVC)
    # /Brepro on the compiler and the archiver drops timestamps, and the
    # deterministic path map writes the checkout root as "." into each object
    # and archive member name, so the same sources give the same
    # game.lib bytes in any checkout (migration records bind its hash).
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" source_root)
    target_compile_options(game PRIVATE /W4 /WX /Brepro
        /experimental:deterministic "/pathmap:${source_root}=.")
    set_property(TARGET game APPEND PROPERTY STATIC_LIBRARY_OPTIONS /Brepro)
else()
    target_compile_options(game PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if(WIN32)
    set(bootstrap_sources
        game/platform/WindowsBootstrap.c
        game/platform/WindowsClock.c
        game/platform/WindowsApplicationWindow.c
        game/platform/WindowsGraphics.c
        game/platform/WindowsStartup.c
        game/platform/WindowsStartupFiles.c
        game/platform/WindowsStartupHost.c
        game/platform/WindowsMissionRuntime.c
        game/platform/WindowsNativeCells.c
        game/platform/WindowsCustomScenario.c
        game/platform/WindowsEditor.c
        game/platform/WindowsSimulation.c
        game/platform/WindowsSimulationAmbient.c
        game/platform/WindowsSimulationFormationData.c
        game/platform/WindowsSimulationKingdomAccess.c
        game/platform/WindowsSimulationTombOverlay.c
        game/platform/WindowsShipTargets.c
        game/platform/WindowsCityMessages.c
        game/platform/WindowsTimedWindow.c
        game/platform/WindowsCrtRuntime.c
        game/platform/WindowsCityUi.c
        game/platform/WindowsCityConstruction.c
        game/platform/WindowsBuildingInfo.c
        game/platform/WindowsAdvisors.c
        game/platform/WindowsMenuState.c
        game/platform/WindowsGameInput.c
        game/platform/WindowsStartupDispatch.c
        game/platform/WindowsSound.c
        game/platform/WindowsBink.c
        game/platform/WindowsDebugFrame.c
        game/platform/WindowsSmacker.c
        game/platform/WindowsVideoIo.c
        game/platform/WindowsFrameGate.c
        game/platform/WindowsMessageList.c
        game/platform/WindowsEventText.c
        game/platform/WindowsCheats.c
        game/platform/WindowsCityKeys.c
        game/platform/WindowsDisplayMode.c
        game/platform/WindowsDebugPanels.c
        game/platform/WindowsStatusLog.c
    )
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/Application.ico" AND
       EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/cursors/default.cur")
        list(APPEND bootstrap_sources resources/LostTomb.rc)
    endif()
    add_executable(LostTomb WIN32 ${bootstrap_sources})
    target_include_directories(LostTomb PRIVATE resources)
    target_link_libraries(LostTomb PRIVATE game
        user32 gdi32 shell32 ole32 winmm ddraw)
    if(MSVC)
        target_compile_options(LostTomb PRIVATE /W4 /WX)
    endif()
    set_target_properties(LostTomb PROPERTIES
        OUTPUT_NAME "LostTomb"
    )
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(window_geometry_test tests/WindowGeometryTest.c game/runtime/WindowGeometry.c)
    target_include_directories(window_geometry_test PRIVATE game)
    if(MSVC)
        target_compile_options(window_geometry_test PRIVATE /W4 /WX)
    endif()
    add_test(NAME window_geometry_test COMMAND window_geometry_test)
    add_executable(menu_screens_test tests/MenuScreensTest.c game/ui/MenuScreens.c)
    target_include_directories(menu_screens_test PRIVATE game)
    if(MSVC)
        target_compile_options(menu_screens_test PRIVATE /W4 /WX)
    endif()
    add_test(NAME menu_screens_test COMMAND menu_screens_test)
    add_executable(clean_tests tests/CleanGameTest.c)
    target_link_libraries(clean_tests PRIVATE game)
    if(MSVC)
        target_compile_options(clean_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(clean_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME clean_tests COMMAND clean_tests)

    add_executable(startup_asset_loading_test
        tests/StartupAssetLoadingTest.c
    )
    target_link_libraries(startup_asset_loading_test PRIVATE game)
    if(MSVC)
        target_compile_options(startup_asset_loading_test PRIVATE /W4 /WX)
    else()
        target_compile_options(startup_asset_loading_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME startup_asset_loading_test
        COMMAND startup_asset_loading_test)

    add_executable(application_media_probe_test
        tests/ApplicationMediaProbeTest.c
    )
    target_link_libraries(application_media_probe_test PRIVATE game)
    if(MSVC)
        target_compile_options(application_media_probe_test PRIVATE /W4 /WX)
    else()
        target_compile_options(application_media_probe_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME application_media_probe_test
        COMMAND application_media_probe_test)

    add_executable(application_window_test
        tests/ApplicationWindowTest.c
    )
    target_link_libraries(application_window_test PRIVATE game)
    if(MSVC)
        target_compile_options(application_window_test PRIVATE /W4 /WX)
    else()
        target_compile_options(application_window_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME application_window_test
        COMMAND application_window_test)

    add_executable(application_window_startup_test
        tests/ApplicationWindowStartupTest.c
    )
    target_link_libraries(application_window_startup_test PRIVATE game)
    if(MSVC)
        target_compile_options(application_window_startup_test PRIVATE /W4 /WX)
    else()
        target_compile_options(application_window_startup_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME application_window_startup_test
        COMMAND application_window_startup_test)

    add_executable(event_reason_phrases_test
        tests/EventReasonPhrasesTest.c
    )
    target_link_libraries(event_reason_phrases_test PRIVATE game)
    if(MSVC)
        target_compile_options(event_reason_phrases_test PRIVATE /W4 /WX)
    else()
        target_compile_options(event_reason_phrases_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME event_reason_phrases_test
        COMMAND event_reason_phrases_test)

    add_executable(main_menu_open_test
        tests/MainMenuOpenTest.c
    )
    target_link_libraries(main_menu_open_test PRIVATE game)
    if(MSVC)
        target_compile_options(main_menu_open_test PRIVATE /W4 /WX)
    else()
        target_compile_options(main_menu_open_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME main_menu_open_test
        COMMAND main_menu_open_test)

    add_executable(campaign_profile_load_test
        tests/CampaignProfileLoadTest.c
    )
    target_link_libraries(campaign_profile_load_test PRIVATE game)
    if(MSVC)
        target_compile_options(campaign_profile_load_test PRIVATE /W4 /WX)
    else()
        target_compile_options(campaign_profile_load_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME campaign_profile_load_test
        COMMAND campaign_profile_load_test)

    add_executable(campaign_mission_selection_test
        tests/CampaignMissionSelectionTest.c)
    target_link_libraries(campaign_mission_selection_test
        PRIVATE game)
    if(MSVC)
        target_compile_options(campaign_mission_selection_test
            PRIVATE /W4 /WX)
    else()
        target_compile_options(campaign_mission_selection_test
            PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME campaign_mission_selection_test
        COMMAND campaign_mission_selection_test)

    add_executable(startup_geometry_test
        tests/StartupGeometryTest.c)
    target_link_libraries(startup_geometry_test PRIVATE game)
    if(MSVC)
        target_compile_options(startup_geometry_test PRIVATE /W4 /WX)
    else()
        target_compile_options(startup_geometry_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME startup_geometry_test
        COMMAND startup_geometry_test)

    add_executable(sound_file_table_test
        tests/SoundFileTableTest.c)
    target_link_libraries(sound_file_table_test PRIVATE game)
    if(MSVC)
        target_compile_options(sound_file_table_test PRIVATE /W4 /WX)
    else()
        target_compile_options(sound_file_table_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME sound_file_table_test
        COMMAND sound_file_table_test)

    add_executable(music_population_test
        tests/MusicPopulationTest.c)
    target_link_libraries(music_population_test PRIVATE game)
    if(MSVC)
        target_compile_options(music_population_test PRIVATE /W4 /WX)
    else()
        target_compile_options(music_population_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME music_population_test
        COMMAND music_population_test)

    add_executable(high_scores_test
        tests/HighScoresTest.c)
    target_link_libraries(high_scores_test PRIVATE game)
    if(MSVC)
        target_compile_options(high_scores_test PRIVATE /W4 /WX)
    else()
        target_compile_options(high_scores_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME high_scores_test
        COMMAND high_scores_test)

    add_executable(message_box_test tests/MessageBoxTest.c)
    target_link_libraries(message_box_test PRIVATE game)
    if(MSVC)
        target_compile_options(message_box_test PRIVATE /W4 /WX)
    else()
        target_compile_options(message_box_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME message_box_test COMMAND message_box_test)

    add_executable(menu_button_frame_test
        tests/MenuButtonFrameTest.c)
    target_link_libraries(menu_button_frame_test PRIVATE game)
    if(MSVC)
        target_compile_options(menu_button_frame_test PRIVATE /W4 /WX)
    else()
        target_compile_options(menu_button_frame_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME menu_button_frame_test
        COMMAND menu_button_frame_test)

    add_executable(front_menu_exit_test tests/FrontMenuExitTest.c)
    target_link_libraries(front_menu_exit_test PRIVATE game)
    if(MSVC)
        target_compile_options(front_menu_exit_test PRIVATE /W4 /WX)
    else()
        target_compile_options(front_menu_exit_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME front_menu_exit_test COMMAND front_menu_exit_test)

    add_executable(front_menu_action_test
        tests/FrontMenuActionTest.c
    )
    target_link_libraries(front_menu_action_test PRIVATE game)
    if(MSVC)
        target_compile_options(front_menu_action_test PRIVATE /W4 /WX)
    else()
        target_compile_options(front_menu_action_test PRIVATE
            -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME front_menu_action_test
        COMMAND front_menu_action_test)
endif()
