#pragma once
#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"
typedef struct AdvisorHintLive {
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *buttonParameter; /* 0x00D3B198 */
    WindowGlobals g;
    const WindowDrawOperations *draw;
    const uint8_t *buttonVisible; /* 0x006FDC88 */
    ImageButtonRecord *const *buttons; /* 0x005F78F0 */
    void *user;
    int32_t (*foodSupply)(void *); /* 447530, native EAX; adapter must propagate IDIV faults */
    const uint8_t *(*nextRequest)(void *,const uint8_t *); /* 44BAF0, receiver 785D70 */
    uint8_t (*requestEnabled)(void *,const uint8_t *); /* 44D4C0 */
    int32_t (*invasionRunning)(void *); /* 446610 */
    int32_t (*floodQuality)(void *); /* 4BD590, receiver D38360 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 4D6160 */
} AdvisorHintLive;
void AdvisorHintDrawLive(const AdvisorHintLive *); /* 00538050 */
