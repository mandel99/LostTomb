#pragma once

#include <stdint.h>

typedef struct MapViewPoint {
    int16_t x;
    int16_t y;
    uint8_t reserved[28];
} MapViewPoint;

/* Shared40A090/409520 algorithm over actual scalar cells. The two scroll
 * pointers borrow exactly the Native WORDs (775910/77590C); they may point at
 * the first two bytes of their DWORD owners. memcpy reads two bytes without
 * an incompatible int16/int32 alias. No point-bank or UI owner is copied.
 * refreshMapPoint is the genuine442800 child, required when enabled==1. */
typedef struct SmallButtonMapViewBorrowedState {
    const uint32_t *enabled; /* 0x00605A3C */
    const uint32_t *selectedMapPoint; /* 0x00784F10 */
    const void *scrollXWord; /* 0x00775910 */
    const void *scrollYWord; /* 0x0077590C */
    int16_t *committedMapPoint; /* 0x007848DC */
    MapViewPoint *mapPoints; /* 0x007843D8 */
    uint8_t *currentWindow; /* 0x00E38DDA */
    uint8_t *redrawRequested; /* 0x00E38DCA */
    void (*refreshMapPoint)(void *userData); /* 0x00442800 */
    void *userData;
} SmallButtonMapViewBorrowedState;

void SmallButtonCommitMapViewBorrowed(
    const SmallButtonMapViewBorrowedState *);

typedef struct SmallButtonState {
    uint32_t secondaryParameter; /* 0x00D3B194 */
    /* Native settings 0x00E38EBC, not timer activity. */
    int32_t customScenario; /* 0x00E38EBC */
    uint32_t timerFirst; /* 0x00D3B130 */
    uint32_t timerMode; /* 0x00D3B138 */
    uint32_t timerValue; /* 0x00D3A6E4 */
    uint32_t timerLast; /* 0x00D3B128 */
    int32_t messageId; /* 0x00EADD54 */
    uint32_t mapViewCommitEnabled; /* 0x00605A3C */
    uint32_t selectedMapPoint; /* 0x00784F10 */
    int16_t hitScrollX; /* 0x00775910 */
    int16_t hitScrollY; /* 0x0077590C */
    int16_t committedMapPoint; /* 0x007848DC */
    MapViewPoint *mapPoints; /* 0x007843D8 */
    uint8_t currentWindow; /* 0x00E38DDA */
    uint8_t redrawRequested; /* 0x00E38DCA */
    int32_t activeAdvisor; /* 0x00605A44 */
    const int32_t *advisorHelpTopics; /* 0x00576148, 15 messages */
    uint32_t buttonParameter; /* 0x00D3B198 */
    int32_t shownAdvisor; /* 0x00E38EA4 */
    const uint8_t *advisorAvailable; /* 0x006FDC88, one byte per advisor */
    void (*openMessage)(void *userData, int32_t message,
        int32_t background, int32_t templated); /* 0x004C5BF0 */
    void (*startTimer)(void *userData, int32_t first, int32_t mode,
        int32_t duration); /* 0x0041AA20 */
    void (*refreshMapPoint)(void *userData); /* 0x00442800 */
    void *userData;
} SmallButtonState;

void SmallButtonShowMessage29(SmallButtonState *state);
void SmallButtonAdvisorHelp(SmallButtonState *state); /* 0x00407290 */
void SmallButtonOpenEditorEventList(SmallButtonState *state); /* 0x00409130 */
void SmallButtonOpenEditorGods(SmallButtonState *state); /* 0x00409140 */
void SmallButtonSelectAdvisor(SmallButtonState *state); /* 0x0040B4E0 */
void SmallButtonOpenEditorTradePrices(SmallButtonState *state); /* 0x0040CE60 */
void SmallButtonOpenWorldMap(SmallButtonState *state); /* 0x00409530 */
void SmallButtonResourceSettingsHelp(SmallButtonState *state); /* 0x00559DE0 */
void SmallButtonSelectSecondaryWindow(
    SmallButtonState *state);
void SmallButtonShowMessage32(SmallButtonState *state);
void SmallButtonStartTimer(SmallButtonState *state);
void SmallButtonShowSelectedMessage(
    SmallButtonState *state);
void SmallButtonCommitMapView(SmallButtonState *state);
void SmallButtonCommitMapViewDuplicate(
    SmallButtonState *state);
