#include "runtime/SimulationTick.h"

enum {
    SimulationFloodPeakState = 3,
    SimulationOsirisFarmDestructionPending = 2
};

void CityGodsDecreaseEffectTimers(
    CityRecord *players, int32_t currentPlayer)
{
    CityRecord *const player = &players[currentPlayer];

    if (player->raTradeBonusMonths >= 0)
        --player->raTradeBonusMonths;
    if (player->raTradePenaltyMonths >= 0)
        --player->raTradePenaltyMonths;
    if (player->raTradeMinorPenaltyMonths >= 0)
        --player->raTradeMinorPenaltyMonths;
    if (player->raExportsBonusMonths >= 0)
        --player->raExportsBonusMonths;
    if (player->raNoTradeMonths >= 0)
        --player->raNoTradeMonths;
}

void SimulationTickRun(const SimulationTickContext *context)
{
    const SimulationTickOperations *const operations =
        context->operations;
    void *const userData = operations->userData;

    RandomGeneratorAdvance(context->randomGenerator);
    AnimationTickCountersAdvance(context->animationCounters);
    operations->reduceUndoTime(userData);

    if (*context->suppressFloodEvent == 0) {
        operations->dispatchCitySimulation(userData);
        CityPlayerOneCountdownAdvance(
            context->cityPlayerOneCountdown);
        operations->updateFloods(userData);
        if (*context->floodState == SimulationFloodPeakState &&
            *context->osirisFloodDestroysFarms ==
                SimulationOsirisFarmDestructionPending) {
            *context->osirisFloodDestroysFarms = 0;
        }
    }

    operations->updateWalkers(userData);
    operations->animateMonuments(userData);
    operations->processEarthquakes(userData);
    operations->checkCityVictory(userData);
}
