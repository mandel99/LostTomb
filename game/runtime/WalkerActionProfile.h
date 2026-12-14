#pragma once

#include <stdint.h>

typedef struct WalkerActionProfileEntry {
    uint32_t calls;
    uint32_t totalTicks;
    uint32_t maximumTicks;
    uint32_t reserved0c;
    double totalSeconds;
    double maximumSeconds;
} WalkerActionProfileEntry;

typedef int32_t (*ProfileQueryCounter)(
    void *userData, int64_t *counter);
typedef uint32_t (*ProfileGetTickCount)(void *userData);

enum { WalkerActionProfileCount = 110 };

/* Host storage for the native profile cells the state points at. */
typedef struct WalkerActionProfileCells {
    uint32_t activeIndex;
    uint32_t startTick;
    uint32_t endTick;
    uint8_t highResolutionAvailable;
    int64_t highResolutionFrequency;
    int64_t startCounter;
    int64_t endCounter;
} WalkerActionProfileCells;

typedef struct WalkerActionProfileState {
    WalkerActionProfileEntry *entries;       /* 0x00BCA850, 110 records */
    uint32_t *activeIndex;                         /* 0x00BCB610 */
    uint32_t *startTick;                           /* 0x00BCB614 */
    uint32_t *endTick;                             /* 0x00BCB618 */
    uint8_t *highResolutionAvailable;             /* 0x00D05710 */
    int64_t *highResolutionFrequency;             /* 0x00BCA848 */
    int64_t *startCounter;                         /* 0x00BCB620 */
    int64_t *endCounter;                           /* 0x00BCB628 */
    ProfileQueryCounter queryCounter;       /* QueryPerformanceCounter, IAT 0x0056F024 */
    ProfileGetTickCount getTickCount;      /* GetTickCount, IAT 0x0056F12C */
    void *clockUserData;
} WalkerActionProfileState;

/* Point the state at host-owned cells. */
void WalkerActionProfileBindCells(
    WalkerActionProfileState *state,
    WalkerActionProfileCells *cells);

/* Native entry 0x00489A50. */
void WalkerActionProfileBegin(
    WalkerActionProfileState *state, uint32_t profileIndex);
/* Native entry 0x00489A80. */
void WalkerActionProfileEnd(
    WalkerActionProfileState *state);
void WalkerActionProfileInitialize(
    WalkerActionProfileState *state,
    ProfileQueryCounter queryFrequency);
