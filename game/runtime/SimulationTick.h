#pragma once

#include <stdint.h>
#include "runtime/AnimationTickCounters.h"
#include "runtime/RandomGenerator.h"
#include "runtime/CityPlayerCountdown.h"
#include "scenario/ScenarioInitCustom.h"

typedef struct SimulationTickOperations {
    void *userData;
    void (*reduceUndoTime)(void *userData);         /* 0x00485DC0 */
    void (*dispatchCitySimulation)(void *userData); /* 0x00451C50 */
    void (*updateFloods)(void *userData);    /* 0x004BE770, receiver 0x00D05720 */
    void (*updateWalkers)(void *userData);   /* 0x00489B70 */
    void (*animateMonuments)(void *userData); /* 0x0041FF60 */
    void (*processEarthquakes)(void *userData); /* 0x0044BCA0, receiver 0x00785D70 */
    void (*checkCityVictory)(void *userData); /* 0x004EA2C0 */
} SimulationTickOperations;

typedef struct SimulationTickContext {
    const RandomGeneratorContext *randomGenerator;
    AnimationTickCounters *animationCounters; /* 0x00D3B40C */
    const int32_t *suppressFloodEvent;              /* 0x00605A3C */
    const int32_t *floodState;                       /* 0x00D386D4 */
    /* The current player's record field (0x00EA6208 + player * 0x49D8). */
    int32_t *osirisFloodDestroysFarms;
    int16_t *cityPlayerOneCountdown;               /* 0x00EA89DC */
    const SimulationTickOperations *operations;
} SimulationTickContext;

/* Native entry 0x004D7090. Callee operations require game-state bindings. */
void SimulationTickRun(const SimulationTickContext *context);

/* Native entry 0x004C51D0; advances the selected player's five timers. */
void CityGodsDecreaseEffectTimers(
    ScenarioPlayerRuntime *players, int32_t currentPlayer);
