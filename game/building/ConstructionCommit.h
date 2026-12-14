#pragma once

#include "building/ConstructionLoad.h"
#include "building/ConstructionBasicWarnings.h"
#include "building/ConstructionResourceWarnings.h"
#include "building/ConstructionCommitSupport.h"
#include "building/ConstructionSiteChecks.h"
#include "building/Demolition.h"
#include "building/DockAccess.h"
#include "building/EntertainmentConstruction.h"
#include "building/HousingConstruction.h"
#include "commerce/StorageWithdraw.h"
#include "map/BridgePlacement.h"
#include "map/ConstructionFootprint.h"
#include "map/ConstructionRouteActions.h"
#include "map/SurfacePaint.h"
#include "map/WallConstruction.h"
#include "military/ConstructionAlert.h"
#include "monuments/PyramidPreview.h"
#include "monuments/ScenarioSlots.h"
#include "simulation/FinanceCalendar.h"
#include "scenario/PlayerRecord.h"


typedef uint8_t (*ConstructionTerrainRule)(uint32_t terrain);
typedef struct ConstructionRequirements {
    uint32_t floodplainCount,road,wall,marshland,floodplainOrWater,forest,floodplainOrMeadow;
} ConstructionRequirements; /* Native6059B4..6059CF. */

typedef struct ConstructionMonument {
    const MonumentPlacementObject *placement;
    void *progressObject;
    MonumentExistingProgress progress; /* Actual completed C method. */
} ConstructionMonument;

typedef struct ConstructionCommitContext {
    BuildingAllocationContext *allocation;
    ConstructionLoadContext *creation;
    CityRecord *cities; /* 0x00EA1870, player records */
    const BuildingModelRecord *models;
    const ConstructionUndoContext *backup;
    const ConstructionEntryPoints *entryPoints;
    const ConstructionRequirements *requirements;
    const ConstructionTerrainRule *terrainRule;
    uint32_t *cost; /* 0x00BC9728 */
    uint32_t *credit; /* 0x00BC9718 */
    uint32_t *count; /* 0x00BC971C */
    uint32_t *size; /* 0x00BC96D0 */
    uint32_t *commitState; /* 0x00BC9720 */
    const uint32_t *editorMode,*selectedCell; /*0x00605A0C/BCA300. */
    uint32_t *spentPapyrus,*spentGranite,*spentSandstone; /*0x00BC9650/5C/6C. */
    const int32_t *dockCount,*warshipWharfCount,*legionCount;
    uint32_t *recruiterCount;
    const uint8_t *ferryLandingOk,*ferryLinkAccepted;
    uint8_t *placementByte; /*0x00605A5C. */
    uint32_t *undoCursor;
    int32_t *undoTicks,*undoReady;
    uint8_t *redraw;
    const ConstructionBasicWarnings *basic;
    const ConstructionResourceWarnings *resources;
    const ConstructionAccessWarnings *access;
    const ConstructionMilitaryWarnings *military;
    const DemolitionContext *demolition;
    const HousingConstructionContext *housing;
    const ConstructionRouteActionsContext *routes;
    const WallConstructionContext *walls;
    const SurfacePaintContext *paint;
    const BridgePlacementContext *bridge;
    const EntertainmentConstructionContext *entertainment;
    ConstructionFootprintContext *footprint;
    WaterOrientationMap *waterOrientation;
    const DockAccessContext *dock;
    const GatehouseImagePart *gatehouseParts; /* 0x005DF810 */
    const TempleComplexSiteContext *templeSite;
    const MonumentPlacementContext *monumentSite;
    const MausoleumProjectionContext *mausoleum;
    const PyramidPreviewContext *pyramidPreview;
    const int32_t *pyramidTool;
    const MonumentImagePart *sunParts;
    ComplexProgressContext *sunProgress;
    ConstructionMonument abuSimbel,library,caesareum,lighthouse;
    ConstructionMonument smallTomb,mediumTomb,largeTomb,grandTomb;
    const MonumentSlotContext *slots;
    const ConstructionAlertContext *alert;
    SceneRouting *routing;
    const StorageWithdrawContext *storage;
    const WalkerRecord *walkers;
} ConstructionCommitContext;

/* Whole4728A0. Every nested context/provider borrows the actual live scene;
 * creation operations and monument progress callbacks must be genuine C.
 * Definitions are the pinned237 immutable Native rows (first DWORD0..6,
 * identical to the existing normalized BYTE size). No integer call tokens,
 * original-image callbacks or missing-provider substitutes are supported.
 * Native normal result is void; C status only propagates a genuine food
 * query's checked IDIV fault before later effects. */
PercentageScaleStatus ConstructionCommit(
    const ConstructionCommitContext *,uint32_t player,int32_t orientation,
    int32_t firstX,int32_t firstY,int32_t lastX,int32_t lastY,int32_t tool);
