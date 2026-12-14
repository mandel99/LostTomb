#pragma once

#include "building/BuildingRecord.h"
#include "platform/WindowsSimulation.h"
#include "ui/CityIngameDispatch.h"

typedef struct WindowsSimulationTombOverlayContext {
    WindowsTombImageBinder binder;
    void *binderData;
    const int32_t *highestBuildingId;
    const BuildingRecord *buildings;
    WindowsTombImages *images;
    CityOverlayRefreshContext *overlay;
} WindowsSimulationTombOverlayContext;

const CityOverlayRefreshContext *WindowsSimulationTombOverlayRefresh(
    const WindowsSimulationTombOverlayContext *context);
