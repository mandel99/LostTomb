#pragma once

#include "ui/BuildingInfoContentLive.h"
#include "ui/UnitPanelLive.h"
#include "ui/BuildingInfoIndustryLive.h"
#include "ui/BuildingInfoServicesLive.h"
#include "ui/BuildingInfoMonumentsLive.h"
#include "runtime/DigitalSoundDevice.h"

/* Borrowed providers, not copies of saved pools or renderer state. storage is
 * also the common layout/text/font binding for the LiveOperations primitives.
 * All supplied content/unit contexts must share this UI, text cursor, layout,
 * image renderer and locked framebuffer. city requires every genuine pass
 * reached by its current Native overlay/alternate branch, including the
 * footprint; this binder does not manufacture a missing pass.
 * Each borrowed context must be fully initialized for its existing provider;
 * readiness checks establish binding availability and the shared-state links. */
typedef struct BuildingInfoDrawProviders {
    BuildingInfoLiveContext *ui;
    const StorageInfoDrawContext *storage;
    const InfoContentDrawContext *content;
    const InfoWalkerContentContext *walkers;
    const InfoTerrainContentContext *terrain;
    const InfoHouseContentContext *house;
    const UnitPanelLiveContext *units;
    const InfoSquareDrawContext *squareButtons;
    const ImageButtonDrawState *imageButtons;
    CityRenderContext *city;
    const DigitalSoundDeviceContext *sampleSound;
    const InfoIndustryLiveContext *industry;
    const InfoServicesLiveContext *services;
    const InfoMonumentsLiveContext *monuments;
} BuildingInfoDrawProviders;

enum BuildingInfoDrawTypeSupportContext {
    InfoDrawNativeDefault,
    InfoDrawConnectedType,
    InfoDrawMissingTypeProvider,
    InfoDrawOutsideTypeCatalog
};

enum BuildingInfoDrawSupport {
    InfoDrawReady,
    InfoDrawMissingContext,
    InfoDrawStateMismatch,
    InfoDrawMissingCityPass,
    InfoDrawMissingSampleSound,
    InfoDrawUnsupportedType,
    InfoDrawDivideFault
};

typedef struct BuildingInfoDrawResult {
    enum BuildingInfoDrawSupport support;
    PercentageScaleStatus arithmetic;
} BuildingInfoDrawResult;

typedef struct BuildingInfoDrawBindings {
    BuildingInfoDrawProviders providers;
    BuildingInfoLiveOperations operations;
    PercentageScaleStatus arithmetic;
} BuildingInfoDrawBindings;

/* Installs only real drawing endpoints in ui->operations. Input/advisor/
 * festival/command callbacks remain unbound: do not call handle_input with
 * this draw-only table. Provider objects and bindings must outlive the UI.
 * Keep bindings at a stable address after installation (operations.userData
 * refers to it). LiveOperations text accepts the five actual ui font IDs. */
void BuildingInfoDrawBindingsInitialize(
    BuildingInfoDrawBindings *,const BuildingInfoDrawProviders *);

enum BuildingInfoDrawTypeSupportContext BuildingInfoDrawTypeSupport(int32_t type);
enum BuildingInfoDrawSupport BuildingInfoDrawBackgroundSupport(
    const BuildingInfoDrawBindings *);
enum BuildingInfoDrawSupport BuildingInfoDrawForegroundSupport(
    const BuildingInfoDrawBindings *);

/* These guards run before the Native parent dispatchers. An unsupported
 * branch performs no drawing. A unit-panel divide status is returned without
 * further drawing; the host must immediately raise the native divide fault.
 * The background parent has no stateful work after its unit callback returns.
 * A pending fault also blocks subsequent foreground/background calls. */
BuildingInfoDrawResult BuildingInfoDrawBindingsBackground(
    BuildingInfoDrawBindings *);
BuildingInfoDrawResult BuildingInfoDrawBindingsForeground(
    BuildingInfoDrawBindings *);
