#pragma once

#include "ui/BuildingInfoContentLive.h"
#include "ui/WalkerPhraseLive.h"
#include "map/RoadAccess.h"
#include "map/GridGeometry.h"
#include "runtime/CityWarningClear.h"

/* Actual EADB38..EADCB8 storage immediately before the 224-byte info state.
 * Borrow this block; do not clear it. Several native reports leave slots alone. */
typedef struct BuildingInfoInitReports {
    int32_t royalTomb[7];                 /* EADB38, shared by four tombs */
    int32_t reserved1c;
    int32_t mausoleum[12];                /* EADB58 */
    int32_t lighthouse[8];                /* EADB88 */
    int32_t caesareum[8];                 /* EADBA8 */
    int32_t abuSimbel[4];                /* EADBC8 */
    int32_t library[14];                  /* EADBD8 */
    int32_t sunTemple[14];               /* EADC10 */
    PyramidProgressReport pyramid;/* EADC48 */
} BuildingInfoInitReports;

enum BuildingInfoInitDivideFault {
    InfoInitDivideByZero,
    InfoInitSignedDivideOverflow
};

/* REQUIRED synchronous, non-returning native #DE endpoint. nativeEntry is
 * 004CDE60 or 0053C100; kind identifies the reported IDIV failure, not a
 * fabricated return value. Raise the platform's native divide exception and
 * leave this call permanently, even if a platform exception handler resumes.
 * Do not queue an exception, return a status, or return to the initializer.
 * C11 cannot put _Noreturn on a function-pointer typedef; the adapter enforces
 * this contract with abort() only if the supplied endpoint incorrectly returns. */
typedef void (*BuildingInfoInitDivideFaultEndpoint)(void *userData,
    uint32_t nativeEntry,enum BuildingInfoInitDivideFault kind);

/* All pointers are borrowed, including the initializer and its actual UI.
 * The existing providers must be fully initialized for their native domains.
 * Scalar fields held by value in those contexts (warning width, road origin,
 * receiver parts, occupancy origin) must reflect the live state at invocation.
 * No pools, report blocks, RNG, event state, or saved profile banks are copied.
 * roadResultX/y are the genuine D3B4E4/E0 DWORDs, distinct from the shared
 * D3B4FC/F8 distance scratch used by house/phrase providers. */
typedef struct BuildingInfoInitProviders {
    BuildingInfoLiveInitContext *initializer;
    const CityWarningClearContext *warnings;
    const ResourceAvailabilityContext *resources;
    const InfoPyramidSelectionContext *pyramidSelection;
    RoadAccessContext *road;
    int32_t *roadResultX,*roadResultY;
    const InfoWorstDesirabilityContext *houseWorst;
    const HouseEconomyContext *houseEconomy;
    const WalkerPhraseContext *phrase;
    const InfoAdvisorButtonsContext *advisors;
    PyramidSummaryContext *pyramidProgress;
    ComplexProgressContext *complexProgress;
    BaseMonumentProgress *library,*caesareum,*lighthouse;
    /* Native receivers 6F9320,6F5648,6DE9E0,6E9188, respectively. */
    BaseMonumentProgress *royalTombs[4];
    BuildingInfoInitReports *reports;
    void *divideFaultUserData;
    BuildingInfoInitDivideFaultEndpoint divideFault;
} BuildingInfoInitProviders;

enum BuildingInfoInitSupport {
    InfoInitReady,
    InfoInitMissingContext,
    InfoInitMissingData,
    InfoInitStateMismatch,
    InfoInitMissingFaultEndpoint,
    InfoInitOutsideEmptyTerrainDomain
};

typedef struct BuildingInfoInitResult {
    enum BuildingInfoInitSupport support;
    uint32_t nativeEntry;
    const char *field; /* static diagnostic label; NULL when ready */
    int32_t opened;   /* actual 4F7E50 logical result, only when ready */
} BuildingInfoInitResult;

typedef struct BuildingInfoInitBindings {
    BuildingInfoInitProviders providers;
    BuildingInfoLiveInitOperations operations;
} BuildingInfoInitBindings;

/* Installs 25 genuine adapters in initializer->operations. Keep bindings at
 * a stable address, and keep all borrowed data alive. Call the checked entry
 * below; availability/alias refusal happens before ANY initializer stores.
 * Readiness requires the complete provider set for this all-branches factory,
 * including contexts for presently unselected monument types. It does not
 * establish array bounds or replace the existing providers' native contracts. */
void BuildingInfoInitBindingsBind(BuildingInfoInitBindings *,
    const BuildingInfoInitProviders *);
BuildingInfoInitResult BuildingInfoInitBindingsSupport(
    const BuildingInfoInitBindings *);
BuildingInfoInitResult BuildingInfoInitBindingsInitialize(
    const BuildingInfoInitBindings *);

/* Checked subset of the SAME complete4F7E50 initializer. These are actual
 * scene map/geometry owners, not caller-invented bounds or a copied UI state.
 * Cursor coordinates come from initializer.cursorTileX/y. Their Native
 * gridStart must match map.origin, and map.terrain must be the same grid.
 *
 * Exact supported domain: editorActive!=1; pendingWarningCount<=0;
 * cursor inside the actual map rectangle/diamond and the228x228 allocation;
 * selected building grid WORD==0; real record0.buildingType==0; all nine
 * actual signedWORD neighbour heads<=0, with every index in that allocation.
 * This proves no special building/progress/details/road/house/phrase/advisor
 * child or military walker selection is reached. No sentinel fields are
 * changed. The native terrain classifier, including its retain-old-kind arm,
 * and positioning still execute in the whole initializer, not in a dry-run.
 *
 * Only genuine5596D0 resources and the existing pure4F8960 mode1 positioning
 * path are reached. Missing unrelated provider contexts and #DE endpoint do
 * not block this subset. Resources must be the actual scene producer: output
 * counts/lists alias ui; profile flags/outputs do not alias cursor/grid heads,
 * record0, geometry, warning/editor fields or info control state. Supplied
 * arrays have their original allocated/sentinel backing. Game-thread inputs
 * stay stable during the synchronous support+initialize call; resource child
 * writes only its documented counts/lists and profile known flags.
 *
 * Refusal is read-only. initialize_empty_terrain repeats the pure guard and
 * invokes4F7E50 once. Editor/warning reset arms are explicitly refused rather
 * than replaced. The original all-branches APIs above remain unchanged. */
typedef struct BuildingInfoEmptyTerrainInitDomain {
    const MapTerrainView *map;
    const MapGridGeometry *geometry;
} BuildingInfoEmptyTerrainInitDomain;

BuildingInfoInitResult BuildingInfoInitBindingsEmptyTerrainSupport(
    const BuildingInfoInitBindings *,const BuildingInfoEmptyTerrainInitDomain *);
BuildingInfoInitResult BuildingInfoInitBindingsInitializeEmptyTerrain(
    const BuildingInfoInitBindings *,const BuildingInfoEmptyTerrainInitDomain *);
