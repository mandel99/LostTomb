#pragma once

#include <stdint.h>

#include "platform/WindowsStartupHost.h"
#include "scenario/PlayerRecord.h"

typedef struct WindowsSimulationAmbientContext {
    WindowsStartupHost *host;
    const int32_t *locustCountdown;
    const int32_t *hailstormCountdown;
    const int32_t *frogCountdown;
    const CityRecord *players;
    const int32_t *currentPlayer;
    int32_t *currentStream;
} WindowsSimulationAmbientContext;

void WindowsSimulationAmbientUpdate(
    const WindowsSimulationAmbientContext *context, uint8_t window,
    const uint32_t scores[12], const uint32_t *total);
