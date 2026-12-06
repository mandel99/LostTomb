#ifndef PHARAOH_CITY_LABOR_TYPES_H
#define PHARAOH_CITY_LABOR_TYPES_H

#include <stdint.h>

typedef struct PharaohLaborCategory {
    int32_t demand,allocated,covered,building_count,priority;
} PharaohLaborCategory;

#endif
