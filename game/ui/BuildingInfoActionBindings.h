#pragma once

#include "ui/BuildingInfoProgramData.h"
#include "ui/BuildingInfoActionsLive.h"
#include "ui/BuildingInfoInitBindings.h"
#include "ui/SelectionButtonActions.h"
#include "ui/UnitCommandUi.h"
#include "ui/AdvisorOpen.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct BuildingInfoActionProviders {
    BuildingInfoLiveContext *ui;
    const InfoProgramBorrowed *live;
    const BuildingInfoActionsLiveContext *actions;
    const UnitCommandUiContext *units;
    const AdvisorOpenContext *advisors;
    ScenarioPlayerRuntime *players;
    const uint32_t *currentPlayer;
    /* Same synchronous non-returning #DE endpoint contract as init bindings.
     * All diagnostic percentage statuses must leave permanently, preserving
     * Native stores already made. A returned endpoint violates the contract. */
    BuildingInfoInitDivideFaultEndpoint divideFault;
    void *divideFaultUserData;
} BuildingInfoActionProviders;

enum BuildingInfoActionSupport {
    InfoActionReady,
    InfoActionMissingContext,
    InfoActionMissingData,
    InfoActionStateMismatch,
    InfoActionUnknownToken,
    InfoActionMissingFaultEndpoint
};

typedef struct BuildingInfoActionResult {
    enum BuildingInfoActionSupport support;
    uint32_t nativeToken;
    const char *field;
} BuildingInfoActionResult;

typedef struct BuildingInfoActionBindings {
    BuildingInfoActionProviders providers;
    SquareButtonClock clock;
    void *clockUserData;
    BuildingInfoActionResult lastResult;
} BuildingInfoActionBindings;

/* Borrow all real contexts/pools and keep bindings at a stable address.
 * Every supplied child context must satisfy its own existing provider contract,
 * including allocated table/sentinel backing and initialized platform state.
 * Support checks provider availability, required function endpoints and shared
 * aliases; it does not establish array bounds or producer lifecycle/history.
 * bind() installs genuine adapters on the SAME existing generic/image/square
 * input objects; it creates no input owner. The real clock/user-data pair is
 * retained behind a forwarding clock adapter. Scope these input objects to
 * info-window use, or restore the other catalogue's binding before using it.
 * No pool or224-byte info record is copied.
 *
 * Bind first, then use resolve with program_data.initialize_once. The latter
 * rejects any missing one of23 providers. Generic callbacks publish selected
 * primary/secondary to actual D3B198/D3B194 before invoking their C provider.
 * Image/square dispatch publish their own selected parameters instead. */
BuildingInfoActionResult BuildingInfoActionBindingsBind(
    BuildingInfoActionBindings *,const BuildingInfoActionProviders *);
BuildingInfoActionResult BuildingInfoActionBindingsSupport(
    const BuildingInfoActionBindings *,uint32_t nativeToken);
GenericButtonAction BuildingInfoActionBindingsResolve(
    void *bindings,uint32_t nativeToken);
/* Returns only genuine compiled C entrypoints for persistent table relocation.
 * Availability is checked again by each invoked adapter. The host must
 * propagate lastResult failures; code lookup does not assert runtime support. */
GenericButtonAction BuildingInfoActionBindingsResolveCompiled(
    void *unused,uint32_t nativeToken);
void BuildingInfoActionBindingsImageDispatch(void *,uint32_t nativeToken);
/* Runs one action with the button parameters already stored (keyboard path). */
void BuildingInfoActionBindingsRunKeyed(BuildingInfoActionBindings *,
    uint32_t nativeToken);
void BuildingInfoActionBindingsSquareDispatch(void *,uint32_t nativeToken);
