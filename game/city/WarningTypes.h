#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    CityWarningCount = 5,
    CityWarningPositionComponents = 2,
    CityWarningTextBytes = 100
};

#pragma pack(push, 1)
typedef struct CityWarning {
    int16_t warningId;
    int16_t x;
    int16_t y;
    int16_t inUse;
    int16_t textLength;
    int16_t boxWidth;
    int32_t time;
    uint8_t reserved1[2];
    char text[CityWarningTextBytes];
    uint8_t reserved2[2];
} CityWarning;
#pragma pack(pop)

typedef int32_t CityWarningPositions[
    CityWarningCount][CityWarningPositionComponents];
typedef CityWarning CityWarningTable[
    CityWarningCount];

_Static_assert(sizeof(CityWarning) == 0x78,
    "native city warning records are 120 bytes");
_Static_assert(offsetof(CityWarning, x) == 2 &&
    offsetof(CityWarning, y) == 4 &&
    offsetof(CityWarning, text) == 18,
    "city warning fields preserve their packed native offsets");
