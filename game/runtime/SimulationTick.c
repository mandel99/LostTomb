#include "runtime/SimulationTick.h"

enum {
    SimulationFloodPeakState = 3,
    SimulationOsirisFarmDestructionPending = 2
};

void CityGodsDecreaseEffectTimers(
    ScenarioPlayerRuntime *players, int32_t currentPlayer)
{
    ScenarioPlayerRuntime *const player = &players[currentPlayer];

    if (player->raTradeBonusMonths >= 0)
        --player->raTradeBonusMonths;
    if (player->raTradePenaltyMonths >= 0)
        --player->raTradePenaltyMonths;
    if (player->raTradeMinorPenaltyMonths >= 0)
        --player->raTradeMinorPenaltyMonths;
    if (player->effectTimer45cc >= 0)
        --player->effectTimer45cc;
    if (player->effectTimer47b4 >= 0)
        --player->effectTimer47b4;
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
