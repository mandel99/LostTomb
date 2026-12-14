#pragma once

#include "runtime/GameTickGate.h"
#include "runtime/CityView.h"

typedef struct CameraScrollInput {
    const int32_t *cursorX, *cursorY, *screenWidth, *screenHeight;
    uint32_t *requested, *west, *east, *north, *south;
    uint32_t *lastReadyTick;
    const int32_t *scrollSpeed;
    const GameTickGateOperations *clock;
} CameraScrollInput;

typedef struct CameraScrollContext {
    const int32_t *largeVerticalStep; /* 0x005E2A60, nonzero selects 4, else 1 */
    CityViewContext *view;
    /* Native702984:69 strided field views, not the70-record initializer
       base702900. Only DWORD fields0 and2..6 of each128-byte stride are used. */
    int32_t (*decayRecords)[32]; /* 0x00702984 */
} CameraScrollContext;

/* Complete native004CF660. Full result0..8; a closed cadence gate consumes
   no key flags and leaves requested untouched. Key slots are distinct DWORDs. */
int32_t CameraScrollDirection(const CameraScrollInput *input);
/* Complete native004DDDE0. Direction8 returns; other unrecognized values
   still decay records and clamp. Coordinate arithmetic wraps at32 bits. */
void CameraScrollApply(const CameraScrollContext *,int32_t direction);
