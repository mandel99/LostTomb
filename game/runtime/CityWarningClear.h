#pragma once

#include <stdint.h>

#include "city/WarningTypes.h"

enum { CityWarningWindowWidth = 180 };

typedef struct CityWarningClearContext {
    int32_t screenWidth;                             /* 0x00E38DB0 */
    int32_t *warningState;                           /* 0x00F53F34 */
    CityWarningPositions *warningPositions;   /* 0x005E44A8 */
    CityWarningTable *warnings;                /* 0x00E94E28 */
} CityWarningClearContext;

void CityWarningClearAll(
    const CityWarningClearContext *context);
