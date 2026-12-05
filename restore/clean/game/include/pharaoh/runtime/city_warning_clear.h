#ifndef PHARAOH_RUNTIME_CITY_WARNING_CLEAR_H
#define PHARAOH_RUNTIME_CITY_WARNING_CLEAR_H

#include <stdint.h>

#include "pharaoh/city/warning_types.h"

enum { PHARAOH_CITY_WARNING_WINDOW_WIDTH = 180 };

typedef struct PharaohCityWarningClearContext {
    int32_t screen_width;                             /* 0x00E38DB0 */
    int32_t *warning_state;                           /* 0x00F53F34 */
    PharaohCityWarningPositions *warning_positions;   /* 0x005E44A8 */
    PharaohCityWarningTable *warnings;                /* 0x00E94E28 */
} PharaohCityWarningClearContext;

void pharaoh_city_warning_clear_all(
    const PharaohCityWarningClearContext *context);

#endif
