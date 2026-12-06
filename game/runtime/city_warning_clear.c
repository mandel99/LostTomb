#include "pharaoh/runtime/city_warning_clear.h"

void pharaoh_city_warning_clear_all(
    const PharaohCityWarningClearContext *context)
{
    const int32_t centered_x =
        (context->screen_width - PHARAOH_CITY_WARNING_WINDOW_WIDTH) / 2;

    for (int32_t state = 0; state < PHARAOH_CITY_WARNING_COUNT; ++state) {
        context->warning_state[state] = 0;
    }

    for (int32_t warning = 0; warning < PHARAOH_CITY_WARNING_COUNT; ++warning) {
        /* 0x004E2AEE..0x004E2AFB: the slots start at 0x00E94E28, and the
           three WORD stores land at 0x00E94E2A, 0x00E94E2C and 0x00E94E2E,
           which are x, y and in_use of the slot. */
        (*context->warning_positions)[warning][0] = centered_x;
        (*context->warnings)[warning].x = (int16_t)centered_x;
        (*context->warnings)[warning].y = (int16_t)
            (*context->warning_positions)[warning][1];
        (*context->warnings)[warning].in_use = 0;
    }
}
