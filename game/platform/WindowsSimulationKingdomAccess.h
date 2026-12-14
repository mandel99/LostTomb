#pragma once

#include "building/KingdomAccess.h"
#include "platform/WindowsSimulation.h"

typedef struct SceneMonumentImages SceneMonumentImages;

BuildingRecord *WindowsSimulationKingdomBuildings(
    WindowsSimulation *simulation);
const SceneMonumentImages *WindowsSimulationKingdomMonumentImages(
    const WindowsSimulation *simulation);
const int32_t *WindowsSimulationKingdomOrientation(
    const WindowsSimulation *simulation);
void WindowsSimulationBindKingdomAccessPositions(
    WindowsSimulation *simulation, BuildingAccessOperations *operations);
