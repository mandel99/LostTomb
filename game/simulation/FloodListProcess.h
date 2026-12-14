#pragma once
#include "simulation/FloodBuild.h"
typedef struct FloodProcessOperations {
    void *userData;
    const double *scale; /* 0x0056F470 */
    const double *divisor; /* 0x0056F678 */
    /* Exact x87 adapter: truncate((count*scale)/(divisor*scale)),
       with inherited x87 precision/rounding and the two separate products. */
    int32_t (*scaledCount)(void *,int32_t,const double *,const double *);
    void (*processTile)(void *,FloodTile *,uint32_t mode); /* 0x004BD950 */
} FloodProcessOperations;
void FloodListProcess(FloodList *,const FloodProcessOperations *,uint32_t mode,uint32_t percent,uint8_t all); /* 0x004BD850 */
void FloodListProcessCallback(void *,FloodList *,uint32_t,uint32_t,uint8_t);
