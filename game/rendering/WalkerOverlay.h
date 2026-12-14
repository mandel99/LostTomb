#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"
#include "scenario/ScenarioInitCustom.h"
#include "rendering/MinimapWalkers.h"

typedef struct WalkerOverlayContext {
    const int32_t *overlay,*currentPlayer;
    const WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
    const ScenarioPlayerRuntime *players;
} WalkerOverlayContext;

int32_t WalkerMatchesOverlay(const WalkerOverlayContext *,int32_t walkerId);
void MinimapBindWalkerOverlay(MinimapWalkers *,WalkerOverlayContext *);
