#include "runtime/CityWarningClear.h"

void CityWarningClearAll(
    const CityWarningClearContext *context)
{
    const int32_t centeredX =
        (context->screenWidth - CityWarningWindowWidth) / 2;

    for (int32_t state = 0; state < CityWarningCount; ++state) {
        context->warningState[state] = 0;
    }

    for (int32_t warning = 0; warning < CityWarningCount; ++warning) {
        /* 0x004E2AEE..0x004E2AFB: the slots start at 0x00E94E28, and the
           three WORD stores land at 0x00E94E2A, 0x00E94E2C and 0x00E94E2E,
           which are x, y and inUse of the slot. */
        (*context->warningPositions)[warning][0] = centeredX;
        (*context->warnings)[warning].x = (int16_t)centeredX;
        (*context->warnings)[warning].y = (int16_t)
            (*context->warningPositions)[warning][1];
        (*context->warnings)[warning].inUse = 0;
    }
}
