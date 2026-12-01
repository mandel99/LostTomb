#ifndef PHARAOH_SIMULATION_FLOOD_LIST_PROCESS_H
#define PHARAOH_SIMULATION_FLOOD_LIST_PROCESS_H
#include "pharaoh/simulation/flood_build.h"
typedef struct PharaohFloodProcessOperations {
    void *user_data;
    const double *scale; /* 0x0056F470 */
    const double *divisor; /* 0x0056F678 */
    /* Exact x87 adapter: truncate((count*scale)/(divisor*scale)),
       with inherited x87 precision/rounding and the two separate products. */
    int32_t (*scaled_count)(void *,int32_t,const double *,const double *);
    void (*process_tile)(void *,PharaohFloodTile *,uint32_t mode); /* 0x004BD950 */
} PharaohFloodProcessOperations;
void pharaoh_flood_list_process(PharaohFloodList *,const PharaohFloodProcessOperations *,uint32_t mode,uint32_t percent,uint8_t all); /* 0x004BD850 */
void pharaoh_flood_list_process_callback(void *,PharaohFloodList *,uint32_t,uint32_t,uint8_t);
#endif
