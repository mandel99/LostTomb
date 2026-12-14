#pragma once

#include <stdint.h>

/* Native 16-byte requirement row (0x005D19C8): three required types at +6. */
typedef struct BuildingRequirementRow {
    int16_t reserved00[3];
    int16_t required[3];
    int16_t reserved0c[2];
} BuildingRequirementRow;

typedef struct BuildingRequirementContext {
    const BuildingRequirementRow *rows;     /* 0x005D19C8 */
    void *userData;
    uint8_t (*available)(void *, int32_t type);    /* 0x00442870 */
} BuildingRequirementContext;

/* Complete typed C translation of Pharaoh.exe 0x0040C8B0: all non-zero
   required types of the row must be available; AL result. */
uint8_t BuildingRequirementsMet(const BuildingRequirementContext *c, int32_t row);
