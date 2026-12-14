#pragma once

#include <stddef.h>
#include <stdint.h>

#include "city/Labor.h"
#include "ui/CityMessagePublish.h"

/* Typed view of the native 0x49D8-byte city bank fields used here. */
typedef struct UnemploymentCity {
    uint8_t reserved0000[0x2bfc];
    int32_t unemploymentPercentage;
    int32_t unemploymentPercentageForSenate;
    int32_t workersNeeded;
    uint8_t reserved2c08[0x49d8 - 0x2c08];
} UnemploymentCity;

_Static_assert(sizeof(UnemploymentCity) == 0x49d8 &&
    offsetof(UnemploymentCity, unemploymentPercentage) == 0x2bfc &&
    offsetof(UnemploymentCity, workersNeeded) == 0x2c04,
    "native unemployment city fields");

typedef struct UnemploymentContext {
    UnemploymentCity *cities;        /* 0x00EA1870 */
    const uint32_t *currentPlayer;         /* 0x00EAAC28 */
    const CityLaborContext *labor;
    const int16_t *scenarioStartYear;     /* 0x007848D8 */
    const int32_t *currentYear;            /* 0x0078D7BC */
    int32_t *workersMessageDelay;         /* 0x00E95144 */
    const CityMessagePublishContext *messages;
} UnemploymentContext;

/* Complete typed C translation of Pharaoh.exe 0x00459350. */
void CityLaborUpdateUnemployment(const UnemploymentContext *context);
