#include "runtime/ApplicationStartupPrepare.h"
#include "ui/WindowIds.h"
#include "runtime/FormatUnbounded.h"

static const char startupCampaignFilename[] = "campaign.txt";
static const char startupLowIntroFilename[] = "Binks\\low\\intro.bik";
static const char startupHighIntroFilename[] = "Binks\\high\\intro_big.bik";
static const char startupRectangleFormat[] = "x=%d,y=%d,w=%d,h=%d";

enum {
    StartupIntroLowHeightLimit = 0xe9,
    StartupIntroCenterWidth = 0x1e0,
    StartupIntroCenterHeight = 0x11e
};

static ApplicationStartupPreparationResult StartupResult(
    ApplicationStartupPreparationStatus status, int32_t nativeResult)
{
    ApplicationStartupPreparationResult result = { status,
        nativeResult };
    return result;
}

static void ReportStartupStatus(
    const ApplicationStartupPreparationOperations *operations,
    ApplicationStartupReport status, int32_t nativeResult)
{
    operations->reportStatus(operations->userData, status, nativeResult);
}

static void ResetPostSoundState(
    const ApplicationStartupPostSoundResetFields *fields)
{
    *fields->event54SuppressFlood = 0;
    *fields->editorMapPreview = 0;
    *fields->unresolvedDword1 = 2;
    *fields->unresolvedDword2 = 0;
    *fields->unresolvedByte1 = 0;
    *fields->constructionPlacingRoyalTomb = 0;
    *fields->cheatAllowAll = 0;
    *fields->unresolvedDword3 = 0;
    *fields->unresolvedDword4 = 1;
    *fields->unresolvedDword5 = 0;
    *fields->unresolvedDword6 = -1;
}

static void InitializeNativeRuntimeState(
    const ApplicationStartupRuntimeContext *runtime)
{
    const ApplicationStartupGeometry *const geometry =
        runtime->geometry;

    ResetPostSoundState(runtime->postSoundReset);
    GameStateInitialize(runtime->gameState);

    AbuSimbelPartGeometryInitialize(
        geometry->abuSimbelParts, geometry->projectionSettings);
    LibraryPartGeometryInitialize(geometry->libraryParts,
        geometry->projectionSettings);
    CaesareumPartGeometryInitialize(geometry->caesareumParts,
        geometry->projectionSettings);
    LighthousePartGeometryInitialize(
        geometry->lighthouseParts, geometry->projectionSettings);
    SmallTombPartGeometryInitialize(geometry->smallTombParts,
        geometry->projectionSettings);
    MediumTombPartGeometryInitialize(geometry->mediumTombParts,
        geometry->projectionSettings);
    LargeTombPartGeometryInitialize(geometry->largeTombParts,
        geometry->projectionSettings);
    GrandTombPartGeometryInitialize(geometry->grandTombParts,
        geometry->projectionSettings);
    SunTemplePartGeometryInitialize(geometry->sunTempleParts,
        geometry->projectionSettings);
    MausoleumProjectionInitialize(geometry->mausoleum);
    SidebarInitPositions(geometry->logicalScreenWidth,
        geometry->sidebarPositions);

    *runtime->currentWindowId = WindowLogoVideo;
    *runtime->redrawRequested = 1;
    PlatformMeasureSpeed(runtime->platformMeasurement,
        runtime->platformMeasurementOperations);
}

static void PlayStartupIntro(
    const ApplicationStartupIntroContext *intro,
    VideoPlayer *player)
{
    if (intro->enabled != 0) {
        const uint32_t screenWidth = intro->videoState->screenWidth;
        const uint32_t screenHeight = intro->videoState->screenHeight;
        const char *const filename = screenHeight <
            StartupIntroLowHeightLimit ? startupLowIntroFilename :
            startupHighIntroFilename;
        const int32_t x = (int32_t)(screenWidth -
            StartupIntroCenterWidth) / 2;
        const int32_t y = (int32_t)(screenHeight -
            StartupIntroCenterHeight) / 2;

        (void)VideoPlayerPlay(player, intro->videoState,
            filename, x, y, intro->videoOperations);
    }
}

static void FormatStartupRectangle(
    const GraphicsWindowRect *rectangle)
{
    char description[100];
    const int32_t width = (int32_t)((uint32_t)rectangle->right -
        (uint32_t)rectangle->left);
    const int32_t height = (int32_t)((uint32_t)rectangle->bottom -
        (uint32_t)rectangle->top);

    (void)FormatUnbounded(description, startupRectangleFormat,
        rectangle->left, rectangle->top, width, height);
    (void)description;
}

