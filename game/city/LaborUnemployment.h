#pragma once

#include <stddef.h>
#include <stdint.h>

#include "city/Labor.h"
#include "ui/CityMessagePublish.h"
#include "scenario/PlayerRecord.h"



typedef struct UnemploymentContext {
    CityRecord *cities;        /* 0x00EA1870 */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    const CityLaborContext *labor;
    const int16_t *scenarioStartYear;     /* 0x007848D8 */
    const int32_t *currentYear;            /* 0x0078D7BC */
    int32_t *workersMessageDelay;         /* 0x00E95144 */
    const CityMessagePublishContext *messages;
} UnemploymentContext;

/* Complete typed C translation of Pharaoh.exe 0x00459350. */
void CityLaborUpdateUnemployment(const UnemploymentContext *context);
