#pragma once
#include "ui/WindowDrawOperations.h"
#include "events/EventQueries.h"
#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct RequestAdvisorLive {
    WindowGlobals g;
    const WindowDrawOperations *draw;
    const CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const uint8_t *routeRecords; /* 0x007770F0, byte at stride 144h */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const uint8_t *alternateCityNames; /* 0x00E39088 */
    const int32_t *advisorImageBase, *routeImageBase, *resourceImageBase; /* 0x00F5681C, 0x00F56B04, 0x00F571FC */
    const char *numberSuffix; /* 0x0057C048 */
    void *user;
    void (*updateGiftCosts)(void *); /* 0x004E7DB0 */
    const ScenarioEvent *(*nextRequest)(void *,const ScenarioEvent *); /* 0x0044BAF0, receiver 785D70 */
    uint8_t (*enabled)(void *,const ScenarioEvent *); /* 0x0044D4C0 */
    int32_t (*routeCity)(void *,int32_t); /* 0x004449D0 */
    int32_t (*monthsUntilDue)(void *,const ScenarioEvent *); /* 0x0044C9A0 */
    int32_t (*monthsLeft)(void *,const ScenarioEvent *); /* 0x0044C100 */
    const uint8_t *(*playerName)(void *); /* 0x00447840, no logical arguments */
    void (*drawName)(void *,const uint8_t *,int32_t,int32_t,int32_t,uint16_t); /* 4CC770: same four preceding args remain on stack */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
} RequestAdvisorLive;
void RequestAdvisorDrawLive(const RequestAdvisorLive *); /* 00523EA0 */