ApplicationStartupPreparationResult
ApplicationStartupPrepareLoad(
    const ApplicationStartupPreparationContext *context)
{
    const ApplicationConfigurationResult configurationResult =
        ApplicationLoadConfiguration(context->configuration);

    if (configurationResult == AppConfigurationSettingsFailed) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportSettingsFailed,
            configurationResult);
        return StartupResult(ApplicationStartupSettingsFailed,
            configurationResult);
    }
    if (configurationResult == AppConfigurationTextFailed) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportTextFailed,
            configurationResult);
        return StartupResult(ApplicationStartupTextFailed,
            configurationResult);
    }
    ReportStartupStatus(context->operations,
        ApplicationStartupReportConfigurationReady,
        configurationResult);

    ApplicationWindowStartupRequest windowRequest =
        *context->windowRequest;
    windowRequest.instance = context->instance;
    windowRequest.settingsDisplayMode =
        context->configuration->settings->settings->displayMode;
    windowRequest.windowTitleSelection =
        context->configuration->textSelection;

    if (ApplicationWindowInitialize(context->windowState,
            context->graphicsState, &windowRequest,
            context->windowOperations) == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportWindowFailed, 0);
        context->operations->coUninitialize(context->operations->userData);
        return StartupResult(ApplicationStartupWindowFailed, 0);
    }
    if (context->nativeExceptionFilterActive != 0) {
        *context->nativeExceptionFilterActive = 1;
    }
    ReportStartupStatus(context->operations,
        ApplicationStartupReportWindowReady, 1);

    StartupAssetLoadContext assetLoading = *context->assetLoading;
    assetLoading.screenWidth =
        (uint32_t)context->graphicsState->screenWidth;
    assetLoading.screenHeight =
        (uint32_t)context->graphicsState->screenHeight;
    const int32_t assetResult = StartupAssetSetup(&assetLoading);
    if (assetResult == 1 || assetResult == 2 || assetResult == 3 ||
        (uint32_t)assetResult == UINT32_C(0xfffffffe)) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportAssetsFailed, assetResult);
        return StartupResult(ApplicationStartupAssetsFailed,
            assetResult);
    }
    ReportStartupStatus(context->operations,
        ApplicationStartupReportAssetsReady, assetResult);

    int32_t nativeResult =
        BuildingModelLoad(context->buildingModels);
    if (nativeResult == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportBuildingModelsFailed,
            nativeResult);
        return StartupResult(
            ApplicationStartupBuildingModelsFailed,
            nativeResult);
    }

    nativeResult = FigureModelLoad(context->figureModels);
    if (nativeResult == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportFigureModelsFailed,
            nativeResult);
        return StartupResult(
            ApplicationStartupFigureModelsFailed, nativeResult);
    }

    nativeResult = TaxSentimentModelLoad(context->taxModel);
    if (nativeResult == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportTaxModelFailed,
            nativeResult);
        return StartupResult(ApplicationStartupTaxModelFailed,
            nativeResult);
    }

    nativeResult = CampaignLoad(context->campaign,
        startupCampaignFilename, context->campaignOperations);
    nativeResult = (int32_t)((uint32_t)nativeResult & UINT32_C(0xff));
    if (nativeResult == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportCampaignFailed,
            nativeResult);
        return StartupResult(ApplicationStartupCampaignFailed,
            nativeResult);
    }

    nativeResult = TradeRecommendationsLoad(context->tradeModel);
    if (nativeResult == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportTradeModelFailed,
            nativeResult);
        return StartupResult(
            ApplicationStartupTradeModelFailed, nativeResult);
    }

    nativeResult = EventReasonPhrasesLoad(context->eventPhrases);
    if (((uint32_t)nativeResult & UINT32_C(0xff)) == 0) {
        ReportStartupStatus(context->operations,
            ApplicationStartupReportEventPhrasesFailed,
            nativeResult & 0xff);
        return StartupResult(
            ApplicationStartupEventPhrasesFailed,
            nativeResult & 0xff);
    }

    SoundInitialize(context->sound);
    ActorWalkingNoOperation();
    ReportStartupStatus(context->operations,
        ApplicationStartupReportSoundReady, 1);
    InitializeNativeRuntimeState(context->runtime);
    *context->runtime->nativeMessageLoopState = 1;
    ReportStartupStatus(context->operations,
        ApplicationStartupReportMessageLoopReady, 1);
    FormatStartupRectangle(context->runtime->startupStatusRectangle);
    PlayStartupIntro(context->intro, *context->windowState->videoPlayer);
    return StartupResult(ApplicationStartupPrepared, 1);
}
