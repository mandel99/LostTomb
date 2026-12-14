#pragma once
#include "ui/WindowDrawOperations.h"
#include <stddef.h>
#include "scenario/PlayerRecord.h"
typedef struct PopulationAdvisorLive {
    const WindowGlobals *g;
    const WindowDrawOperations *draw;
    const int32_t *mode; /* 0x00605A40 */
    const int32_t *portrait; /* 0x00F5681C */
    const int32_t *graphBackground; /* 0x00F55C5C */
    const int32_t *bullet; /* 0x00F5690C */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *scenarioNoFood; /* 0x00784BBC */
    const char *suffix; /* 0x0057C048 */
    void (*graphAge)(void *,int32_t,int32_t,int32_t); /* 0x00527360 */
    void (*graphCensus)(void *,int32_t,int32_t,int32_t); /* 0x00527710 */
    void (*graphHistory)(void *,int32_t,int32_t,int32_t); /* 0x005278E0 */
    int32_t (*foodSupply)(void *); /* 0x00447530; adapt typed result with native divide-fault policy */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    /* Native IDIV faults for invalid divisor/overflow. This adapter must not return normally. */
    void (*divideFault)(void *);
    void *user; /* user data of the callbacks above; draw operations keep their own */
} PopulationAdvisorLive;
void PopulationAdvisorDrawLive(const PopulationAdvisorLive *c); /* 00525CB0 */
