#pragma once

#include <stdint.h>

typedef struct TimedWindowTransitionContext {
    int32_t *deadlineTick;                 /* 0x006FDCA8 */
    int32_t *startedTick;                  /* 0x006FDCAC */
    const uint8_t *advanceInput;           /* 0x00E38DF8 */
    uint8_t *currentWindowId;             /* 0x00E38DDA */
    const uint8_t *nextWindowId;          /* 0x006FDCA4, low byte */
    uint8_t *redrawRequested;              /* 0x00E38DCA */
    void *clockUserData;
    uint32_t (*getTickCount)(void *userData); /* 0x0056F22C */
} TimedWindowTransitionContext;

typedef struct TimedWindowTransitionStartContext {
    const TimedWindowTransitionContext *transition;
    uint32_t *transitionValue;             /* 0x006FDCB0 */
    /* The native stores the window argument as a DWORD. */
    uint32_t *nextWindowStorage;          /* 0x006FDCA4 */
} TimedWindowTransitionStartContext;

/* Complete typed C translation of native 0x0041AA20. */
void TimedWindowTransitionStart(
    const TimedWindowTransitionStartContext *context,
    uint32_t transitionValue, uint8_t nextWindowId,
    int32_t durationMs);

/* Native helper 0x0041AA60, selected by dispatcher state 0x04. */
void TimedWindowTransitionDispatch(
    const TimedWindowTransitionContext *context);
