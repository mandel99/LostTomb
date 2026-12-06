#ifndef PHARAOH_BUILDING_BUILDING_REQUIREMENTS_H
#define PHARAOH_BUILDING_BUILDING_REQUIREMENTS_H

#include <stdint.h>

/* Native 16-byte requirement row (0x005D19C8): three required types at +6. */
typedef struct PharaohBuildingRequirementRow {
    int16_t reserved_00[3];
    int16_t required[3];
    int16_t reserved_0c[2];
} PharaohBuildingRequirementRow;

typedef struct PharaohBuildingRequirementContext {
    const PharaohBuildingRequirementRow *rows;     /* 0x005D19C8 */
    void *user_data;
    uint8_t (*available)(void *, int32_t type);    /* 0x00442870 */
} PharaohBuildingRequirementContext;

/* Complete typed C translation of Pharaoh.exe 0x0040C8B0: all non-zero
   required types of the row must be available; AL result. */
uint8_t pharaoh_building_requirements_met(const PharaohBuildingRequirementContext *c, int32_t row);

#endif
