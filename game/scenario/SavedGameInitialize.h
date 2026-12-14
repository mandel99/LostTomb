#pragma once

#include "scenario/SavedGameStateRead.h"
#include "ui/Briefing.h"

enum SavedGameInitializeStep {
    InitMapGrid,       /* 0046F7B0 */
    InitBuildingModel, /* 00540C90 */
    InitFigureModel,   /* 00540ED0 */
    InitTaxModel,      /* 00541160 */
    InitMonumentScripts, /* 004F4520 */
    InitExtraScripts,  /* 0053D970 */
    InitEnemyProperties, /* 004BC720 */
    InitShrubs,         /* 004771C0 */
    InitFlag,           /* 004E7E20 */
    InitBuildingCounts, /* 004677C0 */
    InitCultureCoverage, /* 00468170 */
    InitObeliskScripts, /* 004E59A0 */
    InitBuildingTiles, /* 00485F70 */
    InitFloodRevalidation, /* 00486E70 */
    InitLegacyFarms,   /* 00489840 */
    InitMapTiles,      /* 004DEA50 */
    InitMapBounds,     /* 004DDF90 */
    InitCameraBounds,  /* 004DE080 */
    InitRouteReset,    /* 00517A20 */
    InitWaterRoutes,   /* 005178B0 */
    InitCitizenRoutes, /* 00517370 */
    InitNoncitizenRoutes, /* 00517660 */
    InitWallRoutes,    /* 005178E0 */
    InitCleanRoutes,   /* 004B32C0 */
    InitRoadNetwork,   /* 00468860 */
    InitKingdomAccess, /* 00457AF0 */
    InitGranaryStocks, /* 0045E040 */
    InitBuildingMenu,  /* 00404350 */
    InitSidebar,        /* 004051A0 */
    InitMessageAreas,  /* 004E1830 */
    InitCitySound,     /* 0041D730 */
    InitStatePair,     /* 0041DF60 */
    InitGardens,        /* 00476750 */
    InitRotatedBuildings, /* 0046D840 */
    InitDestinations,   /* 004BC7A0 */
    InitTransportCounts, /* 004BCA90 */
    InitEmpireImages,  /* 00442660 */
    InitEmpireCityImages, /* 004426C0 */
    InitRepairGranaries, /* 004D5AD0 */
    InitFindD1Anchor,  /* 004D5BC0 */
    InitExportKeep,    /* 00443330 */
    InitResources,      /* 005596D0 */
    InitHighestBuilding, /* 0045AA30 */
    InitMonumentSlots, /* 004F61E0 */
    InitFerryPassengers, /* 004A3560 */
    InitStepCount
};

typedef struct SavedGameGeometry {
    int32_t width, height, gridStart, gridBorder;
} SavedGameGeometry;

typedef struct SavedGameStepBinding {
    void *userData;
    SavedGameStep apply;
} SavedGameStepBinding;

typedef struct SavedGameInitializeOperations {
    void *userData;
    SavedGameStepBinding step[InitStepCount];
    uint8_t (*mapInside)(void *userData, int32_t x, int32_t y);
    void (*buildFloods)(void *userData, int32_t x0, int32_t y0,
        int32_t x1, int32_t y1);
    void (*calculateLookup)(void *userData, int32_t orientation,
        int32_t force);
    int32_t (*countWarshipWharves)(void *userData);
} SavedGameInitializeOperations;

typedef struct SavedGameInitializeContext {
    void *mapImageGrid; /* 0x32c40 bytes */
    const int16_t *scenarioClimate;
    int32_t *currentClimate;
    const SavedGameGeometry *scenarioGeometry;
    SavedGameGeometry *geometry;
    const int32_t *diamondXMin, *diamondYMin;
    int16_t *invasionX, *invasionY; /* 16 words each */
    int32_t *cityViewOrientation, *mapViewOrientation;
    int32_t *fileVersion;
    uint8_t *floodRevalidationPending;
    int32_t *removalUndo, *cityOverlay, *previousCityOverlay;
    BriefingState *briefing;
    ScenarioPlayerRuntime *players;
    const int32_t *currentPlayer;
    int32_t *messageScrollPosition, *messageListScroll;
    uint8_t *uiFlag;
    uint8_t *healthRecomputeDistances; /* 0x00EAAC2C */
    int32_t *warshipWharfCount;
    const int32_t *scenarioMode;
    int32_t *customValue78d828;
    const SavedGameInitializeOperations *operations;
} SavedGameInitializeContext;

/* Complete typed reuse of Unit01828.c, native 0x004D52A0. Child operations
 * require their real C contexts; the prior schema-recovery shim is excluded. */
void SavedGameInitialize(SavedGameInitializeContext *context);
