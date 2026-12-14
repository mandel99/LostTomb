#pragma once

#include "runtime/ApplicationStartup.h"
#include "runtime/ApplicationWindowStartup.h"
#include "runtime/GameStateInitialization.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "runtime/BuildingModelLoading.h"
#include "runtime/EventReasonPhrases.h"
#include "runtime/FigureModelLoading.h"
#include "runtime/SoundInitialization.h"
#include "runtime/StartupAssetLoading.h"
#include "runtime/TaxSentimentModel.h"
#include "runtime/TradeRecommendations.h"
#include "runtime/VideoPlayer.h"
#include "scenario/CampaignFile.h"
#include "monuments/MausoleumProjection.h"
#include "monuments/StartupGeometry.h"
#include "ui/SidebarLayout.h"

typedef enum ApplicationStartupPreparationStatus {
    ApplicationStartupPrepared,
    ApplicationStartupSettingsFailed,
    ApplicationStartupTextFailed,
    ApplicationStartupWindowFailed,
    ApplicationStartupAssetsFailed,
    ApplicationStartupBuildingModelsFailed,
    ApplicationStartupFigureModelsFailed,
    ApplicationStartupTaxModelFailed,
    ApplicationStartupCampaignFailed,
    ApplicationStartupTradeModelFailed,
    ApplicationStartupEventPhrasesFailed
} ApplicationStartupPreparationStatus;

typedef enum ApplicationStartupReport {
    ApplicationStartupReportConfigurationReady,
    ApplicationStartupReportWindowReady,
    ApplicationStartupReportAssetsReady,
    ApplicationStartupReportSoundReady,
    ApplicationStartupReportMessageLoopReady,
    ApplicationStartupReportSettingsFailed,
    ApplicationStartupReportTextFailed,
    ApplicationStartupReportWindowFailed,
    ApplicationStartupReportAssetsFailed,
    ApplicationStartupReportBuildingModelsFailed,
    ApplicationStartupReportFigureModelsFailed,
    ApplicationStartupReportTaxModelFailed,
    ApplicationStartupReportCampaignFailed,
    ApplicationStartupReportTradeModelFailed,
    ApplicationStartupReportEventPhrasesFailed
} ApplicationStartupReport;

typedef struct ApplicationStartupPreparationResult {
    ApplicationStartupPreparationStatus status;
    int32_t nativeResult;
} ApplicationStartupPreparationResult;

typedef struct ApplicationStartupPreparationOperations {
    void *userData;
    void (*reportStatus)(void *userData,
        ApplicationStartupReport status, int32_t nativeResult);
    void (*coUninitialize)(void *userData);
} ApplicationStartupPreparationOperations;

typedef struct ApplicationStartupGeometry {
    ProjectionRecord *abuSimbelParts;
    ProjectionRecord *libraryParts;
    ProjectionRecord *caesareumParts;
    ProjectionRecord *lighthouseParts;
    ProjectionRecord *smallTombParts;
    ProjectionRecord *mediumTombParts;
    ProjectionRecord *largeTombParts;
    ProjectionRecord *grandTombParts;
    ProjectionRecord *sunTempleParts;
    const ProjectionSettings *projectionSettings;
    MausoleumProjectionContext *mausoleum;
    uint32_t logicalScreenWidth;
    SidebarClipPositions *sidebarPositions;
} ApplicationStartupGeometry;

typedef struct ApplicationStartupPostSoundResetFields {
    int32_t *event54SuppressFlood;
    int32_t *editorMapPreview;
    /* The following slots preserve native store order and width. Their
       semantic names/overlays remain unresolved. */
    int32_t *unresolvedDword1;
    int32_t *unresolvedDword2;
    uint8_t *unresolvedByte1;
    uint8_t *constructionPlacingRoyalTomb;
    int32_t *cheatAllowAll;
    int32_t *unresolvedDword3;
    int32_t *unresolvedDword4;
    int32_t *unresolvedDword5;
    int32_t *unresolvedDword6;
} ApplicationStartupPostSoundResetFields;

typedef struct ApplicationStartupRuntimeContext {
    const ApplicationStartupPostSoundResetFields *postSoundReset;
    const GameStateInitContext *gameState;
    const ApplicationStartupGeometry *geometry;
    int32_t *currentWindowId;
    uint8_t *redrawRequested;
    /* Native byte state is set to 1 after speed measurement and before the
       "launching game loop" status. Its initial 0 store belongs to WinMain. */
    uint8_t *nativeMessageLoopState;
    const GraphicsWindowRect *startupStatusRectangle;
    PlatformMeasurementState *platformMeasurement;
    const PlatformMeasurementOperations *platformMeasurementOperations;
} ApplicationStartupRuntimeContext;

typedef struct ApplicationStartupIntroContext {
    int32_t enabled;
    VideoRuntimeState *videoState;
    const VideoOpenOperations *videoOperations;
} ApplicationStartupIntroContext;

typedef struct ApplicationStartupPreparationContext {
    void *instance;
    const ApplicationConfiguration *configuration;
    ApplicationWindowStartupState *windowState;
    GraphicsStartupState *graphicsState;
    const ApplicationWindowStartupRequest *windowRequest;
    const ApplicationWindowStartupOperations *windowOperations;
    const StartupAssetLoadContext *assetLoading;
    BuildingModelLoadContext *buildingModels;
    FigureModelLoadContext *figureModels;
    TaxSentimentModelLoadContext *taxModel;
    Campaign *campaign;
    const CampaignFileOperations *campaignOperations;
    TradeModelLoadContext *tradeModel;
    const EventReasonPhraseContext *eventPhrases;
    const SoundInitializationContext *sound;
    const ApplicationStartupRuntimeContext *runtime;
    const ApplicationStartupIntroContext *intro;
    const ApplicationStartupPreparationOperations *operations;
    /* WinMain's EH3 filter is disabled until window initialization succeeds. */
    volatile int32_t *nativeExceptionFilterActive;
} ApplicationStartupPreparationContext;

/* Composes the observed 0x00413ED0 startup through optional intro playback.
   The outer message/frame loop, teardown, and host wiring remain outside. */
ApplicationStartupPreparationResult
ApplicationStartupPrepareLoad(
    const ApplicationStartupPreparationContext *context);
