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

/* Defined below from actual Native fields; the city bank is shared by all
 * construction, storage, population and finance views. */
typedef struct ConstructionCommitCity {
    uint8_t native0000[0x2];
    uint8_t playerActive;
    uint8_t native0003[0x9];
    int32_t treasury;
    uint8_t native0010[0x2742];
    int16_t storageCursor;
    uint8_t native2754[0x538];
    uint32_t constructionCurrentYear;
    uint8_t native2c90[0x16aa];
    uint16_t sphinxStage;
    uint8_t native433c[0x13c];
    uint16_t templePlaced;
    uint8_t native447a[0xc];
    uint16_t palacePlaced;
    uint8_t native4488[0x2];
    int16_t templeCount;
    uint8_t native448c[0x2a0];
    int32_t templeBuilding;
    uint8_t native4730[0xe4];
    uint16_t festivalPlaced;
    uint8_t native4816[0x4a];
    uint32_t withdrawn[36];
    uint32_t stored[36];
    uint8_t native4980[0x1c];
    uint32_t mansionPlaced;
    uint8_t native49a0[0x30];
    uint32_t academyPlaced;
    uint8_t native49d4[0x4];
} ConstructionCommitCity;
_Static_assert(sizeof(ConstructionCommitCity)==0x49d8,
    "native commit city stride");
_Static_assert(offsetof(ConstructionCommitCity,playerActive)==0x2,"native city player_active");
_Static_assert(offsetof(ConstructionCommitCity,treasury)==0xc,"native city treasury");
_Static_assert(offsetof(ConstructionCommitCity,storageCursor)==0x2752,"native city storage_cursor");
_Static_assert(offsetof(ConstructionCommitCity,constructionCurrentYear)==0x2c8c,"native city construction_current_year");
_Static_assert(offsetof(ConstructionCommitCity,sphinxStage)==0x433a,"native city sphinx_stage");
_Static_assert(offsetof(ConstructionCommitCity,templePlaced)==0x4478,"native city temple_placed");
_Static_assert(offsetof(ConstructionCommitCity,palacePlaced)==0x4486,"native city palace_placed");
_Static_assert(offsetof(ConstructionCommitCity,templeCount)==0x448a,"native city temple_count");
_Static_assert(offsetof(ConstructionCommitCity,templeBuilding)==0x472c,"native city temple_building");
_Static_assert(offsetof(ConstructionCommitCity,festivalPlaced)==0x4814,"native city festival_placed");
_Static_assert(offsetof(ConstructionCommitCity,withdrawn)==0x4860,"native city withdrawn[36]");
_Static_assert(offsetof(ConstructionCommitCity,stored)==0x48f0,"native city stored[36]");
_Static_assert(offsetof(ConstructionCommitCity,mansionPlaced)==0x499c,"native city mansion_placed");
_Static_assert(offsetof(ConstructionCommitCity,academyPlaced)==0x49d0,"native city academy_placed");

typedef uint8_t (*ConstructionTerrainRule)(uint32_t terrain);
typedef struct ConstructionRequirements {
    uint32_t floodplainCount,road,wall,water40000,water10004,forest,terrain10800;
} ConstructionRequirements; /* Native6059B4..6059CF. */

typedef struct ConstructionMonument {
    const MonumentPlacementObject *placement;
    void *progressObject;
    MonumentExistingProgress progress; /* Actual completed C method. */
} ConstructionMonument;

typedef struct ConstructionCommitContext {
    BuildingAllocationContext *allocation;
    ConstructionLoadContext *creation;
    ConstructionCommitCity *cities; /* 0x00EA1870, player records */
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
    uint32_t *spent23,*spent26,*spent30; /*0x00BC9650/5C/6C. */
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
    const WalkerQueryRecord *walkers;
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
