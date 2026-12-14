#pragma once

#include <stdint.h>

enum {
    GameTickWindowCount = 256,
    GameTickSpeedLevelCount = 10,
    GameTickSpecialWindowA = 0x12,
    GameTickSpecialWindowB = 0x23,
    GameTickReadyInterval = 10000,
    GameTickThresholdPadding = 2
};

typedef struct GameTickGateState {
    uint32_t lastReadyTick;               /* 0x00E94DB8 */
    int32_t gameSpeed;                     /* 0x00E38E6C */
    uint8_t nativeTickPauseFlag;         /* 0x00E38E60 */
    uint8_t activeWindowId;               /* 0x00E38DDA */
    int32_t specialWindowTickPermission; /* 0x00D3A6C4 */
    const int32_t *windowTickSuppression; /* 0x005E1C50 */
    int32_t nativeTickBlockerA;          /* 0x006059E4 */
    int32_t nativeTickBlockerB;          /* 0x00E38DCC */
    const int32_t *speedDelayTicks;       /* 0x005E1DB4 */
} GameTickGateState;

typedef struct GameTickGateOperations {
    void *userData;
    uint32_t (*timeGetTime)(void *userData); /* timeGetTime, IAT 0x0056F22C */
} GameTickGateOperations;

/* Native entry 0x004DDCB0. Returns 10000 when a simulation interval is due,
   otherwise zero; updates lastReadyTick only when it returns ready. */
int32_t GameTickGatePoll(
    GameTickGateState *state,
    const GameTickGateOperations *operations);

/* Complete typed translation of native 0x004DDD60. */
int32_t CityScrollTickGatePoll(uint32_t *lastReadyTick,
    int32_t scrollSpeed, const GameTickGateOperations *operations);
